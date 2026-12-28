#include "gles_state.h"

extern "C" {
    void glActiveTexture(u32);
    void glAlphaFuncx(u32, s32);
    void glBindTexture(u32, u32);
    void glBlendFunc(u32, u32);
    void glClear(u32);
    void glClearColorx(s32, s32, s32, s32);
    void glClientActiveTexture(u32);
    void glColor4x(s32, s32, s32, s32);
    void glColorPointer(s32, u32, s32, const void *);
    void glCompressedTexImage2D(u32, s32, u32, s32, s32, s32, s32, const void *);
    void glCullFace(u32);
    void glDeleteTextures(s32, const u32 *);
    void glDepthFunc(u32);
    void glDepthMask(u8);
    void glDisable(u32);
    void glDisableClientState(u32);
    void glDrawArrays(u32, s32, s32);
    void glDrawElements(u32, s32, u32, const void *);
    void glEnable(u32);
    void glEnableClientState(u32);
    void glFrontFace(u32);
    void glFrustumx(s32, s32, s32, s32, s32, s32);
    void glGenTextures(s32, u32 *);
    u32 glGetError();
    void glGetIntegerv(u32, s32 *);
    const u8 *glGetString(u32);
    void glHint(u32, u32);
    void glLoadIdentity();
    void glLoadMatrixx(const s32 *);
    void glMaterialx(u32, u32, s32);
    void glMaterialxv(u32, u32, const s32 *);
    void glMatrixMode(u32);
    void glMultMatrixx(const s32 *);
    void glNormalPointer(u32, s32, const void *);
    void glPixelStorei(u32, s32);
    void glPopMatrix();
    void glPushMatrix();
    void glRotatex(s32, s32, s32, s32);
    void glScalex(s32, s32, s32);
    void glScissor(s32, s32, s32, s32);
    void glShadeModel(u32);
    void glTexCoordPointer(s32, u32, s32, const void *);
    void glTexEnvxv(u32, u32, const s32 *);
    void glTexImage2D(u32, s32, s32, s32, s32, s32, u32, u32, const void *);
    void glTexParameterx(u32, u32, s32);
    void glTranslatex(s32, s32, s32);
    void glVertexPointer(s32, u32, s32, const void *);
    void glViewport(s32, s32, s32, s32);
    void *PMemCopy(void *to, const void *from, u32 size);
    char *PStrStr(const char *in, const char *what);
}

extern const Matrix MatIdentity = {
    { 0x10000, 0, 0, 0,  0, 0x10000, 0, 0,  0, 0, 0x10000, 0,  0, 0, 0, 0x10000 }, 3,
};
extern const Matrix MatIdentity90, MatIdentity270;
// The OpenGL name of each bit of the flags.
static const u32 g_CapNames[32] = {
    0xbc0, 0xbe2, 0xbf2, 0xb44, 0xb71, 0xbd0, 0xb60, 0xc11, 0xb90, 0, 0, 0xde1, 0x8075, 0x8076, 0x8078, 0x8074,
    0xb57, 0xb50, 0x4000, 0x4001, 0x4002, 0x4003, 0x4004, 0x4005, 0x4006, 0x4007, 0xba1,
};
void gl_mulmat(s32 *m, const s32 *by);
void gl_mulmat(s32 *to, const s32 *a, const s32 *b);

inline void PVector3_Cross(PVector3 *to, const PVector3 *a, const PVector3 *b)
{
    fixed x = FixMul(a->y, b->z) - FixMul(a->z, b->y);
    fixed y = FixMul(a->z, b->x) - FixMul(a->x, b->z);
    fixed z = FixMul(a->x, b->y) - FixMul(a->y, b->x);
    to->x = x;
    to->y = y;
    to->z = z;
}

static inline PVector3 CrossRaw(const PVector3 &a, const PVector3 &b)
{
    PVector3 to(NO_INIT);
    PVector3_Cross(&to, &a, &b);
    return to;
}
static inline PVector3 Cross(const PVector3 &a, const PVector3 &b)
{
    return CrossRaw(a, b);
}

GLES::GLES()
{
    extensions = 0;
}

GLES::~GLES()
{
}

void GLES::glBindTexture(u32 target, u32 texture)
{
    ::glBindTexture(target, texture);
}

void GLES::glBlendFunc(u32 from, u32 to)
{
    state->glBlendFunc(from, to);
    ::glBlendFunc(from, to);
}

void GLES::glClear(u32 mask)
{
    ::glClear(mask);
}

static inline fixed Clamp01(fixed a)
{
    return a < 0 ? 0 : a > 0x10000 ? 0x10000 : a;
}

#define TO_BYTE(a) (a)
#define BYTES(r, g, b, a) s32 w = Clamp01(r), x = Clamp01(g), y = Clamp01(b), z = Clamp01(a); w = w * 255 >> 16, x = x * 255 >> 16, y = y * 255 >> 16, z = z * 255 >> 16

void GLES::glClearColorx(fixed r, fixed g, fixed b, fixed a)
{
    BYTES(r, g, b, a);
    state->clearColor = TO_BYTE(w) << 16 | TO_BYTE(x) << 8 | TO_BYTE(y) | TO_BYTE(z) << 24;
    ::glClearColorx(r, g, b, a);
}

void GLES::glColor4x(fixed r, fixed g, fixed b, fixed a)
{
    BYTES(r, g, b, a);
    state->color = TO_BYTE(w) | TO_BYTE(x) << 8 | TO_BYTE(y) << 16 | TO_BYTE(z) << 24;
    ::glColor4x(r, g, b, a);
}

void GLES::glCompressedTexImage2D(u32 target, s32 level, u32 format, s32 w, s32 h, s32 border, s32 size, const void *data)
{
    ::glCompressedTexImage2D(target, level, format, w, h, border, size, data);
}

void GLES::glDeleteTextures(s32 count, const u32 *names)
{
    ::glDeleteTextures(count, names);
}

void GLES::glDepthMask(u8 on)
{
    s32 mask = on ? -1 : 0;
    state->depthMask = mask;
    ::glDepthMask(on);
}

void GLES::glGenTextures(s32 count, u32 *names)
{
    ::glGenTextures(count, names);
}

void GLES::glGetIntegerv(u32 name, s32 *to)
{
    ::glGetIntegerv(name, to);
}

void GLES::glMaterialx(u32 face, u32 name, s32 value)
{
    ::glMaterialx(face, name, value);
}

void GLES::glMaterialxv(u32 face, u32 name, const s32 *values)
{
    ::glMaterialxv(face, name, values);
}

void GLES::glPixelStorei(u32 name, s32 value)
{
    ::glPixelStorei(name, value);
}

void GLES::glScissor(s32 x, s32 y, s32 w, s32 h)
{
    u32 left, top;
    switch (state->orientation) {
    default:
        ::glScissor(x, y, w, h);
        return;
    case 2: {
        u32 far = state->display->width - (w + x);
        left = y;
        top = far;
        break;
    }
    case 8: {
        u32 far = state->display->height - (h + y);
        left = far;
        top = x;
        break;
    }
    }
    ::glScissor(left, top, h, w);
}

void GLES::glTexImage2D(u32 target, s32 level, s32 internal, s32 w, s32 h, s32 border, u32 format, u32 type, const void *data)
{
    ::glTexImage2D(target, level, internal, w, h, border, format, type, data);
}

u32 GLES::glGetError()
{
    return ::glGetError();
}

const u8 *GLES::glGetString(u32 name)
{
    return ::glGetString(name);
}

#define GL_ERROR(code) if (!state->error) state->error = code

void GLES::SetError(s32 error)
{
    if (!state->error)
        state->error = error;
}

void GLES::UpdateDisableEnable()
{
    u32 changed = state->appliedFlags ^ state->flags;
    u32 textures = changed & 0x4800;
    if (state->activeTexture || state->clientTexture)
        changed &= ~0x4800;
    for (s32 i = 0; changed; i++, changed >>= 1) {
        if ((changed & 1) && g_CapNames[i]) {
            u32 bit = 1 << i;
            if (bit >= 0x1000 && bit <= 0x8000) {
                if (state->flags & bit)
                    ::glEnableClientState(g_CapNames[i]);
                else
                    ::glDisableClientState(g_CapNames[i]);
            } else {
                if (state->flags & bit)
                    ::glEnable(g_CapNames[i]);
                else
                    ::glDisable(g_CapNames[i]);
            }
        }
    }
    if (state->activeTexture || state->clientTexture) {
        if (textures & 0x4000) {
            ::glClientActiveTexture(0x84c0);
            if (state->flags & 0x4000)
                ::glEnableClientState(0x8078);
            else
                ::glDisableClientState(0x8078);
            ::glClientActiveTexture(state->clientTexture + 0x84c0);
        }
        if (textures & 0x800) {
            ::glActiveTexture(0x84c0);
            if (state->flags & 0x4000)          // bit 14, as in the game
                ::glEnable(0xde1);
            else
                ::glDisable(0xde1);
            ::glActiveTexture(state->activeTexture + 0x84c0);
        }
    }
    state->appliedFlags = state->flags;
}

// What a draw call does first: hands OpenGL the matrices that have changed.
#define LOAD_MATRICES(TEXTURE_ON)                                                                 \
    if (state->direct) {                                                                \
        Matrix *texture = &state->stacks.list[state->activeTexture + 2].items[state->stacks.list[state->activeTexture + 2].top]; \
        Matrix *projection = &state->stacks.list[1].items[state->stacks.list[1].top];             \
        Matrix *view = &state->stacks.list[0].items[state->stacks.list[0].top];                   \
        u32 mode = 0;                                                                   \
        s32 changed = 0;                                                                \
        if ((texture->flags & 2) TEXTURE_ON) {        \
            texture->flags &= ~2;                                                       \
            ::glMatrixMode(0x1702);                                                     \
            ::glLoadMatrixx(texture->m);                                                \
            mode = 0x1702;                                                              \
            changed = 1;                                                                \
        }                                                                               \
        if (projection->flags & 2) {                                                    \
            changed |= 2;                                                               \
            projection->flags &= ~2;                                                    \
            ::glMatrixMode(0x1701);                                                     \
            if (state->orientation == 2 || state->orientation == 8) {                    \
                if (projection->flags & 1)                                              \
                    ::glLoadMatrixx(state->orientation == 2 ? MatIdentity90.m : MatIdentity270.m); \
                else {                                                                  \
                    Matrix turned;                                                      \
                    gl_mulmat(turned.m, state->orientation == 2 ? MatIdentity90.m : MatIdentity270.m, projection->m); \
                    ::glLoadMatrixx(turned.m);                                          \
                }                                                                       \
            } else                                                                      \
                ::glLoadMatrixx(projection->m);                                         \
            mode = 0x1701;                                                              \
        }                                                                               \
        if (view->flags & 2) {                                                          \
            view->flags &= ~2;                                                          \
            ::glMatrixMode(0x1700);                                                     \
            ::glLoadMatrixx(view->m);                                                   \
            mode = 0x1700;                                                              \
            changed = 1;                                                                \
        }                                                                               \
        if (changed && state->matrixMode + 0x1700 != mode)                              \
            ::glMatrixMode(state->matrixMode + 0x1700);                                 \
    }

void GLES::glDrawElements(u32 mode_, s32 count, u32 type, const void *indices)
{
    UpdateDisableEnable();
    LOAD_MATRICES(&& state->units[state->activeTexture].enabled)
    ::glDrawElements(mode_, count, type, indices);
}

void GLES::glDrawArrays(u32 kind, s32 first, s32 count)
{
    UpdateDisableEnable();
    LOAD_MATRICES()
    ::glDrawArrays(kind, first, count);
}

void GLES::DisableEnable(u32 what, u32 on)
{
    u32 flags = state->flags;
    u32 bit;
    switch (what) {
    case 0x4000: case 0x4001: case 0x4002: case 0x4003: case 0x4004: case 0x4005: case 0x4006: case 0x4007:
        bit = 0x40000 << (what - 0x4000);
        break;
    case 0xde2:
        bit = 0x20000000;
        break;
    case 0xbc0:
        bit = 1;
        break;
    case 0xbe2:
        bit = 2;
        break;
    case 0xbf2:
        bit = 4;
        break;
    case 0xb44:
        bit = 8;
        break;
    case 0xb71:
        bit = 0x10;
        break;
    case 0xbd0:
        bit = 0x20;
        break;
    case 0xb60:
        bit = 0x40;
        break;
    case 0xc11:
        bit = 0x80;
        break;
    case 0xb90:
        bit = 0x100;
        break;
    case 0xde1: {
        u32 unit = state->activeTexture;
        if (on) {
            state->units[unit].enabled = 1;
            if (unit) {
                ::glEnable(what);
                return;
            }
            state->arrayFormats |= 8;
        } else {
            state->units[unit].enabled = 0;
            if (unit) {
                ::glDisable(what);
                return;
            }
            state->arrayFormats &= ~8;
        }
        bit = 0x800;
        break;
    }
    case 0xb57:
        bit = 0x10000;
        break;
    case 0xba1:
        bit = 0x4000000;
        break;
    default:
        if (on)
            ::glEnable(what);
        else
            ::glDisable(what);
        return;
    case 0xb50:
        bit = 0x20000;
        break;
    }
    if (on) {
        if (!(flags & bit))
            flags |= bit;
    } else {
        if (flags & bit)
            flags &= ~bit;
    }
    state->flags = flags;
}

void GLES::glEnable(u32 what)
{
    DisableEnable(what, 1);
}

void GLES::glDisable(u32 what)
{
    DisableEnable(what, 0);
}

void GLES::glPushMatriciesSetIdentity()
{
    Matrix *projection = &state->stacks.list[1].items[state->stacks.list[1].top];
    Matrix *view = &state->stacks.list[0].items[state->stacks.list[0].top];
    pushed = 0;
    if (1 & ~projection->flags) {
        glMatrixMode(0x1701);
        glPushMatrix();
        glLoadIdentity();
        pushed |= 4;
    }
    if (1 & ~view->flags) {
        glMatrixMode(0x1700);
        glPushMatrix();
        glLoadIdentity();
        pushed |= 8;
    }
}

void GLES::glPopMatricies()
{
    if (pushed & 4) {
        glMatrixMode(0x1701);
        glPopMatrix();
    }
    if (pushed & 8) {
        glMatrixMode(0x1700);
        glPopMatrix();
    } else {
        glMatrixMode(0x1700);
    }
}

void GLES::glPushState()
{
    state->savedFlags = state->flags;
    state->savedBlendFrom = state->blendFrom;
    state->savedBlendTo = state->blendTo;
    state->savedEnvMode = state->units[state->activeTexture].envMode;
}

void GLES::InvalidEnum()
{
    GL_ERROR(0x500);
}

void GLES::Init()
{
    if (PStrStr((const char *)glGetString(0x1f03), "OES_matrix_palette "))
        extensions |= 1;
}

void GLES::glActiveTexture(u32 unit)
{
    u32 to = unit - 0x84c0;
    if (to > state->maxTextureUnit) {
        GL_ERROR(0x500);
    } else if (state->activeTexture != to) {
        Matrix *texture = &state->stacks.list[state->activeTexture + 2].items[state->stacks.list[state->activeTexture + 2].top];
        if (texture->flags & 2) {
            texture->flags &= ~2;
            ::glMatrixMode(0x1702);
            ::glLoadMatrixx(texture->m);
        }
        state->activeTexture = to;
        ::glActiveTexture(unit);
    }
}

void GLES::glAlphaFuncx(u32 func, fixed ref)
{
    if (func - 0x200 >= 8) {
        GL_ERROR(0x500);
    } else {
        state->alphaRef = ref;
        state->alphaFunc = func;
        ::glAlphaFuncx(func, ref);
    }
}

void GLES::glClientActiveTexture(u32 unit)
{
    if (unit - 0x84c0 > state->maxTextureUnit) {
        GL_ERROR(0x500);
    } else {
        state->clientTexture = unit - 0x84c0;
        ::glClientActiveTexture(unit);
    }
}

void GLES::glCullFace(u32 mode)
{
    if (mode - 0x404 > 1 && mode != 0x408) {
        GL_ERROR(0x500);
        return;
    }
    state->cullFace = mode;
    state->cullBits &= ~3;
    u32 side;
    if (state->frontFace == 0x901) {
        if (state->cullFace == 0x405)
            side = 2;
        else
            side = 1;
    } else {
        if (state->cullFace == 0x405)
            side = 1;
        else
            side = 2;
    }
    state->cullBits |= side;
    ::glCullFace(mode);
}

void GLES::glDepthFunc(u32 func)
{
    if (func - 0x200 >= 8) {
        GL_ERROR(0x500);
    } else {
        state->depthFunc = func;
        ::glDepthFunc(func);
    }
}

void GLES::glFrontFace(u32 mode)
{
    if (mode - 0x900 > 1) {
        GL_ERROR(0x500);
        return;
    }
    state->frontFace = mode;
    state->cullBits &= ~3;
    u32 side;
    if (state->frontFace == 0x901) {
        if (state->cullFace == 0x405)
            side = 2;
        else
            side = 1;
    } else {
        if (state->cullFace == 0x405)
            side = 1;
        else
            side = 2;
    }
    state->cullBits |= side;
    ::glFrontFace(mode);
}

void GLES::glHint(u32 target, u32 mode)
{
    if (mode - 0x1100 >= 3) {
        GL_ERROR(0x500);
    } else {
        if (target == 0xc50) {
            if (mode == 0x1102) {
                state->flags |= 0x400;
                state->perspectiveNicest = 1;
            } else {
                state->flags &= ~0x400;
                state->perspectiveNicest = 0;
            }
        }
        ::glHint(target, mode);
    }
}

void GLES::glShadeModel(u32 mode)
{
    if (mode - 0x1d00 >= 2) {
        GL_ERROR(0x500);
    } else {
        state->shadeModel = mode;
        ::glShadeModel(mode);
    }
}

void GLES::glTexEnvxv(u32 target, u32 name, const s32 *values)
{
    u32 unit = state->activeTexture;
    if (state->direct)
        ::glTexEnvxv(target, name, values);
    if (target != 0x2300) {
        GL_ERROR(0x500);
        return;
    }
    if (name == 0x2200) {
        u32 value = *values;
        switch (value) {
        case 0x104: case 0xbe2: case 0x1e01: case 0x2100: case 0x2101:
            state->units[unit].envMode = value;
            break;
        default:
            GL_ERROR(0x500);
            return;
        }
    } else if (name == 0x2201) {
        state->units[unit].combine = 0;
    } else {
        GL_ERROR(0x500);
        return;
    }
    if (!state->direct)
        ::glTexEnvxv(0x2300, name, values);
}

void GLES::glTexEnvx(u32 target, u32 name, s32 value)
{
    glTexEnvxv(target, name, &value);
}

void GLES::glTexParameterx(u32 target, u32 name, s32 value)
{
    if (target != 0xde1) {
    error:
        GL_ERROR(0x500);
        return;
    }
    switch (name) {
    case 0x2801:
        if ((u32)(value - 0x2600) <= 1)
            break;
        if ((u32)(value - 0x2700) > 3)
            goto error;
        break;
    case 0x2800:
        if ((u32)(value - 0x2600) <= 1)
            break;
        goto error;
    case 0x2802:
    case 0x2803:
        if (value == 0x812f || value == 0x2901)
            break;
        goto error;
    default:
        goto error;
    }
    if (value == 0x2601)
        state->flags |= 0x40000000;
    else
        state->flags &= ~0x40000000;
    ::glTexParameterx(0xde1, name, value);
}

void GLES::ClientUpdate(u32 array, u8 on)
{
    u32 unit = state->clientTexture;
    u32 bit;
    switch (array) {
    case 0x8074:
        state->vertices.enabled = on;
        bit = 0x8000;
        break;
    case 0x8078: {
        PVertexArray *coords = &state->texCoords[unit];
        coords->enabled = on;
        if (unit) {
            if (on)
                ::glEnableClientState(0x8078);
            else
                ::glDisableClientState(0x8078);
            return;
        }
        if (on && coords->size == 2 && coords->stride == 8 && coords->type == 0x140c)
            state->arrayFormats |= 2;
        else
            state->arrayFormats &= ~2;
        bit = 0x4000;
        break;
    }
    case 0x8076:
        state->colors.enabled = on;
        if (on)
            state->arrayFormats &= ~4;
        else
            state->arrayFormats |= 4;
        bit = 0x2000;
        break;
    case 0x8075:
        state->normals.enabled = on;
        bit = 0x1000;
        break;
    default:
        if (on)
            ::glEnableClientState(array);
        else
            ::glDisableClientState(array);
        GL_ERROR(0x500);
        return;
    }
    if (on) {
        if (!(state->flags & bit))
            state->flags |= bit;
    } else {
        if (state->flags & bit)
            state->flags &= ~bit;
    }
}

void GLES::glEnableClientState(u32 array)
{
    ClientUpdate(array, 1);
}

void GLES::glDisableClientState(u32 array)
{
    ClientUpdate(array, 0);
}

void GLES::glColorPointer(s32 size, u32 type, s32 stride, const void *data)
{
    if (size != 4 || stride < 0) {
        GL_ERROR(0x501);
        return;
    }
    if (type != 0x1406 && type != 0x140c && type != 0x1401) {
        GL_ERROR(0x500);
        return;
    }
    state->Pointer(4, type, stride, data, &state->colors);
    ::glColorPointer(4, type, stride, data);
}

void GLES::glNormalPointer(u32 type, s32 stride, const void *data)
{
    if (stride < 0) {
        GL_ERROR(0x501);
        return;
    }
    if (type != 0x1406 && type != 0x140c && type != 0x1402 && type != 0x1400) {
        GL_ERROR(0x500);
        return;
    }
    state->Pointer(3, type, stride, data, &state->normals);
    ::glNormalPointer(type, stride, data);
}

void GLES::glTexCoordPointer(s32 size, u32 type, s32 stride, const void *data)
{
    if ((u32)(size - 2) > 2 || stride < 0) {
        GL_ERROR(0x501);
        return;
    }
    if (type != 0x1406 && type != 0x140c && type != 0x1402 && type != 0x1400) {
        GL_ERROR(0x500);
        return;
    }
    PVertexArray *coords = &state->texCoords[state->clientTexture];
    state->Pointer(size, type, stride, data, coords);
    if (coords->size == 2 && coords->stride == 8 && coords->type == 0x140c)
        state->arrayFormats |= 2;
    else
        state->arrayFormats &= ~2;
    ::glTexCoordPointer(size, type, stride, data);
}

void GLES::glVertexPointer(s32 size, u32 type, s32 stride, const void *data)
{
    if ((u32)(size - 2) > 2 || stride < 0) {
        GL_ERROR(0x501);
        return;
    }
    if (type != 0x1406 && type != 0x140c && type != 0x1402 && type != 0x1400) {
        GL_ERROR(0x500);
        return;
    }
    PVertexArray *vertices = &state->vertices;
    state->Pointer(size, type, stride, data, vertices);
    if (vertices->size == 3 && vertices->stride == 12 && vertices->type == 0x140c)
        state->arrayFormats |= 1;
    else
        state->arrayFormats &= ~1;
    ::glVertexPointer(size, type, stride, data);
}

void GLES::glViewport(s32 x, s32 y, s32 w, s32 h)
{
    if (w < 0 || h < 0) {
        GL_ERROR(0x501);
        return;
    }
    state->viewX = x;
    state->viewY = y;
    state->viewWidth = w;
    state->viewHeight = h;
    s32 left, top;
    s32 width = state->display->width, height = state->display->height;
    if (state->viewX < 0) {
        state->viewWidth += state->viewX;
        state->viewX = 0;
    } else if (state->viewX > width) {
        state->viewX = width;
        state->viewWidth = 0;
    }
    if (state->viewWidth < 0)
        state->viewWidth = 0;
    else if (state->viewWidth + state->viewX > width)
        state->viewWidth = width - state->viewX;
    state->viewY = height - state->viewY - state->viewHeight;
    if (state->viewY < 0) {
        state->viewHeight += state->viewY;
        state->viewY = 0;
    } else if (state->viewY > height) {
        state->viewY = height;
        state->viewHeight = 0;
    }
    if (state->viewHeight < 0)
        state->viewHeight = 0;
    else if (state->viewHeight + state->viewY > height)
        state->viewHeight = height - state->viewY;
    switch (state->orientation) {
    default:
        ::glViewport(x, y, w, h);
        return;
    case 2:
        left = w + x;
        top = state->display->width - left;
        left = y;
        break;
    case 8:
        left = h + y;
        left = state->display->height - left;
        top = x;
        break;
    }
    ::glViewport(left, top, h, w);
}

void GLES::glStateUpdate(u32 to, u32 which)
{
    u32 flags = state->flags;
    if (which & 1) {
        if (to & 1)
            DisableEnable(0xbc0, 1);
        else
            DisableEnable(0xbc0, 0);
    }
    if (which & 2) {
        if (to & 2)
            DisableEnable(0xbe2, 1);
        else
            DisableEnable(0xbe2, 0);
    }
    if (which & 0x20) {
        if (to & 0x20)
            DisableEnable(0xbd0, 1);
        else
            DisableEnable(0xbd0, 0);
    }
    if (which & 8) {
        if (to & 8)
            DisableEnable(0xb44, 1);
        else
            DisableEnable(0xb44, 0);
    }
    if (which & 0x10) {
        if (to & 0x10)
            DisableEnable(0xb71, 1);
        else
            DisableEnable(0xb71, 0);
    }
    if (which & 0x800) {
        if (to & 0x800)
            DisableEnable(0xde1, 1);
        else
            DisableEnable(0xde1, 0);
    }
    if ((which & 0x10000000) && ((flags ^ to) & 0x10000000)) {
        if (to & 0x10000000) {
            state->shadeModel = 0x1d01;
            ::glShadeModel(0x1d01);
        } else {
            state->shadeModel = 0x1d00;
            ::glShadeModel(0x1d00);
        }
    }
    if (which & 0x400) {
        if (to & 0x400) {
            if (!(flags & 0x400))
                glHint(0xc50, 0x1102);
        } else {
            if (flags & 0x400)
                glHint(0xc50, 0x1101);
        }
    }
    if (which & 0x1000) {
        if (to & 0x1000) {
            if (!(flags & 0x1000))
                ClientUpdate(0x8075, 1);
        } else {
            if (flags & 0x1000)
                ClientUpdate(0x8075, 0);
        }
    }
    if (which & 0x2000) {
        if (to & 0x2000) {
            if (!(flags & 0x2000))
                ClientUpdate(0x8076, 1);
        } else {
            if (flags & 0x2000)
                ClientUpdate(0x8076, 0);
        }
    }
    if (which & 0x4000) {
        if (to & 0x4000) {
            if (!(flags & 0x4000))
                ClientUpdate(0x8078, 1);
        } else {
            if (flags & 0x4000)
                ClientUpdate(0x8078, 0);
        }
    }
}

void GLES::glPopState()
{
    glStateUpdate(state->savedFlags, 0xffffffff);
    if (state->blendTo != state->savedBlendTo || state->blendFrom != state->savedBlendFrom)
        glBlendFunc(state->savedBlendFrom, state->savedBlendTo);
    if (state->units[state->activeTexture].envMode != state->savedEnvMode) {
        s32 mode = state->savedEnvMode;
        glTexEnvxv(0x2300, 0x2200, &mode);
    }
}

void GLES::CreateIdentityMatrix(s32 *to)
{
    PMemCopy(to, &MatIdentity, sizeof(Matrix));
}

void gl_mulmat(s32 *m, const s32 *by)
{
    s32 a, b, c, d, x, y, z;
    for (s32 i = 0; i != 4; i++) {
        a = m[i], b = m[i + 4], c = m[i + 8], d = m[i + 12];
        x = FixMul(a, by[0]) + FixMul(b, by[1]) + FixMul(c, by[2]) + FixMul(d, by[3]);
        y = FixMul(a, by[4]) + FixMul(b, by[5]) + FixMul(c, by[6]) + FixMul(d, by[7]);
        z = FixMul(a, by[8]) + FixMul(b, by[9]) + FixMul(c, by[10]) + FixMul(d, by[11]);
        m[i + 12] = FixMul(a, by[12]) + FixMul(b, by[13]) + FixMul(c, by[14]) + FixMul(d, by[15]);
        m[i] = x;
        m[i + 4] = y;
        m[i + 8] = z;
    }
}

void gl_mulmat(s32 *to, const s32 *a, const s32 *b)
{
    for (s32 i = 0; i != 4; i++) {
        to[i] = FixMul(a[i], b[0]) + FixMul(a[i + 4], b[1]) + FixMul(a[i + 8], b[2]) + FixMul(a[i + 12], b[3]);
        to[i + 4] = FixMul(a[i], b[4]) + FixMul(a[i + 4], b[5]) + FixMul(a[i + 8], b[6]) + FixMul(a[i + 12], b[7]);
        to[i + 8] = FixMul(a[i], b[8]) + FixMul(a[i + 4], b[9]) + FixMul(a[i + 8], b[10]) + FixMul(a[i + 12], b[11]);
        to[i + 12] = FixMul(a[i], b[12]) + FixMul(a[i + 4], b[13]) + FixMul(a[i + 8], b[14]) + FixMul(a[i + 12], b[15]);
    }
    to[16] = 0;
}

void GLES::UpdateMatrix(const s32 *by)
{
    MatrixStack *stack = CURRENT_STACK;
    gl_mulmat(stack->items[stack->top].m, by);
    Matrix *m = &stack->items[stack->top];
    m->flags = m->flags & ~1 | 2;
}

void GLES::UpdateMatrix3x3(const s32 *by)
{
    MatrixStack *list = state->stacks.list;
    s32 mode = state->matrixMode;
    s32 *m = list[mode].items[list[mode].top].m;
    s32 a, b, c, y, z;
    for (s32 i = 0; i != 3; i++) {
        a = m[i], b = m[i + 4], c = m[i + 8];
        y = FixMul(a, by[4]) + FixMul(b, by[5]) + FixMul(c, by[6]);
        z = FixMul(a, by[8]) + FixMul(b, by[9]) + FixMul(c, by[10]);
        m[i] = FixMul(a, by[0]) + FixMul(b, by[1]) + FixMul(c, by[2]);
        m[i + 4] = y;
        m[i + 8] = z;
    }
    Matrix *top = &list[mode].items[list[mode].top];
    top->flags = top->flags & ~1 | 2;
}

void GLES::glMatrixMode(u32 mode)
{
    if (mode - 0x1700 > 2) {
        state->matrixMode = mode - 0x1700;
        ::glMatrixMode(mode);
        InvalidEnum();
    } else {
        u32 index = mode - 0x1700;
        if (index == 2)
            index = state->activeTexture + 2;
        state->matrixMode = index;
    }
}

void GLES::glPushMatrix()
{
    if (state->direct && state->matrixMode >= 3) {
        ::glPushMatrix();
        return;
    }
    MatrixStack *stack = CURRENT_STACK;
    if (stack->top < stack->limit) {
        PMemCopy(&stack->items[stack->top + 1], &stack->items[stack->top], sizeof(Matrix));
        stack->top++;
    } else {
        SetError(0x503);
    }
}

void GLES::glPopMatrix()
{
    if (state->direct && state->matrixMode >= 3) {
        ::glPopMatrix();
        return;
    }
    MatrixStack *stack = CURRENT_STACK;
    if (stack->top) {
        stack->top--;
        stack->items[stack->top].flags |= 2;
    } else {
        SetError(0x504);
    }
}

void GLES::glLoadIdentity()
{
    if (state->direct && state->matrixMode >= 3) {
        ::glLoadIdentity();
        return;
    }
    MatrixStack *stack = CURRENT_STACK;
    Matrix *m = &stack->items[stack->top];
    if (!(m->flags & 1))
        PMemCopy(m, &MatIdentity, sizeof(Matrix));
}

void GLES::glMultMatrixx(const s32 *by)
{
    if (state->direct && state->matrixMode >= 3)
        ::glMultMatrixx(by);
    else
        UpdateMatrix(by);
}

void GLES::glFrustumx(fixed left, fixed right, fixed bottom, fixed top, fixed near, fixed far)
{
    if (state->direct && state->matrixMode >= 3) {
        ::glFrustumx(left, right, bottom, top, near, far);
        return;
    }
    fixed width = right - left;
    fixed height = top - bottom;
    fixed depth = far - near;
    if (width == 0 || height == 0 || depth == 0 || near <= 0 || far <= 0)
        return;
    Matrix m;
    PMemCopy(&m, &MatIdentity, sizeof(Matrix));
    m.m[0] = FixDiv(near * 2, width);
    m.m[8] = FixDiv(right + left, width);
    m.m[5] = FixDiv(near * 2, height);
    m.m[9] = FixDiv(top + bottom, height);
    m.m[10] = -FixDiv((s64)far + near, depth);
    s64 both = (s64)far * near;
    both <<= 1;
    m.m[14] = -(s32)(both / depth);
    m.m[11] = -0x10000;
    m.m[15] = 0;
    UpdateMatrix(m.m);
    MatrixStack *stack = CURRENT_STACK;
    Matrix *current = &stack->items[stack->top];
    current->flags = current->flags & ~0x10 | 0x20;
}

// The first row changed waits in `turned` until the other one has been read for the last time.
void GLES::glRotatex(fixed angle, fixed x, fixed y, fixed z)
{
    P3DBackend *gl = state;
    if (gl->direct && gl->matrixMode >= 3) {
        ::glRotatex(angle, x, y, z);
        return;
    }
    s64 both = PSinCosd(angle);
    fixed s = both, c = both >> 32;
    MatrixStack *stack = &StackAt(gl->stacks.list, gl->matrixMode);
    s32 *m = stack->items[stack->top].m;
    s32 mx, my, mz, turned;
    if (y == 0 && z == 0) {                     // x itself is not looked at
        s32 *p = m + 4;
        m += 8;
        for (s32 i = 4; i; i--) {
            my = *p, mz = *m;
            turned = FixMul(my, c) + FixMul(mz, s);
            *m++ = FixMul(c, mz) - FixMul(my, s);
            *p++ = turned;
        }
    } else if (x == 0 && z == 0) {
        s32 *p = m + 8;
        for (s32 i = 4; i; i--) {
            mx = *m, mz = *p;
            turned = FixMul(mx, c) - FixMul(mz, s);
            *p++ = FixMul(mx, s) + FixMul(c, mz);
            *m++ = turned;
        }
    } else if (x == 0 && y == 0) {
        s32 *p = m + 4;
        for (s32 i = 4; i; i--) {
            mx = *m, my = *p;
            turned = FixMul(mx, c) + FixMul(my, s);
            *p++ = FixMul(c, my) - FixMul(mx, s);
            *m++ = turned;
        }
    } else {
        fixed sine = s, depth = z;              // the copies are the original's: they decide the places on the stack
        fixed t = 0x10000 - c;
        fixed length = FixMul(x, x) + FixMul(y, y) + FixMul(depth, depth);
        if (Abs(0x10000 - length) > 100) {
            fixed r = PFRSqrt(length);
            x = FixMul(x, r);
            y = FixMul(y, r);
            z = FixMul(z, r);
        }
        Matrix by;
        by.m[0] = c + FixMul(FixMul(x, x), t);
        fixed xy = FixMul(t, FixMul(x, y));
        fixed sz = FixMul(sine, z);
        by.m[4] = xy - sz;
        fixed xz = FixMul(t, FixMul(x, z));
        fixed sy = FixMul(y, sine);
        by.m[8] = xz + sy;
        by.m[1] = xy + sz;
        by.m[5] = c + FixMul(t, FixMul(y, y));
        fixed yz = FixMul(t, FixMul(y, z));
        fixed sx = FixMul(x, sine);
        by.m[9] = yz - sx;
        by.m[2] = xz - sy;
        by.m[6] = yz + sx;
        by.m[10] = c + FixMul(t, FixMul(z, z));
        UpdateMatrix3x3(by.m);
        return;
    }
    Matrix *top = &stack->items[stack->top];
    top->flags = top->flags & ~1 | 2;
}

void GLES::glScalex(fixed x, fixed y, fixed z)
{
    if (state->direct && state->matrixMode >= 1) {
        ::glScalex(x, y, z);
        return;
    }
    MatrixStack *stack = CURRENT_STACK;
    Matrix *m = &stack->items[stack->top];
    for (s32 i = 0; i != 4; i++) {
        m->m[i] = FixMul(x, m->m[i]);
        m->m[i + 4] = FixMul(y, m->m[i + 4]);
        m->m[i + 8] = FixMul(z, m->m[i + 8]);
    }
    m->flags = m->flags & ~1 | 2;
}

void GLES::glTranslatex(fixed x, fixed y, fixed z)
{
    if (state->direct && state->matrixMode >= 3) {
        ::glTranslatex(x, y, z);
        return;
    }
    MatrixStack *stack = CURRENT_STACK;
    Matrix *top = &stack->items[stack->top];
    s32 *m = top->m;
    m[12] += FixMul(m[0], x) + FixMul(m[4], y) + FixMul(m[8], z);
    m[13] += FixMul(x, m[1]) + FixMul(y, m[5]) + FixMul(z, m[9]);
    m[14] += FixMul(x, m[2]) + FixMul(y, m[6]) + FixMul(z, m[10]);
    m[15] += FixMul(x, m[3]) + FixMul(y, m[7]) + FixMul(z, m[11]);
    top->flags = top->flags & ~1 | 2;
}

void GLES::glGetFixedv(u32 name, s32 *to)
{
    MatrixStack *stack;
    if (name == 0xba6)
        stack = &state->stacks.list[0];
    else if (name == 0xba7)
        stack = &state->stacks.list[1];
    else
        return;
    PMemCopy(to, stack->items[stack->top].m, 16 * sizeof(s32));
}

void GLES::gluLookAtx(fixed eyeX, fixed eyeY, fixed eyeZ, fixed atX, fixed atY, fixed atZ, fixed upX, fixed upY, fixed upZ)
{
    PVector3 forward(atX - eyeX, atY - eyeY, atZ - eyeZ);
    forward.Normalize();
    PVector3 side(NO_INIT), up(upX, upY, upZ);
    side = Cross(forward, up);
    side.Normalize();
    up = Cross(side, forward);
    s32 m[16];
    m[0] = side.x;
    m[4] = side.y;
    m[8] = side.z;
    m[12] = 0;
    m[1] = up.x;
    m[5] = up.y;
    m[9] = up.z;
    m[13] = 0;
    m[2] = -forward.x;
    m[6] = -forward.y;
    m[10] = -forward.z;
    m[14] = 0;
    m[3] = 0;
    m[7] = 0;
    m[11] = 0;
    m[15] = 0x10000;
    glMultMatrixx(m);
    glTranslatex(-eyeX, -eyeY, -eyeZ);
}
