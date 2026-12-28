// The engine's mesh: lists of indices, vertex arrays, materials and appearances.
#ifndef ENGINE_PMESH3D_H
#define ENGINE_PMESH3D_H
#include "phierarchy.h"
#include "pappearance.h"
#include "piff.h"
#include "parrays3d.h"

struct PMesh3DLoader;
struct PMeshLoaderOptions {
    u32 v00, v04;
    PMesh3DLoader *loaders;             // 0x08
};

class PMesh3D : public PHierarchyNode {
public:
    struct List {
        s32 count;                      // 0x00
        s32 hidden;                     // 0x04: not drawn when negative
        s32 offset;                     // 0x08: from the end of this header
        u16 mode, type;                 // 0x0c
        u16 appearance;                 // 0x10
        u16 v12;
    };
    struct MeshData {
        enum { OWN_VERTICES = 1, OWN_LISTS = 2, OWN_COORDS = 4, OWN_APPEARANCES = 8, OWN_MATERIALS = 0x10, OWN_NORMALS = 0x20,
               OWN_COLORS = 0x40, OWN_TEXTURES = 0x80 };
        List **lists;                   // 0x00
        PVertexArray3D *vertices, *coords;      // 0x04
        PVertexArray3D *colors, *normals;       // 0x0c
        s32 owns;                       // 0x14
        s32 count;                      // 0x18: of lists
        u32 v1c;
    };
    PMesh3D(PTextureManager *textures);
    virtual ~PMesh3D();
    virtual PHierarchyNode *Clone(bool children);
    virtual void FreeResources(MeshData *data);                                     // vt+0x0c
    virtual MeshData *AllocMeshData() const;
    virtual s32 Render(GLES *gl, PRenderState3D &now) const;                        // vt+0x14
    virtual s32 Render(GLES *gl) const;
    virtual s32 HandleChunk(PIFFReader &reader, u32 id, u32 size, PMeshLoaderOptions &options);    // vt+0x1c
    virtual s32 CopyMeshData(MeshData *to, MeshData *from) const;
    MeshData *CloneMeshData(MeshData *from) const;
    s32 CopyData(PMesh3D *from, bool children);
    void FreeResources();
    PMaterial3D *SetMaterials(PMaterial3D *materials, s32 count);
    PAppearance3D *SetAppearances(PAppearance3D *appearances, s32 count);
    void setup_lists(GLES *gl) const;
    u16 appearanceCount, appearanceBase;    // 0x14
    u16 materialCount;                  // 0x18
    MeshData *shown, *data;             // 0x1c
    PAppearance3D *appearances;         // 0x24
    PMaterial3D *materials;             // 0x28
    PTextureManager *textures;          // 0x2c
    u32 v30;
};

struct PMesh3DLoader {
    virtual ~PMesh3DLoader();
    virtual s32 HandleChunk(PMesh3D *mesh, PIFFReader &reader, u32 id, u32 size, PMeshLoaderOptions &options);  // vt+0x08
    u8 pad_4[0x20 - 4];
    PMesh3DLoader *next;                // 0x20
};
#endif
