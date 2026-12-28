// What the entity sources share, and the classes of the bridges and the animated scenery.
#ifndef MATCHING_ENTITIES_H
#define MATCHING_ENTITIES_H
#include "expansion.h"
#include "mesh.h"

class CBridge : public CDecorator {
public:
    CBridge(s32 slot);
    virtual ~CBridge();
    virtual void Update(s32 ms);
    virtual bool Render();
    s32 Render(GLES *gl);
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    virtual void Init2(bool a);
    virtual void ReAdd2Scene();
    virtual void Load2(CStream *stream);
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual s32 IsUsable() { return status == 0; }                                // vt+0x164
    virtual void SetUsable(bool standing);                                           // vt+0x168

    void DestroyEntitiesOnAndBelowTheBridge();
    void CalculateBridgeBluePrint();

    u8 *deck;                           // 0x17c: a byte a map cell, 1 under the bridge
    s16 script_repaired;                // 0x180, -1: none
    s16 script_destroyed;               // 0x182
};

class CControlBridge : public CDecorator {    // the hut that collapses and repairs bridges
public:
    CControlBridge(s32 slot);
    virtual ~CControlBridge();
    virtual void Update(s32 ms);
    virtual void Load2(CStream *stream);
    virtual bool IsSelected() { return selected; }
    virtual void SetSelected(bool on) { selected = on; }
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual bool NeedHit() { return true; }
    virtual void Use();                                             // vt+0x164

    s16 bridges[2];                     // 0x17c: bridge ids, -1 none
    bool selected;                      // 0x180
};

class CAnimDecorator : public CDecorator {
public:
    CAnimDecorator(s32 slot);
    virtual ~CAnimDecorator();
    virtual void Update(s32 ms);
    virtual void ReAdd2Scene();
    virtual void Load2(CStream *stream);
};

u16 Crc16_Update(const void *data, s32 size, u16 crc);
static inline void Get(CStream *stream, void *to, s32 size) { stream->Read(to, size); }
void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all);
const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model);
void CMeshKeyFrameAnimation_YDefaultRotate(CMeshKeyFrameAnimation *model, fixed angle);
void CMeshKeyFrameAnimation_Update(CMeshKeyFrameAnimation *model, s32 ms);
s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *model, GLES *gl);
extern const PMatrix3D IDENTITY;
static inline void ResetMatrices(CMeshKeyFrameAnimation *model)
{
    model->matrix = model->base_matrix;
    model->world_matrix = IDENTITY;
}
CTerrainEOS *CTerrainSceneNode_GetSectorPointer(World *world, const PVector3 *position);
void Level_DeleteEntity(s32 slot);
void CEntity_EraseCollision(CEntity *entity);
void CEntity_ApplyCollision(CEntity *entity);
bool RayAABB(const PVector3 &from, PVector3 to, const PAABB3 &box, PVector3 *at);
void *NetPacker_EncapsulatePacketTakeDamage(s32 slot, s32 damage, s32 bullet, s32 attacker);
#endif
