// The ground: the terrain, its patches of 16 by 16 cells, the fog sheet and the ghosts it keeps.
#ifndef MATCHING_TERRAIN_H
#define MATCHING_TERRAIN_H
#include "level.h"
#include "gles.h"
#include "pfile.h"
#include "building.h"
#include "decorator.h"
#include "entities.h"
#include "vector_inline.h"

struct PTouchState { s32 pad_0; u32 before, held; };
PTouchState *CKeyController_GetInstance();
const PAABB3 *Level_GetBuildingBoundingBox(s32 type);
bool Utils_TgaLoader(const char *path, u8 **pixels, s32 *width, s32 *height, s32 *bpp, u8 **palette);
struct PPlane3 {
    PVector3 normal;
    fixed d;
    void Create(const PVector3 &a, const PVector3 &b, const PVector3 &c);
};
PVector3 Vec16_16_Negate(const PVector3 &v);
PVector3 Vec16_16_Scale(const PVector3 &v, fixed by);
extern const PVector3 AXIS_Y;
extern u8 g_TerrainColourMode, g_DbgTerrainTextureEnabled, g_DbgTerrainModulate, g_DbgTerrainShadeMode;
extern u8 g_DbgMeshColourModulate, g_DbgDrawMeshBoxes;
extern s32 g_SceneDrawCount, g_DrawListCount, g_DrawListKeys[], g_DrawListTexture;
extern CEntity *g_DrawList[];

class cBuildingShadow {                 // what stays in the fog where a building was
public:
    cBuildingShadow();
    virtual ~cBuildingShadow();
    void SetAnim(s32 mesh);
    bool IsInFOW();
    s32 Render(GLES *gl);
    CMeshKeyFrameAnimation *model;      // 0x04
    PVector3 position;                  // 0x08
    PMatrix3D matrix;                   // 0x14
};

class ISceneNode;

template <class T> class CList {
public:
    CList(T value, CList *next) : next(next), value(value) {}
    CList() : next(0) {}
    virtual ~CList() {}
    void RemoveAt(s32 index);
    void Clear();
    CList *next;                        // 0x04
    T value;                            // 0x08
};

template <class T>
struct CListIterator {
    CList<T> *at;
    CListIterator(const CList<T> &list) : at(list.next) {}
    ~CListIterator() {}
    bool More() const { return at != 0; }
    T Get() const { return at->value; }
    void Advance() { at = at->next; }
    bool Read(T *value) { if (at) { *value = at->value; return true; } return false; }
    bool Take(T *value) { if (at) { *value = at->value; at = at->next; return true; } return false; }
    T Next()
    {
        T value = at->value;
        at = at->next;
        return value;
    }
};

class PSceneNodeBase {                  // ISceneNode; CSceneManager.cpp declares that name for itself
public:
    virtual ~PSceneNodeBase() {}
};

class CTerrainPatch : public PSceneNodeBase {   // 16 by 16 cells
public:
    CTerrainPatch();
    virtual ~CTerrainPatch();
    virtual void Update(s32 ms);                                                    // vt+0x08
    virtual s32 Render(GLES *gl);
    virtual void AddChild(CEntity *entity);                                        // vt+0x10
    virtual s32 GetID();
    virtual s32 GetParent();                                                         // vt+0x18
    virtual s32 RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    bool RemoveSceneNode(CEntity *entity);
    void RemUnit(CUnit *unit);
    void RemAllUnits();
    void RefreshFOW();
    void AddBridge(CEntity *bridge);
    void AddShadow(s32 mesh, const PVector3 *position, const PMatrix3D &matrix);
    s32 RenderRet(GLES *gl, s32 *triangles);
    s32 DrawEntities(GLES *gl);
    s32 RenderBridges(GLES *gl);

    PAABB3 box;                         // 0x04
    PVector3 origin;                    // 0x1c
    struct PFloat3 *vertices;           // 0x28
    fixed *uvs;                         // 0x2c
    fixed *fine_uvs;                    // 0x30, for the build grid texture
    u32 *lit, *shown;                   // 0x34
    u32 *layer_colours[2];              // 0x3c, what the collision map holds, for debugging
    u16 *indices;                       // 0x44
    u16 *flat_indices;                  // 0x48, with flat tiles as two triangles
    s32 index_count, flat_index_count;  // 0x4c
    CList<CEntity *> entities;          // 0x54
    CList<CEntity *> bridges;           // 0x60
    CAutoVec<CBridge *> decks;           // 0x6c, bridges whose deck crosses this patch
    CAutoVec<cBuildingShadow *> ghosts; // 0x80
    CAutoVec<CUnit *> viewers;          // 0x94
    s32 id;                             // 0xa8
    s32 chunk;                          // 0xac
    s32 index_x, index_z;               // 0xb0
};

struct PFloat3 {
    union { struct { float x, y, z; }; float at[3]; };
};

struct PAtlasTile {                     // a record of _tileset.bin
    s16 u, v, w, h;
    u8 turn;
};
#endif
