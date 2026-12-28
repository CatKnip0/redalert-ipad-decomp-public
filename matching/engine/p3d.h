// The renderer: the OpenGL wrapper with the display it draws to.
#ifndef ENGINE_P3D_H
#define ENGINE_P3D_H
#include "pdisplay.h"
#include "gles/gles_state.h"

enum P3DBlendModes { BLEND_NONE, BLEND_ALPHA, BLEND_ADD, BLEND_ONE = 4 };

enum { GL_ONE = 1, GL_TRIANGLE_FAN = 6, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_DST_COLOR = 0x306, GL_SRC_COLOR = 0x300,
       GL_ALWAYS_GREATER = 0x204, GL_BACK = 0x405, GL_CW = 0x900, GL_LIGHTING = 0xb50, GL_FOG = 0xb60, GL_CULL_FACE = 0xb44,
       GL_DEPTH_TEST = 0xb71, GL_ALPHA_TEST = 0xbc0, GL_BLEND = 0xbe2, GL_PERSPECTIVE_CORRECTION_HINT = 0xc50, GL_TEXTURE_2D = 0xde1,
       GL_FASTEST = 0x1101, GL_NICEST, GL_SHORT = 0x1402, GL_FLOAT = 0x1406, GL_FIXED = 0x140c, GL_FLAT = 0x1d00, GL_SMOOTH,
       GL_MODULATE = 0x2100, GL_TEXTURE_ENV = 0x2300, GL_TEXTURE_ENV_MODE = 0x2200, GL_REPLACE = 0x1e01,
       GL_VERTEX_ARRAY = 0x8074, GL_NORMAL_ARRAY, GL_COLOR_ARRAY, GL_TEXTURE_COORD_ARRAY = 0x8078, GL_MAX_TEXTURE_UNITS = 0x84e2,
       GL_UNSIGNED_BYTE = 0x1401, GL_RGB = 0x1907, GL_RGBA, GL_LUMINANCE, GL_LUMINANCE_ALPHA, GL_VENDOR = 0x1f00, GL_EXTENSIONS = 0x1f03,
       GL_NEAREST = 0x2600, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T,
       GL_UNPACK_ALIGNMENT = 0xcf5, GL_UNSIGNED_SHORT_4_4_4_4 = 0x8033, GL_UNSIGNED_SHORT_5_5_5_1, GL_UNSIGNED_SHORT_5_6_5 = 0x8363,
       GL_PALETTE4_RGB8 = 0x8b90, GL_PALETTE4_RGBA8, GL_PALETTE4_R5_G6_B5, GL_PALETTE4_RGBA4, GL_PALETTE4_RGB5_A1,
       GL_PALETTE8_RGB8, GL_PALETTE8_RGBA8, GL_PALETTE8_R5_G6_B5, GL_PALETTE8_RGBA4, GL_PALETTE8_RGB5_A1 };

struct P3D : GLES {
    P3D(PDisplay *display) : display(display) { state = 0; }
    ~P3D();
    void FillRect(s32 x, s32 y, u32 w, u32 h, u32 color, P3DBlendModes mode);
    void Rectangle(s32 x, s32 y, s32 w, s32 h, u32 color, P3DBlendModes mode);
    void HLine(s32 x, s32 y, s32 length, u32 color, P3DBlendModes mode) __attribute__((noinline));
    void VLine(s32 x, s32 y, s32 length, u32 color, P3DBlendModes mode) __attribute__((noinline));
    void UpdateViewPort();
    bool Init(PDisplay *display, PDrawableSurface *surface);
    void ReconfigureDisplay();
    static P3D *Create(PDisplay *display, PDrawableSurface *surface);
    static void CopyTexData(void *to, u32 x, u32 y, u32 stride, u32 type, const PSurface *from, const PRect *part, u32 flags, u32 format);

    PDisplay *display;                  // 0x0c
    PDisplayProperties properties;      // 0x10
    s32 viewWidth, viewHeight;          // 0x40
    s32 scaleX, scaleY;                 // 0x48
};
#endif
