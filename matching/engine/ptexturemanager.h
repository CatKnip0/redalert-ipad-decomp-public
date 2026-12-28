// The textures the game has loaded, each once.
#ifndef ENGINE_PTEXTUREMANAGER_H
#define ENGINE_PTEXTUREMANAGER_H
#include "p3d.h"
#include "pbaseobject.h"
#include "pstreams.h"

class PTextureManager : public PBaseObject {
public:
    enum PTextureFormat { TEXTURE_UNKNOWN, TEXTURE_PNG, TEXTURE_OTHER, TEXTURE_PVR, TEXTURE_ATC };
    // What a texture is loaded with: bits 0-2 the environment + 1, 3-4 and 5-6 the wrapping, 7-9 and 10 the filters.
    enum { FILTERS = 0x780, ALPHA = 0x800, KEEP_SURFACE = 0x1000, SMOOTH = 0x4000, KEYED = 0x8000, NO_KEY = 0x100,
           BY_DEFAULT = 0x10000, ALWAYS_DEFAULT = 0x20000 };
    struct Texture {                    // 0x20
        PSurface *surface;              // 0x00
        u32 name;                       // 0x04: OpenGL's
        u32 hash;                       // 0x08
        u32 flags;                      // 0x0c
        u32 v10;
        s32 width, height;              // 0x14
        u16 levels;                     // 0x1c: beside the first
        u16 users;                      // 0x1e: 0 = free
    };
    PTextureManager(PDisplay *display, GLES *gl);
    virtual ~PTextureManager();
    virtual s32 AddTexture(const char *name, u32 flags, u32 how);
    virtual PSurface *LoadTexture(const char *name, s32 flags);
    s32 DetectFormat(PStream *from);    // a PTextureFormat, -1 when it cannot be read
    s32 AppendList();
    s32 CheckTexList(u32 hash, u32 flags);
    void UpdateFlags(s32 id, u32 flags);
    s32 AddTextureATC(PStream *from, u32 flags, u32 hash);
    void FreeTexture(s32 id);
    void SetTexture(s32 id);
    s32 AddTexturePVR(PStream *from, u32 flags, u32 hash);
    static s32 SetActiveTexture(GLES *gl, const PSurface *from, u32 flags, u32 how);
    s32 AddTexture(const char *name, u32 hash, PSurface *surface, u32 flags, u32 how, bool owner);      // hash 0: not looked up again
    s32 AddTextureATC(const char *name, u32 flags);
    s32 AddTexturePVR(const char *name, u32 flags);
    s32 AddTexture(const char *name, PStream *from, u32 flags, u32 how);
    s32 AddTexture(PStream *from, u32 flags, PTextureFormat format, u32 hash);

    PDisplay *display;                  // 0x04
    Texture *m_texlist;                 // 0x08
    GLES *gl;                           // 0x0c
    s32 m_count;                        // 0x10
    fixed alphaRef;                     // 0x14
    u32 defaults;                       // 0x18
};
#endif
