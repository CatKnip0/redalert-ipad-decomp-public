// The engine's OpenGL ES wrapper and the state it keeps beside the real one, as the library sees them.
#ifndef ENGINE_GLES_STATE_H
#define ENGINE_GLES_STATE_H
#include "../pmath.h"

struct Matrix {                         // 0x44
    s32 m[16];
    u32 flags;                          // 1: identity, 2: not loaded into OpenGL yet
};
struct MatrixStack {
    Matrix *items;
    u8 top, limit;
};
struct MatrixStacks {                   // modelview, projection, one per texture unit
    MatrixStack list[10];
    MatrixStack *At(s32 mode) { return list + mode; }
};
struct P3D;
struct TextureEntry;
struct TextureUnit {                    // 0x20
    s32 enabled;                        // 0x00
    u32 envMode;                        // 0x04
    u32 combine;                        // 0x08
    TextureEntry *texture;              // 0x0c
    u32 v10, v14, v18;
    fixed v1c;                          // 0x1c
};
struct PVertexArray {                   // 0x14
    s32 enabled, size;
    u32 type;
    s32 stride;
    const void *data;
};
struct DisplaySize { s32 width, height; };

struct TextureEntry {                   // 0x18
    void *pixels;
    u32 format, type;
    s32 v0c;
    u32 v10, v14;
};

class PDisplay;
class PDrawableSurface;

struct P3DBackend {
    P3DBackend(P3D *gl, PDisplay *display, PDrawableSurface *surface) __attribute__((noinline));
    ~P3DBackend();
    s32 Init(PDisplay *display);
    static P3DBackend *Create(P3D *gl, PDisplay *display, PDrawableSurface *surface);
    void Pointer(s32 size, u32 type, s32 stride, const void *data, PVertexArray *array);
    void glBlendFunc(s32 from, s32 to);

    P3D *gl;                            // 0x0000
    u32 v04;
    TextureEntry *texture;              // 0x0008: the bound one
    void *v0c;
    s32 v10;
    u32 arrayFormats;                   // 0x0014
    u32 maxTextureUnit;                 // 0x0018
    Matrix modelview[32];               // 0x001c
    Matrix projection[2];               // 0x089c
    Matrix textureMatrices[8][2];       // 0x0924
    MatrixStacks stacks;                // 0x0d64
    u8 pad_db4[0xe3c - 0xdb4];
    s32 matrixMode;                     // 0x0e3c: index into stacks
    s32 width, height;                  // 0x0e40
    u32 clearColor;                     // 0x0e48
    u32 v_e4c;
    u32 color;                          // 0x0e50
    u32 v_e54;
    s32 depthMask;                      // 0x0e58
    u32 depthFunc;                      // 0x0e5c
    s32 v_e60;
    u32 v_e64;
    u32 alphaFunc;                      // 0x0e68
    fixed alphaRef;                     // 0x0e6c
    u32 cullFace;                       // 0x0e70
    u32 frontFace;                      // 0x0e74
    u32 shadeModel;                     // 0x0e78
    u8 pad_e7c[0xe90 - 0xe7c];
    TextureUnit units[8];               // 0x0e90
    TextureEntry textures[256];         // 0x0f90
    u32 activeTexture;                  // 0x2790
    u32 clientTexture;                  // 0x2794
    u32 pad_2798[2];
    fixed v_27a0;
    u32 pad_27a4;
    s32 perspectiveNicest;              // 0x27a8
    s32 scissorX, scissorY, scissorWidth, scissorHeight;    // 0x27ac
    u8 pad_27bc[0x27c4 - 0x27bc];
    PVertexArray vertices;              // 0x27c4
    PVertexArray normals;               // 0x27d8
    PVertexArray colors;                // 0x27ec
    PVertexArray texCoords[8];          // 0x2800
    u8 pad_28a0[0x2980 - 0x28a0];
    u32 ambient, v_2984, diffuse;       // 0x2980
    s32 v_298c, v_2990;
    u32 pad_2994[3];
    s32 v_29a0, v_29a4;
    fixed v_29a8;
    s32 v_29ac;
    u8 pad_29b0[0x2c5c - 0x29b0];
    s32 viewX, viewY, viewWidth, viewHeight;    // 0x2c5c
    u32 flags;                          // 0x2c6c: what is switched on
    u32 cullBits;                       // 0x2c70
    u32 appliedFlags;                   // 0x2c74: what OpenGL was told last
    u32 savedFlags;                     // 0x2c78
    u32 pad_2c7c;
    u32 blendMode;                      // 0x2c80
    s32 blendFrom, blendTo;             // 0x2c84
    s32 savedBlendFrom, savedBlendTo;   // 0x2c8c
    u32 savedEnvMode;                   // 0x2c94
    s32 error;                          // 0x2c98
    u8 pad_2c9c[0x2e90 - 0x2c9c];
    DisplaySize *display;               // 0x2e90
    s32 direct;                         // 0x2e94: the matrices are kept here, not in OpenGL
    s32 v_2e98;
    s32 orientation;                    // 0x2e9c
    u8 pad_2ea0[0x3140 - 0x2ea0];
    u32 v_3140, v_3144;
    u16 noTexture;                      // 0x3148: the pixel of a texture without pixels
    u8 pad_314a[0x38b0 - 0x314a];
};

static inline MatrixStack &StackAt(MatrixStack (&stacks)[10], s32 mode) { return stacks[mode]; }
#define CURRENT_STACK (&StackAt(state->stacks.list, state->matrixMode))

struct GLES {
    GLES();
    ~GLES();
    void Init();
    void SetError(s32 error) __attribute__((noinline));
    void InvalidEnum() __attribute__((noinline));
    void glBindTexture(u32 target, u32 texture);
    void glBlendFunc(u32 from, u32 to);
    void glClear(u32 mask);
    void glClearColorx(fixed r, fixed g, fixed b, fixed a);
    void glColor4x(fixed r, fixed g, fixed b, fixed a);
    void glCompressedTexImage2D(u32 target, s32 level, u32 format, s32 w, s32 h, s32 border, s32 size, const void *data);
    void glDeleteTextures(s32 count, const u32 *names);
    void glDepthMask(u8 on);
    void glGenTextures(s32 count, u32 *names);
    void glGetIntegerv(u32 name, s32 *to);
    void glMaterialx(u32 face, u32 name, s32 value);
    void glMaterialxv(u32 face, u32 name, const s32 *values);
    void glPixelStorei(u32 name, s32 value);
    void glScissor(s32 x, s32 y, s32 w, s32 h);
    void glTexImage2D(u32 target, s32 level, s32 internal, s32 w, s32 h, s32 border, u32 format, u32 type, const void *data);
    u32 glGetError();
    const u8 *glGetString(u32 name);
    void UpdateDisableEnable();
    void glDrawElements(u32 mode, s32 count, u32 type, const void *indices);
    void glDrawArrays(u32 mode, s32 first, s32 count);
    void DisableEnable(u32 what, u32 on);
    void glEnable(u32 what);
    void glDisable(u32 what);
    void glPushMatriciesSetIdentity();
    void glPopMatricies();
    void glPushState();
    void glPopState();
    void glActiveTexture(u32 unit);
    void glAlphaFuncx(u32 func, fixed ref);
    void glClientActiveTexture(u32 unit);
    void glCullFace(u32 mode);
    void glDepthFunc(u32 func);
    void glFrontFace(u32 mode);
    void glHint(u32 target, u32 mode);
    void glShadeModel(u32 mode);
    void glTexEnvxv(u32 target, u32 name, const s32 *values);
    void glTexEnvx(u32 target, u32 name, s32 value);
    void glTexParameterx(u32 target, u32 name, s32 value);
    void ClientUpdate(u32 array, u8 on);
    void glEnableClientState(u32 array);
    void glDisableClientState(u32 array);
    void glColorPointer(s32 size, u32 type, s32 stride, const void *data);
    void glNormalPointer(u32 type, s32 stride, const void *data);
    void glTexCoordPointer(s32 size, u32 type, s32 stride, const void *data);
    void glVertexPointer(s32 size, u32 type, s32 stride, const void *data);
    void glViewport(s32 x, s32 y, s32 w, s32 h);
    void glStateUpdate(u32 flags, u32 which);
    void CreateIdentityMatrix(s32 *to);
    void UpdateMatrix(const s32 *by);
    void UpdateMatrix3x3(const s32 *by);
    void glMatrixMode(u32 mode);
    void glPushMatrix();
    void glPopMatrix();
    void glLoadIdentity();
    void glMultMatrixx(const s32 *by) __attribute__((noinline));
    void glFrustumx(fixed left, fixed right, fixed bottom, fixed top, fixed near, fixed far);
    void glRotatex(fixed angle, fixed x, fixed y, fixed z);
    void glScalex(fixed x, fixed y, fixed z);
    void glTranslatex(fixed x, fixed y, fixed z);
    void glGetFixedv(u32 name, s32 *to);
    void gluLookAtx(fixed eyeX, fixed eyeY, fixed eyeZ, fixed atX, fixed atY, fixed atZ, fixed upX, fixed upY, fixed upZ);

    P3DBackend *state;                  // 0x00
    u32 pushed;                         // 0x04: the matrices glPushMatriciesSetIdentity saved
    u32 extensions;                     // 0x08
};
#endif
