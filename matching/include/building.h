// CBuilding. Part of game.h, which includes it after the classes it needs.
#ifndef MATCHING_BUILDING_H
#define MATCHING_BUILDING_H

enum BuildingStatus {
    BUILDING_CONSTRUCTING, BUILDING_ACTIVE, BUILDING_FIRING, BUILDING_DESTROYED, BUILDING_C4, BUILDING_SOLD,
    BUILDING_STATUS_6
};

struct GLES;
class CParticleEffect;

class CExpansionPoint;          // expansion.h

class CBuilding : public CEntity {
public:
    CBuilding(s32 a);
    virtual ~CBuilding();
    virtual void Update(s32 ms);
    s32 Render(GLES *gl);                // vt+0x0c, not virtual here: see CEntity
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    virtual void CheckFOW();
    virtual void Init();
    virtual void Init2(bool keep_status);
    virtual void ReAdd2Scene();
    virtual void Destructor();
    virtual void SetState(s32 status);
    virtual s32 GetBulletId();
    virtual void Reset();
    virtual void TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote);
    virtual void SetPosition(fixed x, fixed y, fixed z);
    virtual void SetPosition(const PVector3 &to);
    virtual void AddLife(s32 add);
    virtual void SetLife(s32 to);
    virtual void Load2(CStream *stream);
    virtual void SellBuilding();
    virtual void SetBuildStatus(s32 progress, s32 slot);
    virtual s32 GetTarget();
    virtual void SetTarget(s32 to);
    virtual s32 GetSubType();
    virtual bool IsSelected();
    virtual void SetSelected(bool on);
    virtual bool IsVisible();
    virtual s32 GetCommands();
    virtual fixed GetFOWRange();
    virtual void BuildComplete(bool silent);
    virtual bool CanAttackAir();
    virtual bool CanAttackSol();
    virtual s32 GetSelFrame();
    virtual void SetSelFrame(s32 stamp);
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual void SetRallyPosition(PVector3 point);                                      // vt+0x158
    virtual PVector3 *GetRallyPos();
    virtual bool IsPrimary();                                                      // vt+0x160
    virtual void v164();                // SetPrimary's slot; CUnit calls it without an argument
    void SetPrimary(bool on);
    virtual CExpansionPoint *GetExpansionPoint();                                       // vt+0x168

    void StartAttack(CEntity *entity);
    void DoDemolish();
    s32 GetColorScheme();
    void SetLastLoopHookEffects(s32 set);
    void FindExpansionPoint();
    void SetPositionAll(const PVector3 &to);
    void DeleteEffects();
    void RemoveHookEffects(s32 set);
    s32 RenderEffects(GLES *gl);
    void AddHookEffects(s32 owned, s32 burst, s32 set);
    void UpdateEffects(s32 ms);
    void SetAnim(s32 state, bool force);
    bool EvaluateFireSituation();
    void EvaluateStaySituation();
    void DoDie(bool sold);
    void DoActivate();
    void UpdateCaptureFlag();
    void TryFire();
    void DoFire();
    static s32 GetColorScheme(s32 owner, s32 faction);
    CUnit *SpawnNewUnit(u32 type);
    void ScatterUnitsFromFootprint();
    void DoStay();
    void ChangeAllegiance(s32 to);
    s32 GetLife();               // its hit points

    s32 script_id;                      // 0x120
    bool selected;                      // 0x124
    s32 last_draw_frame;                // 0x128
    s32 bracket_stamp;                  // 0x12c
    s32 anim_state;                     // 0x130
    PVector3 exit_offset;               // 0x134
    u32 producible[5];                  // 0x140
    s32 hp;                             // 0x154
    s32 hp_last_update;                 // 0x158
    s32 max_hp;                         // 0x15c
    s32 build_gain;                     // 0x160: hit points the construction has added
    u64 hit_at;                         // 0x164, ms
    u64 repaired_at;                    // 0x16c, ms
    bool damaged;                       // 0x174: burning, below half hit points
    bool armed;                         // 0x175
    bool has_turret;                    // 0x176
    bool needs_power;                   // 0x177
    fixed range_sq;                     // 0x178
    s32 reload_ms;                      // 0x17c
    s32 damage;                         // 0x180
    s32 armour;                         // 0x184
    s32 bullet;                         // 0x188
    s32 target;                         // 0x18c
    bool primary;                       // 0x190
    bool counted;                       // 0x191: complete, in the building count and the power balance
    bool crane_done[2];                 // 0x192
    bool ai_attacked;                   // 0x194
    s8 attacked_alarm;                  // 0x195
    u8 v196;
    s8 low_power_latch;                 // 0x197
    bool charging;                      // 0x198
    s32 v19c;                           // 0x19c
    u8 damage_multiplier;               // 0x1a0
    s32 last_shot;                      // 0x1a4, game clock
    s32 blink_time;                     // 0x1a8
    bool blink;                         // 0x1ac
    s32 v1b0;
    bool offline;                       // 0x1b4: shows the no-power icon
    u8 script_hold;                     // 0x1b5
    fixed reveal_radius;                // 0x1b8
    CMeshKeyFrameAnimation *crane;      // 0x1bc: the construction animation
    PVector3 crane_pos;                 // 0x1c0
    CParticleEffect *dust_fx;           // 0x1cc
    CParticleEffect *fire_fx;           // 0x1d0
    s32 damage_fx_count[2];             // 0x1d4
    CParticleEffect **damage_fx[2];     // 0x1dc
    PVector3 rally;                     // 0x1e4
    fixed pick_pad[4];                  // 0x1f0
    s32 fog_ms;                         // 0x200
    CMeshKeyFrameAnimation *flag;       // 0x204
    PVector3 flag_pos;                  // 0x208
    u64 last_sent;                      // 0x214, ms
    fixed facing_yaw;                   // 0x21c
    CExpansionPoint *expansion;              // 0x220: the expansion point it works
    bool was_complete;                  // 0x224: sold after completion, so it pays back
};
#endif
