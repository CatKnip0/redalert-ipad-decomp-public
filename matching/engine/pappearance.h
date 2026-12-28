// Materials and what the renderer has to be switched to for them.
#ifndef ENGINE_PAPPEARANCE_H
#define ENGINE_PAPPEARANCE_H
#include "p3d.h"

enum { GL_FRONT_AND_BACK = 0x408, GL_AMBIENT = 0x1200, GL_DIFFUSE, GL_SPECULAR, GL_EMISSION = 0x1600, GL_SHININESS };

class PTextureManager {
public:
    s32 SetTexture(u32 id);
    void FreeTexture(u32 id);
};

struct PMaterial3D {
    u32 flags;                          // 0x00
    fixed ambient[4];                   // 0x04
    fixed diffuse[4];                   // 0x14
    fixed emission[4];                  // 0x24
    fixed specular[4];                  // 0x34
    fixed shininess;                    // 0x44
};

struct PRenderState3D {
    u32 flags;                          // 0x00
    u32 v04;
    u32 blend;                          // 0x08
};

struct PAppearance3D {
    enum { AMBIENT = 1, DIFFUSE = 2, EMISSION = 4, SPECULAR = 8, COLOR = 0x10, TEXTURE = 0x1000, CULL = 0x2000, DEPTH = 0x4000,
           PERSPECTIVE = 0x8000, ALPHA_TEST = 0x10000, SMOOTH = 0x20000, LIGHTING = 0x40000, BLEND = 0x80000, FOG = 0x100000 };
    void Update(GLES *gl, PRenderState3D &now, PTextureManager *textures) const;
    void Set(GLES *gl, PTextureManager *textures) const;
    __attribute__((always_inline)) void Materials(GLES *gl, u32 set) const
    {
        if (set & AMBIENT)
            gl->glMaterialxv(GL_FRONT_AND_BACK, GL_AMBIENT, material->ambient);
        if (set & DIFFUSE)
            gl->glMaterialxv(GL_FRONT_AND_BACK, GL_AMBIENT, material->diffuse);     // ambient again, as in the game
        if (set & EMISSION)
            gl->glMaterialxv(GL_FRONT_AND_BACK, GL_EMISSION, material->emission);
        if (set & SPECULAR) {
            gl->glMaterialxv(GL_FRONT_AND_BACK, GL_SPECULAR, material->specular);
            gl->glMaterialx(GL_FRONT_AND_BACK, GL_SHININESS, material->shininess);
        }
    }
    u32 texture;                        // 0x00
    union {
        u32 flags;                      // 0x04
        struct { u32 low : 31, high : 1; };
    };
    PMaterial3D *material;              // 0x08
    union {
        struct { u16 blendFrom, blendTo; };     // 0x0c
        u32 blend;
    };
};
#endif
