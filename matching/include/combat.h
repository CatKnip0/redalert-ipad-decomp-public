// Projectiles, targeting, beams, super weapons and areas.
#ifndef MATCHING_COMBAT_H
#define MATCHING_COMBAT_H
#include "game.h"

#include "gles.h"
#ifndef MATCHING_PARTICLES_H           // particles.h has the whole class
class CParticleEffect {
public:
    virtual ~CParticleEffect();
    s32 UpdatePEf(s32 ms);
    void SetOriginPEf(PVector3 at);
    void SetEffectLastLoop(s32 a);
    s32 RenderPEf(GLES *gl);
};
#endif

// A projectile's two timers, in CEntity's bytes at 0x114. They are not declared as members of
// CEntity: two more s32 members there change how CUnit::DoAction compiles.
struct ProjectileTimes { s32 elapsed_ms, homing_ms; };
#define TIMES(p) ((ProjectileTimes *)(p)->pad_114)

struct ProjectileRecord {               // CEntity::waypoint of a projectile
    PVector3 to;                        // 0x00
    u8 pad_c[0x20 - 0xc];
    s32 bullet;                         // 0x20
    s32 owner;                          // 0x24
    s32 damage;                         // 0x28
    s32 speed;                          // 0x2c
    s32 splash;                         // 0x30
    s32 target, first_target;           // 0x34, slots
    s32 attacker, first_attacker;       // 0x3c, slots
    u8 pad_44[0x54 - 0x44];
    s32 arrived;                        // 0x54
};

struct SelectionList {                  // CSelectionManager, the end of it
    s32 pad_0;
    s32 selected_count;                 // 0x04
    u8 pad_8[0x34 - 8];
    CEntity *selected[64];              // 0x34
    u8 pad_134[0x1a34 - 0x134];
    u32 mask;                           // 0x1a34: the context menu's bits
};

enum BulletStat {
    BULLET_DAMAGE, BULLET_WARHEAD, BULLET_SPEED, BULLET_SPLASH, BULLET_YAW_MIN, BULLET_YAW_MAX, BULLET_PITCH_MIN,
    BULLET_PITCH_MAX, BULLET_ARC, BULLET_ACCEL, BULLET_GUIDANCE
};

void PVector3_Cross(PVector3 *result, const PVector3 *a, const PVector3 *b);
void PMatrix3D_RotatePoint(PMatrix3D *matrix, PVector3 *result, const PVector3 *by);
void Utils_RotateDirection(PVector3 *direction, fixed yaw, fixed pitch);
void CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(CMeshKeyFrameAnimation *model, fixed degrees, fixed x, fixed y, fixed z);
const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model);
void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all);
void Event_building_fire(CEntity *entity);
void Event_bullet_explode(CEntity *projectile);
void Level_DeleteEntity(s32 slot);
CEntity *Level_SpawnEntity(s32 kind, bool a);
void SplashDamage(PVector3 at, s32 radius, s32 damage, s32 warhead, s32 attacker, s32 bullet);
void AttachMeshToTarget(CSelectionManager *manager, s32 target, s32 from, s32 mesh);
void cHUDData_AddTesla(CSelectionManager *manager, const PVector3 *at, s32 target, s32 kind, fixed width, bool to_muzzle,
                bool follow, s32 attacker);
PVector3 ***CMeshKeyFrame_GetHooksForFrame(CMesh *mesh, u16 frame);

bool Projectile_StepHitTest(CEntity *p, s32 speed, s32 dt_ms, bool with_height);
float Projectile_HomingWeight(CEntity *p, u32 ms);
void CEntity_Bullet_Explode(CEntity *p);
void Projectile_Launch(CEntity *p, s32 bullet, s32 faction, s32 owner, PVector3 from, fixed to_x, fixed to_y, fixed to_z,
                       s32 target, s32 damage, s32 attacker);
PVector3 *Vec3_CrossReturnOut(PVector3 *result, const PVector3 *a, const PVector3 *b);
void PAABB3_Center(const PAABB3 *box, PVector3 *centre);

struct BeamEntry {
    PVector3 from;                      // 0x00
    s32 target;                         // 0x0c: slot the beam ends on
    s32 age;                            // 0x10: ms, -1 free
    fixed width;                        // 0x14
    s32 kind;                           // 0x18
    bool to_muzzle;                     // 0x1c: ends at the target's first muzzle point
    bool follow;                        // 0x1d: the shooter moves the start every frame
    s32 attacker;                       // 0x20: slot, -1 none
};
struct BeamTable {                      // inside CSelectionManager
    u8 pad_0[0x1294];
    BeamEntry beams[48];
};
#define BEAMS(manager) (((BeamTable *)(manager))->beams)

class cHUD;
class cSprite;
extern cSprite **g_SpriteTable;
s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation);
void cHUD_LineSprite(cHUD *hud, GLES *gl, s32 a, BeamEntry *beam, PVector3 *to, fixed width, s32 age, s32 kind, s32 b);
extern "C" void *memcpy(void *to, const void *from, u32 size);

s32 UtilEntity_IsTriggerUnit(s32 area, CEntity *unit);
bool UtilEntity_IsUnitInTrigger(s32 area, CEntity *unit, fixed x, fixed y, fixed z);

s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *model, GLES *gl);
void CMeshKeyFrameAnimation_Update(CMeshKeyFrameAnimation *model, s32 ms);
s32 GetSuperWeaponStat(s32 weapon, s32 stat);
s32 Utils_Random(s32 n);
u16 Crc16_Update(const void *data, s32 size, u16 crc);

enum SuperWeaponStat { SW_RECHARGE, SW_RADIUS, SW_DAMAGE, SW_PULSE_COUNT, SW_PULSE_INTERVAL };

class CSWeapon : public CEntity {
public:
    CSWeapon(s32 a);
    virtual ~CSWeapon();
    virtual void Update(s32 ms);
    s32 Render(GLES *gl);                 // vt+0x0c, see CEntity
    virtual void Init2(bool a);
    virtual void Load2(CStream *stream);
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);

    s32 weapon;                         // 0x120: row of the super weapon table
    CParticleEffect *effect;            // 0x124
    CMeshKeyFrameAnimation *model, *second_model;       // 0x128
    s32 elapsed_ms;                     // 0x130
    s32 pulses;                         // 0x134
};

struct OwnedData { s32 v0; s32 owner; };        // CEntity::waypoint of an entity of class 13

extern s8 *g_AnimTable;      // not animation: how much each attacker (43 types) prefers each kind of target
s32 CEntity_GetTargetScore(CEntity *from, CEntity *target, fixed range_sq, s32 distance_sq, s32 a);
bool IsInfantryLikeTarget(CEntity *entity);
#endif
