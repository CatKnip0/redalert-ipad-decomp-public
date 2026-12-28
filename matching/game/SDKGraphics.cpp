#include "sprites.h"
#include "level.h"

extern PTextureManager *g_TextureManager;
extern s32 g_ScreenWidth, g_ScreenHeight;
static const s32 g_SinTable[91] = {     // sine of 0 to 90 degrees, 1024 is 1
    0, 18, 36, 54, 71, 89, 107, 125, 143, 160, 178, 195, 213, 230, 248, 265,
    282, 299, 316, 333, 350, 367, 384, 400, 416, 433, 449, 465, 481, 496, 512, 527,
    543, 558, 573, 587, 602, 616, 630, 644, 658, 672, 685, 698, 711, 724, 737, 749,
    761, 773, 784, 796, 807, 818, 828, 839, 849, 859, 868, 878, 887, 896, 904, 912,
    920, 928, 935, 943, 949, 956, 962, 968, 974, 979, 984, 989, 994, 998, 1002, 1005,
    1008, 1011, 1014, 1016, 1018, 1020, 1022, 1023, 1023, 1024, 1024,
};

extern "C" __attribute__((const)) fixed PSind(fixed degrees);
extern "C" __attribute__((const)) fixed PCosd(fixed degrees);
#define FixMul(a, b) ((fixed)((s64)(a) * (s64)(b) >> 16))

struct CPresenter { virtual void v00(); virtual void v04(); virtual void v08(); virtual void Present(s32 wait); };
struct CGameDisplay { u8 pad_0[0x2c]; CPresenter *presenter; s32 width, height; };
GLES *P3D_Create(void *display, void *surface);
extern CGameDisplay *g_Display;

#define USE_IMAGE(image) do {                                                       \
        s32 wanted = forced_mode;                                                   \
        if (!wanted)                                                                \
            wanted = (image)->draw_mode;                                            \
        if (texture != (image)->texture || managed != (image)->managed || mode != wanted   \
            || vertex_end - vertices > 1006) {                                      \
            flush();                                                                \
            mode = wanted;                                                          \
            texture = (image)->texture;                                             \
            managed = (image)->managed;                                             \
        }                                                                           \
    } while (0)
#define USE_MODE(wanted) do { if (mode != (wanted)) { flush(); mode = (wanted); } } while (0)

inline s32 *SDKGraphics::t_triagle(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2)
{
    to[0] = u0;
    to[1] = v0;
    to[2] = u1;
    to[3] = v1;
    to[4] = u2;
    to[5] = v2;
    return to + 6;
}

inline void SDKGraphics::PushTriangle(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2)
{
    vertex_end = p_triagle(vertex_end, ClipX(x0), ClipY(y0), ClipX(x1), ClipY(y1), ClipX(x2), ClipY(y2));
}

static inline HudRect MakeRect(s32 x0, s32 y0, s32 x1, s32 y1)
{
    HudRect r;
    r.x0 = x0;
    r.x1 = x1;
    r.y0 = y0;
    r.y1 = y1;
    return r;
}

inline void SDKGraphics::PushRect(const HudRect &r)
{
    vertex_end = p_quad_list(vertex_end, MakeRect(ClipX(r.x0), ClipY(r.y0), ClipX(r.x1), ClipY(r.y1)));
}

inline void SDKGraphics::quad_list(s32 x0, s32 y0, s32 x1, s32 y1, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2,
    s32 u3, s32 v3, s32 u_shift, s32 v_shift)
{
    vertex_end = p_quad_list(vertex_end, ClipX(x0), ClipY(y0), ClipX(x1), ClipY(y1));
    uv_end = t_quad_list(uv_end, u0 << u_shift, v0 << v_shift, u1 << u_shift, v1 << v_shift, u2 << u_shift,
        v2 << v_shift, u3 << u_shift, v3 << v_shift);
}

inline void SDKGraphics::triangle_list(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 u0, s32 v0, s32 u1,
    s32 v1, s32 u2, s32 v2, s32 u_shift, s32 v_shift)
{
    vertex_end = p_triangle_list(vertex_end, ClipX(x0), ClipY(y0), ClipX(x1), ClipY(y1), ClipX(x2), ClipY(y2));
    uv_end = t_triangle_list(uv_end, u0 << u_shift, v0 << v_shift, u1 << u_shift, v1 << v_shift,
        u2 << u_shift, v2 << v_shift);
}

static inline Vec2i MakeVec(s32 x, s32 y)
{
    Vec2i v;
    v.x = x;
    v.y = y;
    return v;
}

inline void SDKGraphics::line_default(s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 dy = y1 - y0;
    s32 dx = x0 - x1;
    if (dy == 0) {
        if (dx == 0)
            return;
    }
    Vec2i across = MakeVec(scale_x * dy >> 8, -scale_y * dx >> 8);
    Vec2i divided = Vec2_Divide(across, sqrti(dx * dx + dy * dy));
    Vec2i a = MakeVec(ClipX(x0), ClipY(y0)), b = MakeVec(ClipX(x1), ClipY(y1));
    Vec2i half = divided;
    s32 *end = p_triagle(vertex_end, a.x - half.x, a.y - half.y, a.x + half.x, a.y + half.y, b.x - half.x, b.y - half.y);
    vertex_end = p_triagle(end, b.x - half.x, b.y - half.y, a.x + half.x, a.y + half.y, b.x + half.x, b.y + half.y);
}

// Tests of their own: that is why the original has their second halves at the end of the function.
static inline bool OutsideX(s32 a, s32 b)
{
    s32 low, high;
    if (a < b) { low = a; high = b; } else { low = b; high = a; }
    return high < 0 || low > g_ScreenWidth;
}
static inline bool OutsideY(s32 a, s32 b)
{
    s32 low, high;
    if (a < b) { low = a; high = b; } else { low = b; high = a; }
    return high < 0 || low > g_ScreenHeight;
}
inline void SDKGraphics::line(s32 x0, s32 y0, s32 x1, s32 y1, bool blend)
{
    if (OutsideX(x0, x1)) return;
    if (OutsideY(y0, y1)) return;
    if (blend) {
        USE_MODE(BATCH_COLOUR | BATCH_BLEND_ALPHA);
    } else {
        USE_MODE(BATCH_COLOUR);
    }
    line_default(x0, y0, x1, y1);
}


inline void SDKGraphics::fill_opaque_rect(s32 x, s32 y, s32 w, s32 h)
{
    if (mode != BATCH_COLOUR) {
        flush();
        mode = BATCH_COLOUR;
    }
    AddRect(x, y, x + w, y + h);
}

inline s32 *SDKGraphics::p_triangle_list(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2)
{
    return p_triagle(to, x0, y0, x1, y1, x2, y2);
}

inline s32 *SDKGraphics::p_quad_list(s32 *to, const HudRect &r)
{
    to = p_triagle(to, r.x0, r.y0, r.x0, r.y1, r.x1, r.y0);
    return p_triagle(to, r.x1, r.y0, r.x0, r.y1, r.x1, r.y1);
}

inline s32 *SDKGraphics::t_quad_list(s32 *to, const HudRect &r)
{
    to = t_triagle(to, r.x0, r.y0, r.x0, r.y1, r.x1, r.y0);
    return t_triagle(to, r.x1, r.y0, r.x0, r.y1, r.x1, r.y1);
}

inline s32 *SDKGraphics::t_rot_quad_list(s32 *to, const HudRect &r)
{
    to = t_triagle(to, r.x0, r.y0, r.x1, r.y0, r.x0, r.y1);
    return t_triagle(to, r.x0, r.y1, r.x1, r.y0, r.x1, r.y1);
}

inline s32 *SDKGraphics::t_triangle_list(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2)
{
    return t_triagle(to, u0, v0, u1, v1, u2, v2);
}

inline s32 *SDKGraphics::t_quad_list(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2, s32 u3, s32 v3)
{
    to = t_triagle(to, u0, v0, u2, v2, u1, v1);
    return t_triagle(to, u1, v1, u2, v2, u3, v3);
}


void SDKGraphics::SetOffsets(s32 width, s32 height, s32 x, s32 y)
{
    if (screen_mode) {
        s32 by = scale;
        origin.y = (y << 8) / by;
        origin.x = (x << 8) / by;
        scale_x = 0x1000000 / (by * width >> 8);
        scale_y = 0x1000000 / (by * height >> 8);
    }
}

void SDKGraphics::ResetMode()
{
    forced_mode = 0;
    applied_mode = 0;
    tex_env = 0x1e01;
}


s32 SDKGraphics::getColor()
{
    return colour;
}

HudRect SDKGraphics::getClip()
{
    return clip;
}

void SDKGraphics::drawRGB(const u32 *, s32, s32, s32, s32, s32, s32, bool)
{
}

s32 SDKGraphics::SinDeg(s32 degrees)
{
    while (degrees > 360)
        degrees -= 360;
    while (degrees < 0)
        degrees += 360;
    if (degrees >= 0 && degrees <= 90)
        return g_SinTable[degrees];
    if (degrees >= 91 && degrees <= 180)
        return g_SinTable[180 - degrees];
    if (degrees >= 181 && degrees <= 270)
        return -g_SinTable[degrees - 180];
    return -g_SinTable[360 - degrees];
}

s32 SDKGraphics::SinTenthDeg(s32 angle)
{
    while (angle > 3600)
        angle -= 3600;
    while (angle < 0)
        angle += 3600;
    s32 low = SinDeg(angle / 10);
    s32 high = SinDeg(angle / 10 + 1);
    return low + (angle % 10) * (high - low) / 10;
}

s32 SDKGraphics::CosDeg(s32 degrees)
{
    while (degrees > 360)
        degrees -= 360;
    while (degrees < 0)
        degrees += 360;
    if (degrees >= 0 && degrees <= 90)
        return g_SinTable[90 - degrees];
    if (degrees >= 91 && degrees <= 180)
        return -g_SinTable[degrees - 90];
    if (degrees >= 181 && degrees <= 270)
        return -g_SinTable[270 - degrees];
    return g_SinTable[degrees - 270];
}

s32 SDKGraphics::_cos2(s32 angle)
{
    while (angle > 3600)
        angle -= 3600;
    while (angle < 0)
        angle += 3600;
    s32 low = CosDeg(angle / 10);
    s32 high = CosDeg(angle / 10 + 1);
    return low + (angle % 10) * (high - low) / 10;
}

void SDKGraphics::setup_next_blend()
{
    u32 changed = mode ^ applied_mode;
    if (mode & BATCH_COLOUR) {
        if (colour != applied_colour) {
            applied_colour = colour;
            s32 c = colour;
            gl->glColor4x(c >> 8 & 0xff00, c & 0xff00, c << 8 & 0xff00, c >> 16 & 0xff00);
        }
        if (mode & BATCH_TEXTURE && tex_env == 0x1e01) {
            gl->glTexEnvx(0x2300, 0x2200, 0x2100);
            tex_env = 0x2100;
        }
    } else if (tex_env == 0x2100) {
        gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
        tex_env = 0x1e01;
    }
    if (mode & BATCH_TEXTURE) {
        if (!(applied_mode & BATCH_TEXTURE)) {
            gl->glEnable(0xde1);
            if (managed)
                g_TextureManager->SetTexture(texture);
            else
                gl->glBindTexture(0xde1, texture);
        } else if (bound_texture != texture) {
            if (managed)
                g_TextureManager->SetTexture(texture);
            else
                gl->glBindTexture(0xde1, texture);
        }
    } else if (applied_mode & BATCH_TEXTURE)
        gl->glDisable(0xde1);
    if (changed & BATCH_ALPHA_TEST) {
        if (!(mode & BATCH_ALPHA_TEST))
            gl->glDisable(0xbc0);
        else {
            gl->glEnable(0xbc0);
            gl->glAlphaFuncx(0x204, 0);
        }
    }
    if (changed & 0x38) {
        u32 blend = mode & 0x38;
        if (!blend)
            gl->glDisable(0xbe2);
        else {
            if (!(applied_mode & 0x38))
                gl->glEnable(0xbe2);
            switch (blend) {
            case BATCH_BLEND_ALPHA:
                gl->glBlendFunc(0x302, 0x303);
                break;
            case BATCH_BLEND_ADD:
                gl->glBlendFunc(1, 1);
                break;
            case BATCH_BLEND_MULTIPLY:
                gl->glBlendFunc(0x306, 0x300);
                break;
            }
        }
        if (!(mode & BATCH_COLOUR)) {
            if (tex_env == 0x2100) {
                gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
                tex_env = 0x1e01;
            }
        } else if (tex_env == 0x1e01) {
            gl->glTexEnvx(0x2300, 0x2200, 0x2100);
            tex_env = 0x2100;
        }
    }
    applied_mode = mode;
}

void SDKGraphics::toscreen()
{
    flush();
    g_Display->presenter->Present(0);
}

void SDKGraphics::fillTriangle(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2)
{
    USE_MODE(BATCH_COLOUR | BATCH_BLEND_ALPHA);
    PushTriangle(x0, y0, x1, y1, x2, y2);
}

void SDKGraphics::DrawTexturedTriangle(Image *image, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2, s32 x, s32 y)
{
    s32 u_shift = image->u_shift, v_shift = image->v_shift;
    USE_IMAGE(image);
    triangle_list(x + u0, y + v0, x + u1, y + v1, x + u2, y + v2, u0, v0, u1, v1, u2, v2, u_shift, v_shift);
}

void SDKGraphics::drawLine(s32 x0, s32 y0, s32 x1, s32 y1, bool blend)
{
    line(x0, y0, x1, y1, blend);
}

void SDKGraphics::drawRect(s32 x, s32 y, s32 w, s32 h)
{
    if (w <= 0 || h <= 0)
        return;
    drawLine(x, y, x + w, y, false);
    drawLine(x + w, y, x + w, y + h, false);
    drawLine(x + w, y + h, x, y + h, false);
    drawLine(x, y + h, x, y, false);
}

void SDKGraphics::fillRect(s32 x, s32 y, s32 w, s32 h, bool blend)
{
    if (!blend)
        fill_opaque_rect(x, y, w, h);
    else
        FillRectBlended(x, y, w, h);
}

void SDKGraphics::setClip(s32 x, s32 y, s32 w, s32 h)
{
    clip.Set(x, y, w, h);
    y = g_ScreenHeight - y - h;
    if (x < 0) {
        w = x + w;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > g_ScreenWidth)
        w = g_ScreenWidth - x;
    if (y + h > g_ScreenHeight)
        h = g_ScreenHeight - y;
    if (scissor_x != x || scissor_y != y || scissor_w != w || scissor_h != h)
        flush();
    if (w < 0 || h < 0)
        w = h = x = y = 0;
    if (y == 0 && x == 0 && w == screen_width && h == screen_height)
        gl->glDisable(0xc11);
    else if (scissor_x == 0 && scissor_y == 0 && scissor_w == screen_width && scissor_h == screen_height)
        gl->glEnable(0xc11);
    scissor_x = x;
    scissor_y = y;
    scissor_w = w;
    scissor_h = h;
    gl->glScissor(x, y, w, h);
}

void SDKGraphics::setClip(const HudRect &r)
{
    setClip(r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0);
}

void SDKGraphics::setColor(s32 value)
{
    if (value == colour) return;
    flush();
    colour = value;
}

bool SDKGraphics::ReInitGL()
{
    gl->glDisable(0xb71);
    gl->glDisable(0xb44);
    gl->glEnableClientState(0x8074);
    gl->glVertexPointer(3, 0x140c, 0, vertices);
    gl->glDisableClientState(0x8076);
    gl->glDisableClientState(0x8076);
    gl->glEnableClientState(0x8078);
    gl->glTexCoordPointer(2, 0x140c, 0, uvs);
    gl->glColor4x(0, 0, 0, 0x10000);
    gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
    gl->glTexParameterx(0xde1, 0x2801, 0x2601);
    gl->glTexParameterx(0xde1, 0x2800, 0x2601);
    gl->glDisable(0xbc0);
    gl->glDisable(0xbe2);
    forced_mode = 0;
    applied_mode = 0;
    bound_texture = -1;
    tex_env = 0x1e01;
    vertex_end = vertices;
    uv_end = uvs;
    colour = 0xff000000;
    applied_colour = 0xff000000;
    return true;
}

bool SDKGraphics::InitGL()
{
    gl->glMatrixMode(0x1701);
    gl->glLoadIdentity();
    gl->glMatrixMode(0x1700);
    gl->glLoadIdentity();
    gl->glDisable(0xb71);
    gl->glDisable(0xb44);
    gl->glColor4x(0x10000, 0x10000, 0x10000, 0x10000);
    gl->glClearColorx(0, 0, 0, 0x10000);
    gl->glEnableClientState(0x8074);
    gl->glVertexPointer(3, 0x140c, 0, vertices);
    gl->glEnableClientState(0x8078);
    gl->glTexCoordPointer(2, 0x140c, 0, uvs);
    gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
    gl->glTexParameterx(0xde1, 0x2801, 0x2601);
    gl->glTexParameterx(0xde1, 0x2800, 0x2601);
    gl->glDisable(0xbc0);
    gl->glDisable(0xbe2);
    forced_mode = 0;
    applied_mode = 2;
    bound_texture = -1;
    tex_env = 0x1e01;
    vertex_end = vertices;
    uv_end = uvs;
    colour = 0xff000000;
    applied_colour = 0xff000000;
    gl->glColor4x(0, 0, 0, 0x10000);
    return true;
}

SDKGraphics::~SDKGraphics()
{
}

void SDKGraphics::ResetOffsets()
{
    if (screen_mode) {
        origin.x = origin.y = 0x1000000 / scale;
        scale_x = 0x1000000 / screen_width;
        scale_y = 0x1000000 / screen_height;
    }
}

// a corner turned by the angle
#define TURNED_X(ax, ay) ((FixMul((ax) << 16, PCosd(angle)) + FixMul((ay) << 16, PSind(angle))) / 65536)
#define TURNED_Y(ax, ay) ((FixMul((ay) << 16, PCosd(angle)) - FixMul((ax) << 16, PSind(angle))) / 65536)

void SDKGraphics::drawTRegionRot(Image *image, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 u0, s32 v0, s32 u1,
    s32 v1, s32 u2, s32 v2, s32 x, s32 y, fixed angle)
{
    s32 u_shift = image->u_shift, v_shift = image->v_shift;
    USE_IMAGE(image);
    triangle_list(x + TURNED_X(x0, y0), y + TURNED_Y(x0, y0), x + TURNED_X(x1, y1), y + TURNED_Y(x1, y1),
        x + TURNED_X(x2, y2), y + TURNED_Y(x2, y2), u0, v0, u1, v1, u2, v2, u_shift, v_shift);
}

void SDKGraphics::drawRegion(void *picture, s32 u, s32 v, s32 w, s32 h, s32 transform, s32 x, s32 y, s32 anchor)
{
    Image *image = (Image *)picture;
    if (u >= image->tex_width || v >= image->rows_used)
        return;
    // Meant: a negative u or v is cut off. The compiler loses the minus sign of du when left is 0 (see docs/matching_build.md),
    // so in the game a negative u is added to x and taken from w: the picture gets wider to the left. v is right.
    s16 left = u;
    if (left < 0) left = 0;
    s32 du = left - u;
    x += du;
    s16 top = v;
    if (top < 0) top = 0;
    s32 dv = top - v;
    y += dv;
    w -= du;
    h -= dv;
    if (anchor & 4)
        x -= w;
    if (anchor & 0x20)
        y -= h;
    if (anchor & 2)
        x -= w >> 1;
    if (anchor & 0x10)
        y -= h >> 1;
    bool hidden = screen_mode && (x + w < 0 || x > g_ScreenWidth || y + h < 0 || y > g_ScreenHeight);
    if (hidden)
        return;
    s32 u_shift = image->u_shift, v_shift = image->v_shift;
    s32 u1 = u + w, v1 = v + h;
    USE_IMAGE(image);
    switch (transform) {
    case 0:
        quad_list(x, y, x + w, y + h, u, v, u1, v, u, v1, u1, v1, u_shift, v_shift);
        break;
    case 2:
        quad_list(x, y, x + w, y + h, u, v1, u1, v1, u, v, u1, v, u_shift, v_shift);
        break;
    case 1:
        quad_list(x, y, x + w, y + h, u1, v, u, v, u1, v1, u, v1, u_shift, v_shift);
        break;
    case 3:
        quad_list(x, y, x + w, y + h, u1, v1, u, v1, u1, v, u, v, u_shift, v_shift);
        break;
    case 6:
        quad_list(x, y, x + h, y + w, u, v, u, v1, u1, v, u1, v1, u_shift, v_shift);
        break;
    case 4:
        quad_list(x, y, x + h, y + w, u, v1, u, v, u1, v1, u1, v, u_shift, v_shift);
        break;
    case 7:
        quad_list(x, y, x + h, y + w, u1, v, u1, v1, u, v, u, v1, u_shift, v_shift);
        break;
    case 5:
        quad_list(x, y, x + h, y + w, u1, v1, u1, v, u, v1, u, v, u_shift, v_shift);
        break;
    }
}

static inline void Swap(s32 &a, s32 &b)
{
    s32 t = a;
    a = b;
    b = t;
}

void SDKGraphics::DrawImageInRect(Image *image, HudRect from, const HudRect &to, s32 transform)
{
    HudRect screen;
    screen.Set(0, 0, g_ScreenWidth, g_ScreenHeight);
    if (Rectangle_EmptyIntersection(screen, to))
        return;
    s32 u_shift = image->u_shift, v_shift = image->v_shift;
    from.x0 <<= u_shift;
    from.x1 <<= u_shift;
    from.y0 <<= v_shift;
    from.y1 <<= v_shift;
    USE_IMAGE(image);
    gl->glTexParameterx(0xde1, 0x2801, 0x2600);
    gl->glTexParameterx(0xde1, 0x2800, 0x2600);
    PushRect(to);
    switch (transform) {
    case 1:
        Swap(from.x0, from.x1);
        uv_end = t_quad_list(uv_end, from);
        break;
    case 3:
        Swap(from.x0, from.x1);
    case 2:
        Swap(from.y0, from.y1);
    case 0:
        uv_end = t_quad_list(uv_end, from);
        break;
    case 7:
        Swap(from.x0, from.x1);
        uv_end = t_rot_quad_list(uv_end, from);
        break;
    case 5:
        Swap(from.x0, from.x1);
    case 4:
        Swap(from.y0, from.y1);
    case 6:
        uv_end = t_rot_quad_list(uv_end, from);
        break;
    }
    flush();
    gl->glTexParameterx(0xde1, 0x2801, 0x2601);
    gl->glTexParameterx(0xde1, 0x2800, 0x2601);
}

SDKGraphics::SDKGraphics(void *surface)
    : triangles(0), clip()
{
    scale = 0x100;
    CGameDisplay *app = g_Display;
    display = app->presenter;
    if (!surface) {
        gl = P3D_Create(display, 0);
        if (!gl) return;
    } else
        gl = (GLES *)surface;
    InitGL();
    screen_width = app->width;
    screen_height = app->height;
    g_ScreenWidth = screen_width;
    g_ScreenHeight = screen_height;
    screen_mode = true;
    SetOffsets(screen_width, screen_height, 0x10000, 0x10000);
    screen_width = screen_width * scale >> 8;
    screen_height = screen_height * scale >> 8;
    scissor_x = 0;
    scissor_y = 0;
    scissor_w = screen_width;
    scissor_h = screen_height;
    flag_5098 = false;
}
