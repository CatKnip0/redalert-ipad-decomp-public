// The game's own classes, as far as the matching sources need them: known members, and padding between them.
#ifndef MATCHING_GAME_H
#define MATCHING_GAME_H

#include "unit.h"

class CTerrainPatch;                    // terrain.h
template <class T> class CList;
struct PAtlasTile;
struct GLES;
struct Terrain {                        // the game's CTerrainEOS
    virtual ~Terrain();
    virtual u8 RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);  // vt+0x08
    virtual void Load(s32 tiles_x, s32 tiles_z, s32 unit, s32 per_patch, const PAtlasTile *atlas,
                       const s16 *map, const u8 *turns, s32 atlas_size);            // vt+0x0c
    virtual void LoadCollisionMapFromTga(const char *path);                                // vt+0x10
    CTerrainPatch *patches;             // 0x04
    CTerrainPatch **visible;            // 0x08
    s32 patch_count, visible_count;     // 0x0c
    s32 patches_x, patches_z;           // 0x14
    s32 tiles_x, tiles_z;               // 0x1c, a tile is 4 by 4 cells
    s32 unit;                           // 0x24, a cell's size in world units
    s32 cell_size;                      // 0x28
    s32 patch_units;                    // 0x2c
    fixed patch_size;                   // 0x30
    s32 per_patch;                      // 0x34, tiles along a patch's side
    s32 height_bpp;                     // 0x38
    bool height_flipped;                // 0x3c
    s32 height_width, height_height;    // 0x40
    u8 *height_pixels;                  // 0x48
    bool show_footprints;               // 0x4c, the building grid over the ground
    u16 cells_x, cells_z;               // 0x4e
    u16 width;                          // 0x52
    union {
        u8 *blocked[4];                 // 0x54, per layer
        struct {
            u8 *grid[2];                // 0x54
            u8 *grid_loaded;            // 0x5c
            s32 play_x0, play_z0, play_x1, play_z1;                                 // 0x60
        };
    };
    u16 *zone_refs[2];                  // 0x70
    s32 build_grid_texture;             // 0x78
    PVector3 place;                     // 0x7c, the building being placed
    s32 place_type;                     // 0x88
    bool place_shown, place_ok;         // 0x8c
    PVector3 *fog_points;               // 0x90
    u8 *fog_colours;                    // 0x94, RGBA
    u16 *fog_indices;                   // 0x98
    u16 *fog_indices_coarse;            // 0x9c
    u8 *fog_viewers;                    // 0xa0
    u8 *fog_fade;                       // 0xa4
    CAutoVec<s32> fading;               // 0xa8
    s32 fog_index_count, fog_index_count_coarse;                                    // 0xbc
    s32 fog_nz, fog_nx;                 // 0xc4
    s32 fog_spacing;                    // 0xcc
    PAABB3 fog_box;                     // 0xd0

    Terrain();
    void GenerateSmFOW(u16 *out);
    void GenerateFOWRec(u16 *out, s32 at, s32 nx, s32 nz, s32 x, s32 z);
    CTerrainPatch *GetSectorPointer(const PVector3 *at);
    CTerrainPatch *GetPatch(s32 x, s32 z);
    void FillColorBuffers(CTerrainPatch *patch, u32 cell, u32 vertex);
    void UpdateColorBuffers(fixed x, fixed z);
    void PutColorInConstructionColorBuffer(const PVector3 *at, u32 colour);
    bool IsInFOW(fixed x, fixed z);
    void Update(s32 ms);
    void FreeCreep();
    void FillMappingCoordinatesForSecondTexture(CTerrainPatch *patch);
    void RemoveBuildingBlueprintOnConstructionMap();
    void AllocateCreep();
    void LoadTextures();
    void InitializeTerrain(const char *height, const char *collision);
    void LoadHeightmapFromImage(const char *path);
    s32 RenderFOWRec(class CCamera *camera, GLES *gl, PAABB3 box, s32 nx, s32 nz, s32 count, s32 first);
    s32 RenderFOW(GLES *gl);
    void Cleanup();
    void RemoveSceneNode(CEntity *entity);
    s32 Render(GLES *gl);
};
struct SceneNodeRoot { virtual ~SceneNodeRoot() {} };   // ISceneNode; terrain.h has the same as PSceneNodeBase
struct World : SceneNodeRoot {          // the game's CTerrainSceneNode
    virtual ~World();
    virtual void Update(s32 ms);                                                    // vt+0x08
    virtual s32 Render(GLES *gl);
    virtual void AddChild();                                                        // vt+0x10
    virtual s32 GetID();
    virtual s32 GetParent();                                                         // vt+0x18
    virtual u8 RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    s32 tiles_x, tiles_z;               // 0x04
    s32 chunk;                          // 0x0c
    s32 width;                          // 0x10
    s32 texture;                        // 0x14
    Terrain *terrain;                   // 0x18
    PAtlasTile *atlas;                  // 0x1c
    s32 atlas_count;                    // 0x20
    s16 *map;                           // 0x24
    u8 *turns;                          // 0x28
    s32 id;                             // 0x2c

    World(s32 width, s32 chunk, Terrain *terrain, const class CLevelInfo *level);
    void Load(const class CLevelInfo *level);
    void Initialize(const class CLevelInfo *level);
};
enum CameraModeId { CAMERA_FREE = 0, CAMERA_MOVE, CAMERA_FOLLOW, CAMERA_JUMP, CAMERA_FOLLOW_KEEP, CAMERA_ZOOM };
struct Matrix4 { fixed m[16]; u32 flags; };
struct FrustumPlane { PVector3 normal; fixed distance; };
class CCamera {
public:
    CCamera(GLES *gl);
    virtual ~CCamera();
    virtual void Update(s32 ms);                                                    // vt+0x08
    virtual s32 Render(GLES *gl);
    virtual void AddChild() {}                                                      // vt+0x10
    virtual s32 GetID() { return id; }
    virtual void *GetParent() { return 0; }                                          // vt+0x18
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit) { return false; }
    virtual bool IsEntity();                                                // vt+0x20, ISceneNode's
    virtual void CheckFOW();
    virtual void CheckEmpty();
    virtual fixed GetFar() { return far; }
    virtual fixed GetFov() { return half_angle_x; }                          // vt+0x30
    bool TestAabb(PAABB3 box);
    void SetState(s32 mode);
    void DoZooming(s32 a, s32 b);
    void DoFollowEntity(s32 slot);
    void DoFollowEntity2(s32 slot);
    void DoScroll(s32 x, s32 z);
    void DoJump(s32 x, s32 z);
    void Init();
    void SetFrustum(fixed a, s32 b);
#ifdef MATCHING_CAMERA_H
    void SetFrustum(fixed far, bool square);         // the same function, as it is written
#endif
    void UpdateCameraZooming();
    void Zoom(fixed by);
    void PanAlongForward(fixed by);
    void PanAlongRight(fixed by);
    void UpdatePos(s32 ms);
    void ClampCamera();
    void AccumulateDrag(s32 dx, s32 dy, bool at_once);
    void AccumulateDrag(struct FingerPoint by, bool at_once);   // the same function, called with a point
    void SetLookAt(const PVector3 &look_at);
    u16 SaveCameraMembers(CStream *stream, u16 crc);
    void LoadCameraMembers(CStream *stream);
    void CalculateCameraProiectionOnTerrain();
    bool CameraMove();
#ifdef MATCHING_CAMERA_H
    void UpdateFollowEntity2();
    void UpdateFollowEntity();
    void GetRayIntersectWithHXOZ(PVector3 *at, PVector3 from, PVector3 direction, fixed height);
    void Yaw(fixed degrees);
    void Pitch(fixed degrees);
    void SetPitch(fixed pitch);
    void UpdateHeight();
    void FillFrustrum(FrustumPlane *planes);
    void CalculateFrustrumCornersDirections(PVector3 *corners);
#endif

    fixed zoom_height;                  // 0x04
    fixed v08;                          // the height a pinch asks for
    s32 v0c;                            // 0 near, 1, 2 far
    fixed base_pitch, min_pitch;        // 0x10, degrees
    fixed height_delta;                 // 0x18
    PVector3 eye;                       // 0x1c
    PVector3 corners[4];                // 0x28, of the view on the plane clamp_height
    PAABB3 view_box, ground_box;        // 0x58, around the corners, and the same for height 0
    PVector3 forward, up, right;        // 0x88
    bool dirty, dragged;                // 0xac
    u8 pad_ae[2];
    fixed drag_x, drag_z;               // 0xb0: how far the view still has to move
    fixed drag_divisor;                 // 0xb8
    fixed drag_speed;                   // 0xbc
    fixed target_x, target_z;           // 0xc0
    PVector3 move_direction;            // 0xc8
    s32 follow_slot;                    // 0xd4
    s32 mode;                           // 0xd8
    fixed followed_x, followed_z;       // 0xdc: where the unit in view was going
    FrustumPlane planes[6];             // 0xe4: near, far, right, left, top, bottom
    GLES *gl;                           // 0x144
    fixed near, far;                    // 0x148
    fixed half_angle_x;                 // 0x150, degrees
    fixed aspect;                       // 0x154, height by width
    fixed half_height, half_width;      // 0x158, of the near plane
    s32 id;                             // 0x160
    Matrix4 projection_inverse, view_inverse;                                       // 0x164
    Matrix4 projection, view;           // 0x1ec
    s32 view_width, view_height;        // 0x274
    fixed clamp_height;                 // 0x27c
    fixed origin_x, origin_z;           // 0x280
    fixed zoom_done, zoom_from, zoom_to;        // 0x288
    s32 move_state;                     // 0x294
    fixed follow_dx, follow_dz;         // 0x298
};
class CSceneManager {
public:
    CSceneManager();
    virtual ~CSceneManager();
    void ClearNodes();
    s32 Render(struct GLES *gl);
    static CSceneManager *GetInstance();
    void RemoveSceneNode(CEntity *node);
    void RegisterSceneNode(CEntity *node);
    void LoadLevel();
    void Load(struct GLES *gl, struct PDisplay *display);
    CList<class ISceneNode *> *nodes;   // 0x04
    class PTextureManager *textures;    // 0x08
    World *world;                       // 0x0c
    CCamera *camera;                    // 0x10
    struct GLES *gl;                    // 0x14
    class PDisplay *display;            // 0x18
};

#include "decorator.h"
#include "building.h"

#ifndef MATCHING_PLAYER_H                    // player.h has the whole class
class Player {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10();
    virtual void v14(); virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24();
    virtual void v28(); virtual void v2c(); virtual void v30(); virtual void v34(); virtual void WriteUnitAction(void *message);
    virtual void Send(void *message);   // vt+0x3c
    virtual void v40(); virtual void v44(); virtual void v48(); virtual void v4c(); virtual void v50();
    virtual void v54(); virtual void v58(); virtual void WriteRequestPathQuerry(void *message); virtual void v60();
    virtual void WriteRequestPathResponse(void *message); virtual void v68(); virtual void WriteUnitUpdate(void *message);
    virtual void v70(); virtual void WriteBuildingUpdate(void *message); virtual void v78(); virtual void v7c(); virtual void WriteTakeDamage(void *message);
    virtual void v84(); virtual void v88(); virtual void v8c(); virtual void WriteGarrisonBuildingEvacuate(void *message); virtual void v94();
    virtual void WriteGarrisonBuildingAddUnit(void *message); virtual void v9c(); virtual void WriteCancelBuild(void *message); virtual void va4();
    virtual void va8(); virtual void vac(); virtual void SendMoveStep(void *message); virtual void vb4();
    virtual void SendCapture(void *message);
};
#endif

#ifndef MATCHING_PARTICLES_H           // particles.h has the whole classes
class CParticleEngine { public: void UpdatePE(u32 ms); void AddParticleEffect(PVector3 at, s32 effect); class CParticleEffect *CreateParticleEffect(PVector3 at, s32 effect); };
#endif
extern CParticleEngine *g_ParticleEngine;
extern cCollisionManager *g_CollisionManager;
extern const PVector3 AXIS_Z;

extern fixed g_FrameDtSeconds;
extern s32 g_MultiplayerFlag, g_PlayerFaction, g_AiFaction, g_PlayerUnitCount, g_AiUnitCount;
extern u64 g_GameClock;
extern s8 g_EntitySlotInUse[];
extern CEntity *g_EntityPool[];
extern s16 g_UnitStats[];                // 45 a unit type
extern s32 g_TeamColourTable[][3][3];
extern s32 g_SmeTeamTextureTableA[][4];
struct Pickable { CEntity *entity; s32 a, b; };
struct CSelectionManager {
    u8 pad_0[8];
    s32 on_screen_count;                // 0x08
    s32 remembered_count;               // 0x0c
    s32 pickable_count;                 // 0x10
    u32 owner_flags[2];                 // 0x14
    u8 pad_1c[0x2c - 0x1c];
    bool fog;                           // 0x2c
    u8 pad_2d[0x134 - 0x2d];
    CEntity *on_screen[256];            // 0x134
    Pickable pickable[1];               // 0x534
};
extern CSelectionManager *g_SelectionManager;
extern s32 g_AiMoney, g_PlayerMoney, g_StatisticsInts[];
extern u32 g_CheatBits;

CEntity *Level_GetEntity(s32 slot);
bool CEntity_CanAttack(CEntity *attacker, CEntity *target, CEntity *from);
void Event_unit_atack(CEntity *unit, CEntity *target);
fixed CTerrainSceneNode_GetHeight(World *world, const PVector3 *position, s32 layer);
s32 GetBulletStat(s32 bullet, s32 stat);
s32 Level_GetUnitStats(s32 type, s32 stat);
s32 GetBuildingStat(s32 faction, s32 type, s32 stat);
#endif
