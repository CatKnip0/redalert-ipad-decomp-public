// Sprites (.spr files), their textures and the batch that draws them.
#ifndef MATCHING_SPRITES_H
#define MATCHING_SPRITES_H
#include "types.h"
#include "gles.h"
#include "hud.h"
#include "path.h"

void *newArrFunc(u32 size, u32 count);        // the byte size is stored before the block
void deleteArrFunc(void *block);
#define ARRAY_LENGTH(a) ((s32)(((u32 *)(a))[-1] >> 2))
#define SAFE_FREE(a) do { if (a) { deleteArrFunc(a); a = 0; } } while (0)

#ifndef IMAGE_DEFINED                   // image.cpp needs the picture as a member of its own
struct Image {                          // a texture or a part of one
    ~Image();
    Image() {}
    Image(void *data, s32 a, s32 size);
    bool loaded;                        // 0x00
    u8 pad_01[3];
    u16 width, height;                  // 0x04
    s32 format;                         // 8: as color takes it
    s32 draw_mode;                      // 0x0c
    u8 *pixels;                         // 0x10: the decoded picture, until it is uploaded
    bool keep;                          // 0x14: its texture belongs to someone else
    u32 texture;                        // 0x18
    s32 tex_height;                     // 0x1c
    s32 v_shift;                        // 0x20: texture coordinates are shifted up by these
    s32 managed;                        // 0x24: loaded by the texture manager
    s32 rows_used;                      // 0x28
    s32 tex_width;                      // 0x2c
    s32 u_shift;                        // 0x30
    u8 pad_34[0x3c - 0x34];
};
#endif
Image *SDKUtils_createImage(void *data, s32 a, s32 size);
Image *SDKUtils_createRGBImage(u32 *pixels, s32 w, s32 h, bool alpha);
void SDKImage_release(Image *image, GLES *gl);

struct InStream {                       // a file read into memory
    InStream(s32 resource);             // from the pack
    InStream(const char *path);
    ~InStream();
    void close();
    s32 read();                     // -1 at the end; the function path.h calls SDKInputStream_read
    s32 getLength();
    s32 available();
    s32 read(void *to, s32 offset, s32 size);
    struct StreamRep *rep;              // text.cpp
};
s32 SDKInputStream_readInt(InStream *in);

struct Vec2i { s32 x, y; };
bool Rectangle_EmptyIntersection(const HudRect &a, const HudRect &b);
u32 sqrti(u32 v);
Vec2i Vec2_Divide(const Vec2i &v, s32 by);

// mode bits of the batch
#define BATCH_COLOUR        0x01
#define BATCH_TEXTURE       0x02
#define BATCH_ALPHA_TEST    0x04
#define BATCH_BLEND_ALPHA   0x08
#define BATCH_BLEND_ADD     0x10
#define BATCH_BLEND_MULTIPLY 0x20

class SDKGraphics : public Graphics {
public:
    SDKGraphics() {}
    explicit SDKGraphics(void *canvas);
    virtual ~SDKGraphics();
    virtual void drawRegion(void *image, s32 u, s32 v, s32 w, s32 h, s32 transform, s32 x, s32 y, s32 anchor);
    virtual s32 getColor();                                            // vt+0x08
    virtual void setColor(s32 colour);                                 // vt+0x0c
    bool InitGL();
    bool ReInitGL();
    static s32 *p_triagle(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2);
    static s32 *p_quad_list(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1);
    static s32 *t_triagle(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2);
    static s32 *p_triangle_list(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2);
    static s32 *p_quad_list(s32 *to, const HudRect &r);
    static s32 *t_quad_list(s32 *to, const HudRect &r);
    static s32 *t_rot_quad_list(s32 *to, const HudRect &r);
    static s32 *t_triangle_list(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2);
    static s32 *t_quad_list(s32 *to, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2, s32 u3, s32 v3);

    void DisableScreenOffset();
    void AddRect(s32 x0, s32 y0, s32 x1, s32 y1);
    void flush();
    void color(s32 r, s32 g, s32 b, s32 a);
    void SetOffsets(s32 width, s32 height, s32 x, s32 y);
    void ResetMode();
    HudRect getClip();
    s32 SinDeg(s32 degrees);
    s32 SinTenthDeg(s32 angle);
    s32 CosDeg(s32 degrees);
    s32 _cos2(s32 angle);
    void setup_next_blend();
    void toscreen();
    void fillTriangle(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2);
    void DrawTexturedTriangle(Image *image, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2, s32 x, s32 y);
    void drawLine(s32 x0, s32 y0, s32 x1, s32 y1, bool blend);
    void drawRect(s32 x, s32 y, s32 w, s32 h);
    void fillRect(s32 x, s32 y, s32 w, s32 h, bool blend);
    void FillRectBlended(s32 x, s32 y, s32 w, s32 h);
    void setClip(s32 x, s32 y, s32 w, s32 h);
    void setClip(const HudRect &r);
    void ResetOffsets();
    void DrawImageInRect(Image *image, HudRect from, const HudRect &to, s32 transform);
    void PushTriangle(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2);
    void PushRect(const HudRect &r);
    void quad_list(s32 x0, s32 y0, s32 x1, s32 y1, s32 u0, s32 v0, s32 u1, s32 v1, s32 u2, s32 v2,
        s32 u3, s32 v3, s32 u_shift, s32 v_shift);
    void triangle_list(s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 u0, s32 v0, s32 u1, s32 v1,
        s32 u2, s32 v2, s32 u_shift, s32 v_shift);
    void line_default(s32 x0, s32 y0, s32 x1, s32 y1);
    void line(s32 x0, s32 y0, s32 x1, s32 y1, bool blend);
    void fill_opaque_rect(s32 x, s32 y, s32 w, s32 h);
    void drawRGB(const u32 *pixels, s32 offset, s32 stride, s32 x, s32 y, s32 w, s32 h, bool alpha);
    void drawTRegionRot(Image *image, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 u0, s32 v0, s32 u1, s32 v1,
        s32 u2, s32 v2, s32 x, s32 y, fixed angle);

    // screen pixels to clip space
    s32 ClipX(s32 x) { return (x * scale_x >> 7) - origin.x; }
    s32 ClipY(s32 y) { return origin.y - (y * scale_y >> 7); }

    s32 scale;                          // 0x04: of the screen, 8.8
    struct Origin {                     // of the screen in clip space, and what it was before screen mode
        Origin() { x = 0; saved_x = 0; y = 0; saved_y = 0; }
        s32 x, y, saved_x, saved_y;
    } origin;                           // 0x08
    s32 saved_scale_x;                  // 0x18
    bool screen_mode;                   // 0x1c
    u8 pad_1d[0x20 - 0x1d];
    void *display;                      // 0x20
    GLES *gl;                           // 0x24
    s32 scale_x, scale_y;               // 0x28
    s32 vertices[0x3000 / 4];           // 0x30
    s32 *vertex_end;                    // 0x3030
    s32 uvs[0x2000 / 4];                // 0x3034
    s32 *uv_end;                        // 0x5034
    s32 forced_mode;                    // 0x5038: instead of the image's own
    u32 mode;                           // 0x503c
    u32 applied_mode;                   // 0x5040
    u32 bound_texture;                  // 0x5044
    u32 texture;                        // 0x5048
    s32 managed;                        // 0x504c
    u32 applied_colour;                 // 0x5050
    u32 colour;                         // 0x5054: ARGB
    s32 tex_env;                        // 0x5058
    s32 screen_width, screen_height;    // 0x505c
    s32 scissor_x, scissor_y, scissor_w, scissor_h;    // 0x5064
    u8 pad_5074[0x5084 - 0x5074];
    s32 triangles;                      // 0x5084: drawn so far
    struct Clip : HudRect { Clip() { x0 = 0; x1 = 0; y0 = 0; y1 = 0; } } clip;    // 0x5088
    bool flag_5098;                     // 0x5098
    struct Point { s32 x, y; Point() : x(0), y(0) {} } points[32];    // 0x509c: not used by any code written so far
};

// flags
#define SPRITE_CACHE        0x01
#define SPRITE_PIXEL_DATA   0x10        // palettes and packed modules in place of a texture
#define SPRITE_LOADED       0x80

class cSprite {
public:
    cSprite() { dynamic_ctor(); }
    ~cSprite();
    void dynamic_ctor();
    static void DecoderClip(s32 x, s32 y, s32 w, s32 h);
    void Decode(s32 format, u32 *palette, u8 *alpha, u8 *data, s32 offset, s32 w, s32 h, u32 *out, s32 stride,
        s32 x, s32 y, s32 transform);
    void DecodeP128RLEDrawLight(u32 *palette, u8 *data, s32 offset, s32 width, u32 *out, s32 at, s32 line_step, s32 step,
        s32 rows, s32 skip, s32 line_skip);
    s32 GetAnimFrameXOff(s32 anim, s32 step);
    s32 GetAnimFrameYOff(s32 anim, s32 step);
    u8 GetFrameModule(s32 frame, s32 n);
    u8 GetAnimFrameTime(s32 anim, s32 step);
    s32 GetAnimTime(s32 anim);
    u8 GetAnimFrameId(s32 anim, s32 step);
    u32 *DecodeModule(s32 module, s32 transform);
    void SetTexture(Image *image, s32 index);
    void dynamic_dtor();
    Image *CacheModule(s32 module);
    void LoadGraphics(InStream *in);
    void Load(InStream *in);
    void DrawFrameModule(s32 frame, s32 n, s32 x, s32 y, const s32 *scale);
    void DrawFrameModuleScaledFlipped(s32 frame, s32 n, s32 x, s32 y, s32 flip, const s32 *scale);
    void DrawFrameScaledFlipped(s32 frame, s32 x, s32 y, s32 flip, const s32 *scale);
    void DrawAnimStepScaled(s32 anim, s32 step, s32 x, s32 y, s32 flip, const s32 *scale);
    void DrawModule(s32 module, s32 x, s32 y, s32 transform);
    void DrawFrameModule(s32 frame, s32 n, s32 x, s32 y, s32 flip);
    void DrawFrame(s32 frame, s32 x, s32 y, s32 flip);
    HudRect RectFrame(s32 frame, s32 x, s32 y, s32 flip);
    void DrawFrame(s32 frame, s32 x, s32 y, const s32 *scale);
    void DrawFrameAnchored(s32 frame, s32 x, s32 y, s32 flip, u32 anchor);
    void DrawAnimFrame(s32 anim, s32 step, s32 x, s32 y, s32 flip);
    void DrawRotModule(s32 module, s32 x, s32 y, s32 pivot_x, s32 pivot_y, s32 unused, s32 angle);
    void DrawArcModule(s32 module, s32 x, s32 y, s32 transform, s32 degrees);
    void RemImage(s32 index);
    void CleanImages();
    void loadSpriteGraphics(s32 resource, s32 unused);
    void ReplaceTextureFile(const char *path);
    void Release();

    u32 flags;                          // 0x00
    s32 module_count;                   // 0x04
    s16 *module_x, *module_y;           // 0x08: in the texture
    s16 *module_w, *module_h;           // 0x10
    s32 frame_count;                    // 0x18
    s16 *frame_start;                   // 0x1c: first frame module of each frame, one more at the end
    s32 fmodule_count;                  // 0x20
    s16 *fmodule_x, *fmodule_y;         // 0x24
    u8 *fmodule_module;                 // 0x2c
    u8 *fmodule_flags;                  // 0x30
    s32 anim_count;                     // 0x34
    s16 *anim_start;                    // 0x38: first step of each animation, one more at the end
    s32 step_count;                     // 0x3c
    s16 *step_x, *step_y;               // 0x40
    u8 *step_frame;                     // 0x48
    u8 *step_time;                      // 0x4c
    u8 *step_flags;                     // 0x50
    s32 palette;                        // 0x54: which texture or palette is drawn
    Image **textures;                   // 0x58
    void *v5c;
    void **v60;
    Image ***cache;                     // 0x64: decoded modules, by palette
    s32 format;                         // 0x68: of the packed pixels
    s32 bits;                           // 0x6c
    s32 *module_offset;                 // 0x70
    u8 *module_data;                    // 0x74
    u32 **palettes;                     // 0x78
    u8 **v7c;
    s32 map_index;                      // 0x80: -1 when module numbers are not remapped
    u8 **maps;                          // 0x84
};

void XSprite_SetGraphics(SDKGraphics *graphics);
u32 XSprite_CombineFlags(u32 flip, u32 by);
s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation);
void XSprite_static_ctor();
void XSprite_static_dtor();
Image **loadImageObjectWithPalette(s32 resource);
Image **Image_LoadListFromFile(const char *path);
s16 *InStream_ReadBytesAsU16(InStream *in, s32 count, s16 *to, s32 unused);
u8 *ReadByteArray(InStream *in, s32 count, u8 *to, s32 unused);
s16 *ReadShortArray(InStream *in, s32 count, s16 *to, s32 unused);
cSprite *XSprite_loadSprite(s32 sprite_resource, s32 texture_resource);
HudRect UnionRects(const HudRect &a, const HudRect &b);
#endif
