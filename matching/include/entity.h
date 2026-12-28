// CEntity: the base of units, buildings, garrisons, bridges and projectiles.
#ifndef MATCHING_ENTITY_H
#define MATCHING_ENTITY_H
#include "types.h"
#include "pmath.h"

class CUnit;
class CEntity;
class cColPair;
struct AABB;

class CStream {                         // the save file
public:
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual s32 Read(void *to, s32 size);                                           // vt+0x0c
    virtual void Write(const void *from, s32 size);                                 // vt+0x10
};

struct PMatrix3D {
    void SetupRotate(fixed angle, fixed x, fixed y, fixed z);
    void SetupRotateY(fixed angle);
    void SetupScale(fixed x, fixed y, fixed z);
    void RotateY(fixed angle);
    void TransformVectorRotOnly(PVector3 *result, const PVector3 &vector) const;
    void Transpose3x3();
    void TransformPoint(PVector3 *point) const;
    void TransformPointAffine(PVector3 *result, const PVector3 &point) const;
    void SetIdentity();
    void MultiplyGL(struct GLES *gl);
    fixed m[3][4];
};

struct CMesh {
    u8 pad_0[0x18];
    fixed muzzle_x, muzzle_z, muzzle_y; // 0x18
    u8 pad_24[0x2e - 0x24];
    u8 muzzles;                         // 0x2e
};
class CMeshKeyFrameAnimation {
public:
    CMeshKeyFrameAnimation();
    virtual ~CMeshKeyFrameAnimation();
    virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    void SetYRotate(fixed yaw);
    inline void ClearLayers() __attribute__((always_inline))
    {
        for (s32 i = 0; i < 6; i++)
            layer_flags[i] = 0;
    }
    bool EndedAnimation();
    s32 GetTexture();
    void SetBuildingAnimation(const void *meshes, s32 texture, s32 mode);
    void AddSubMesh(s32 slot);
    struct AttachPoint **GetInstantHooksForCurrentFrame(class CEntity *owner);
    inline void Loop() __attribute__((always_inline))
    {
        for (s32 i = 0; i < 6; i++)
            layer_flags[i] |= 0x100;
    }
    inline void PlayOnce() __attribute__((always_inline))
    {
        for (s32 i = 0; i < 6; i++)
            layer_flags[i] &= ~0x100;
    }
    union {
        CMesh *mesh;                    // 0x04
        class MeshSlot *models[6];
    };
    class MeshSlot *far_models[6];    // 0x1c
    u32 layer_flags[6];                 // 0x34
    s32 textures[6];                    // 0x4c
    s32 footprint_texture;              // 0x64: the scorch mark left behind
    u8 pad_68[4];
    u8 mesh_count;                      // 0x6c
    u8 pad_6d;
    union {
        u16 frame;                      // 0x6e
        u16 frames[6];
    };
    u32 frame_ms[6];                    // 0x7c
    u32 matrix_frames[6];               // 0x94: a second, always looping counter
    u32 matrix_ms[6];                   // 0xac
    u32 matrix_frame[6];                // 0xc4
    PMatrix3D matrix;                   // 0xdc
    PMatrix3D base_matrix;              // 0x10c
    PMatrix3D world_matrix;             // 0x13c
    struct AttachPoint *points[30];     // 0x16c
};

struct PickHit {
    s32 hit;
    PVector3 at;                        // 0x04
    fixed distance;                     // 0x10
    CEntity *entity;                    // 0x14
    s32 layer;                          // 0x18
};

struct Waypoint {                       // where a unit is going, and the point it guards
    fixed x, y, z;
    s32 layer;
    fixed guard_x, guard_z;             // 0x10
    s32 guard_layer;                    // 0x18
};

enum EntityFlag {
    FLAG_SKIP_UPDATE = 8,
    FLAG_HIDDEN = 0x10,
    FLAG_KEEP_ANIMATION = 0x100,
    FLAG_NO_AUTO_TARGET = 0x4000,
    FLAG_UNTARGETABLE = 0x8000,
    FLAG_FIRE_ON_MOVE = 0x800,
    FLAG_FOGGED = 0x10000,
    FLAG_ARRIVED = 0x20000,
    FLAG_SIDE_STEP = 0x40000,
    FLAG_INSIDE_CONTAINER = 0x80000,
    FLAG_NOT_SELECTABLE = 0x400
};
enum EntityClass { CLASS_UNIT = 5, CLASS_BUILDING = 6 };

#ifdef ENTITY_WITH_PARTS                // CEntity.cpp: the base class and the voice, which show in the constructor
class ISceneNode {
public:
    virtual ~ISceneNode() {}
    virtual void Update(s32 ms) = 0;
    virtual bool Render() = 0;
    virtual void AddChild() = 0;
    virtual s32 GetID() = 0;
    virtual void *GetParent() = 0;
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit) = 0;
    virtual bool IsEntity() { return false; }
    virtual void CheckFOW() {}
    virtual void CheckEmpty() {}
};
class CEntity : public ISceneNode {
#else
class CEntity {
#endif
public:
    virtual ~CEntity();                                                             // vt+0x00, vt+0x04
    virtual void Update(s32 ms);
    virtual bool Render();                                                            // vt+0x0c
    virtual void AddChild() {}
    virtual s32 GetID() { return id; }
    virtual void *GetParent() { return terrain_chunk; }
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    virtual bool IsEntity() { return true; }                                                // vt+0x20
    virtual void CheckFOW();
    virtual void CheckEmpty();
    virtual void Init() {}
    virtual void Init2(bool a) {}                                                   // vt+0x30
    virtual void ReAdd2Scene() {}
    virtual void Destructor();
    virtual void UpdateFOW(s32 ms) {}
    virtual void EnterGarrison(CEntity *container) {}                                // vt+0x40
    virtual void ExitGarrison() {}
    virtual void SetFOW(fixed x, fixed z);
    virtual void ClearFOW(fixed x, fixed z);
    virtual void SetState(s32 status) {}                                             // vt+0x50
    virtual void GetBeamStart(PVector3 *start);
    virtual s32 GetBulletId() { return 0; }
    virtual bool IsMoving() { return false; }
    virtual void Reset() {}                                                           // vt+0x60
    virtual void TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote) {}
    virtual void DoAction(s32 order, s32 target, s32 x, s32 y, s32 z, s32 layer, u8 silent) {}
    virtual void SetPosition(fixed x, fixed y, fixed z) { position.x = x; position.y = y; position.z = z; }
    virtual void SetPosition(const PVector3 &to) { position = to; }              // vt+0x70
    virtual void SetLevelY(s32 to) { layer = to; }
    virtual void AddLife(s32 hp) {}
    virtual void SetLife(s32 hp) {}
    virtual void Load2(CStream *stream) {}                                           // vt+0x80
    virtual bool GarrisonBld_AddUnit(s32 slot) { return false; }
    virtual bool GarrisonBld_IsOccupied() { return false; }
    virtual CEntity *GarrisonBld_RemoveUnitByGarrsionId(s32 place) { return 0; }
    virtual void GarrisonBld_RemoveUnitByLevelId(s32 slot) {}                                             // vt+0x90
    virtual void GarrisonBld_Evacuate(bool silent) {}
    virtual bool GarrisonBld_IsFriendly(s32 unit_owner) { return false; }
    virtual void SellBuilding() {}
    virtual void SetBuildStatus(s32 progress, s32 slot) {}                              // vt+0xa0
    virtual s32 GetTarget() { return -1; }
    virtual void SetTarget(s32 target) {}
    virtual s32 GetSubType() { return -1; }
    virtual s32 GetAction() { return -1; }                                           // vt+0xb0
    virtual s8 GetGroup() { return 0; }
    virtual bool IsSelected() { return false; }
    virtual void SetSelected(bool selected) {}
    virtual bool IsVisible() { return drawn; }                                        // vt+0xc0
    virtual s32 GetCommands() { return 0; }
    virtual fixed GetFOWRange() { return 0; }
    virtual void SetVisible(bool drawn) {}
    virtual void FireOnMove(bool on) {}                                     // vt+0xd0
    virtual s32 GetInitialLife();
    virtual fixed GetMaxSpeed() { return 0; }
    virtual fixed GetHRadius() { return FIXED(1); }
    virtual fixed GetSRadius() { return FIXED(3); }                             // vt+0xe0
    virtual void SetColStatus(s32 state) {}
    virtual s32 GetColStatus() { return 0; }
    virtual bool GetLastWP(s32 *x, s32 *z, s32 *layer) { return false; }
    virtual bool GetNextWP(s32 *x, s32 *z, s32 *layer) { return false; }        // vt+0xf0
    virtual s32 GetNNextWP(s32 index, s32 *x, s32 *z, s32 *layer) { return -1; }
    virtual void SkipWP() {}
    virtual void BuildComplete(bool silent) {}
    virtual bool SetNextWP(s32 x, s32 z, s32 layer) { return false; }            // vt+0x100
    virtual bool IsWPReached() { return false; }
    virtual void SetWPReached(bool reached) {}
    virtual bool IsAirUnit() { return false; }
    virtual bool CanAttackAir() { return false; }                                      // vt+0x110
    virtual bool CanAttackSol() { return false; }
    virtual void AddColPair(cColPair *pair) {}
    virtual void RemColPair(cColPair *pair) {}
    virtual bool IsExplozible() { return false; }                                 // vt+0x120
    virtual s32 GetTurretTarget() { return -1; }
    virtual s32 GetVeterancy() { return 0; }
    virtual s32 GetSelFrame() { return 0; }
    virtual void SetSelFrame(s32 stamp) {}                                      // vt+0x130
    virtual s8 GetArmour() { return 0; }
    virtual fixed GetSpeed() { return 0; }
    virtual bool SeenInFOW();
    virtual s32 GetFaction() { return faction; }                                    // vt+0x140
    virtual void SetFaction(s32 to) { faction = to; }
    virtual s32 GetAllegiance() { return owner; }
    virtual void SetAllegiance(s32 to) { owner = to; }
    virtual u16 SaveToFile(CStream *stream, u16 crc);                                // vt+0x150
    virtual void LoadFromFile(CStream *stream);

    CEntity(s32 a, s32 b);
    s32 Render(struct GLES *gl);          // the real signature of vt+0x0c
    void EntityConstructor(s32 kind);
    s32 GetLife();               // a unit's hit points, a garrison's men, ...
    void Release();
    void CalcScreenPos();             // to screen_x, screen_y
    void CalcScreenPos2(fixed height);
    void ScriptSetPosition(s32 x, s32 y, s32 z, bool on_ground);
    void Load(CStream *stream);

    s32 owner;                          // 0x04: 0 player, 1 opponent
    s8 kind;                            // 0x08: EntityClass
    fixed scale;                        // 0x0c
    s32 type;                           // 0x10
    union { u8 pad_14[0x1c - 0x14]; struct { s32 screen_x, screen_y; }; };    // where it was last projected
    s32 id;                             // 0x1c
    Waypoint *waypoint;                 // 0x20
    u32 flags;                          // 0x24
    s32 status;                         // 0x28
    u32 pad_2c;
    u8 octant;                          // 0x30
    s64 status_timer;                   // 0x34, ms
    s16 slot;                           // 0x3c
    bool drawn;                         // 0x3e
    s32 faction;                        // 0x40
    PVector3 move_start;                // 0x44
    PVector3 direction;                 // 0x50
#ifdef ENTITY_WITH_PARTS
    struct CellBox {
        CellBox() : x0(0), z0(0), x1(0), z1(0) {}
        s32 x0, z0, x1, z1;
    } cells;                            // 0x5c
#else
    union {                             // 0x5c: the cells a building stands on
        u8 pad_5c[0x6c - 0x5c];
        struct { s32 cell_x0, cell_z0, cell_x1, cell_z1; };
    };
#endif
#ifdef ENTITY_WITH_PARTS
    PCMPlayer sound_channel;            // 0x6c
#else
    u8 sound_channel[0x80 - 0x6c];      // 0x6c
#endif
    PVector3 position;                  // 0x80
    s32 layer;                          // 0x8c
    PVector3 forward;                   // 0x90
    PVector3 aim_flat;                  // 0x9c
    PVector3 aim_direction;             // 0xa8
    PVector3 aim_axis;                  // 0xb4
    void *terrain_chunk;                // 0xc0
    CMeshKeyFrameAnimation *body;       // 0xc4
    CMeshKeyFrameAnimation *turret;     // 0xc8
    CMeshKeyFrameAnimation *extra;      // 0xcc
    s32 body_angle;                     // 0xd0, whole degrees
    fixed prop_angle;                   // 0xd4
    fixed body_yaw, body_yaw_start, body_yaw_target;            // 0xd8
    fixed turret_yaw, turret_yaw_start, turret_yaw_target;      // 0xe4
    fixed barrel_yaw, barrel_yaw_start, barrel_yaw_target;      // 0xf0
    s32 turret_angle;                   // 0xfc, whole degrees
    union { u8 pad_100[4]; s32 pitch_angle; };    // 0x100, whole degrees
    s32 body_turn_updates;              // 0x104
    s32 turret_turn_updates;            // 0x108
    s32 stun_ms;                        // 0x10c
    void *object_110;
#ifdef ENTITY_WITH_PARTS
    s32 v114, v118;
#else
    u8 pad_114[0x11c - 0x114];
#endif
    u8 hit;                             // 0x11c
};
#endif
