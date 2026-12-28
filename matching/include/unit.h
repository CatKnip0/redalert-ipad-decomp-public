// CUnit: everything that moves.
#ifndef MATCHING_UNIT_H
#define MATCHING_UNIT_H
#include "entity.h"
#include "autovec.h"
#include "priority_queue.h"

class cColPair;
// Units that stand near each other are checked in pairs, the pair due soonest first. Pairs whose circles touch or
// nearly touch also get a place in a second list.
class cCollisionManager {
public:
    cCollisionManager();
    virtual ~cCollisionManager();
    static void CreateCollisionMan();
    static void DestroyInstance();
    static s32 ComparePairs(cColPair *const *a, cColPair *const *b);
    static s32 CompareSlots(const s32 *a, const s32 *b);
    static void ClearPairWaits(cColPair *pair);
    void RemovePair(s32 index);
    s32 GetAvoidPoint(CUnit *a, CUnit *b, bool a_moves, PVector3 *result, s32 *layer, u8 check_from, fixed from_x,
                     fixed from_z, s32 from_layer);
    void ReleasePair(cColPair *pair, s32 delay, bool clear);
    void ResolvePair(cColPair *pair);
    void CreatePair(CUnit *a, CUnit *b);
    void Update();
    void Update(u32 ms);
    void RegisterEnt(CUnit *unit);
    void UnRegisterEnt(CUnit *unit);

    CAutoVec<CUnit *> units;                    // 0x04
    CAutoVec<cColPair *> all;                   // 0x18
    CAutoVec<cColPair *> near;                  // 0x2c: outer circles touch
    CAutoVec<cColPair *> contact;               // 0x40: inner circles touch
    CPriorityQueue<cColPair *> queue;           // 0x54
    CPriorityQueue<s32> free_near;              // 0x74: empty places in `near`
    CPriorityQueue<s32> free_contact;           // 0x94
};
struct CFogColours { s32 PushBackSpare(CUnit *unit); };
class CTerrainEOS { public: void Cleanup(); void RemUnit(CUnit *unit); bool IsInFOW(fixed x, fixed z); u8 pad_0[0x94]; CFogColours fog_colours; };

class Player;
#ifndef MATCHING_APP_H                      // app.h has the whole class
struct CRedAlert3 {
    Player *GetOpponent();
    void SetAppState(s32 state);
    s32 AfterTerreinRender(s32 first);
    s32 BeforeEntsRender();
    u8 pad_0[0x9c];
    s32 screen;                         // 0x9c
    u8 pad_a0[0xe8 - 0xa0];
    struct GLES *gl;                    // 0xe8
    u8 pad_ec[0x11c - 0xec];
    s32 online;                         // 0x11c
};
extern CRedAlert3 *g_RedAlert3;
#endif
extern "C" s32 time(s32 *at);
extern "C" int printf(const char *format, ...);
extern s32 g_MoveSoundWindowStart, g_MoveSoundCount;

class cColPair {                        // two units that may run into each other
public:
    cColPair() : slower(0), faster(0), contact_index(-1), near_index(-1), flags(0) {}
    virtual ~cColPair() {}
    void Retry()
    {
        cCollisionManager::ClearPairWaits(this);
        if (!(flags & 4))
            flags |= 2;
        else
            flags &= ~4;
    }
    fixed next_check;                   // 0x04
    CUnit *slower, *faster;             // 0x08
    s32 contact_index, near_index;      // 0x10
    u32 flags;                          // 0x18
};

enum UnitOrder {
    ORDER_GUARD = 1, ORDER_MOVE, ORDER_ATTACK, ORDER_ENTER_GARRISON, ORDER_DIE, ORDER_SPECIAL_ON_BUILDING,
    ORDER_SET_TARGET, ORDER_SCRIPT_PATH, ORDER_ATTACK_MOVE
};
enum UnitStatus {
    STATUS_IDLE, STATUS_MOVE, STATUS_AIM, STATUS_DYING, STATUS_CORPSE, STATUS_PATH_WAIT, STATUS_SPECIAL_ACTION,
    STATUS_FIRING, STATUS_REMOVED, STATUS_VANISH
};

void Event_play_reseted_sound(s32 sound, CEntity *entity);
void Event_play_sound(s32 sound, CEntity *entity);
void Event_play_reseted_sound(s32 a, s32 b, CEntity *entity);
void Event_play_reseted_sound(s32 a, s32 b, s32 c, CEntity *entity);
CEntity *CEntity_FindTarget(CEntity *from, s32 owner, fixed sight_sq, fixed range_sq, s32 type, s32 a);
void PlayEvaEvent(s32 event, s32 a);
void Squad_RemoveUnit(CUnit *unit);
void Level_Group_Add(CUnit *unit, s8 group);

class CUnit : public CEntity {
public:
    CUnit(s32 a, s32 b);
    virtual ~CUnit();
    virtual void Update(s32 ms);
    virtual bool Render();
    virtual void AddChild() {}
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    virtual void CheckEmpty();
    virtual void Init();
    virtual void Init2(bool with_reveal);
    virtual void Destructor();
    virtual void UpdateFOW(s32 ms);
    virtual void EnterGarrison(CEntity *container);
    virtual void ExitGarrison();
    virtual void SetState(s32 status);
    virtual void Reset();
    virtual void TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote);
    virtual void DoAction(s32 order, s32 target, s32 x, s32 y, s32 z, s32 layer, u8 silent);
    virtual void Load2(CStream *stream);
    virtual s32 GetTarget() { return target; }
    virtual void SetTarget(s32 t) { target = t; }
    virtual s32 GetBulletId() { return bullet; }
    virtual s32 GetTurretTarget() { return engaged_target; }
    virtual s32 GetAction() { return order; }
    virtual s32 GetSubType() { return type; }
    virtual s8 GetGroup() { return group; }
    virtual s8 GetArmour() { return armour; }
    virtual fixed GetMaxSpeed() { return v_max; }
    virtual bool IsSelected()
    {
        if (status == STATUS_DYING || status == STATUS_CORPSE)
            return false;
        return selected;
    }
    virtual bool IsWPReached() { return waypoint_reached; }
    virtual void SetWPReached(bool reached) { waypoint_reached = reached; }
    virtual void SetSelected(bool on)
    {
        if (flags & (FLAG_INSIDE_CONTAINER | FLAG_NOT_SELECTABLE) || status == STATUS_CORPSE || status == STATUS_DYING)
            selected = 0;
        else
            selected = on;
    }
    virtual bool IsVisible() { return drawn; }
    virtual void SetVisible(bool on) { drawn = on; }
    virtual s32 GetCommands()
    {
        switch (type) {
        case 21:
            return 0;
        case 15: case 23: case 35:
            return 3;
        case 28:
            return 25;
        default:
            return 17;
        }
    }
    virtual void FireOnMove(bool on)
    {
        if (on)
            flags |= FLAG_FIRE_ON_MOVE;
        else
            flags &= ~FLAG_FIRE_ON_MOVE;
    }
    virtual fixed GetFOWRange() { return reveal_radius; }
    virtual s32 GetColStatus() { return wait_state; }
    virtual s32 GetVeterancy() { return rank; }
    virtual fixed GetHRadius() { return inner_radius; }
    virtual fixed GetSRadius() { return outer_radius; }
    virtual s32 GetSelFrame() { return bracket_stamp; }
    virtual void SetSelFrame(s32 stamp) { bracket_stamp = stamp; }
    virtual bool GetLastWP(s32 *x, s32 *z, s32 *to_layer)
    {
        *x = path[0];
        *z = path[1];
        *to_layer = path[2];
        return true;
    }
    virtual bool GetNextWP(s32 *x, s32 *z, s32 *to_layer)
    {
        *x = waypoint->x;
        *z = waypoint->z;
        *to_layer = waypoint->layer;
        return true;
    }
    virtual s32 GetNNextWP(s32 index, s32 *x, s32 *z, s32 *to_layer)
    {
        if (index < 0)
            index = path_index;
        if (index < 3)
            return -1;
        *x = path[index - 3];
        *z = path[index - 2];
        *to_layer = path[index - 1];
        return index - 3;
    }
    virtual void SkipWP()
    {
        if (path_index > 2) {
            path_index -= 3;
            faced_index = -1;
        }
    }
    virtual bool CanAttackAir()
    {
        return type == 24 || type == 9 || type == 30 || type == 17 || type == 19 || type == 37 || type == 20 ||
            type == 26 || type == 38 || type == 28;
    }
    virtual bool CanAttackSol()
    {
        return !(type == 17 || type == 19) && type != 37;
    }
    virtual fixed GetSpeed() { return speed; }
    virtual void SetAllegiance(s32 to)
    {
        s8 old_group = GetGroup();
        Squad_RemoveUnit(this);
        owner = to;
        Level_Group_Add(this, old_group);
    }
    virtual bool SetNextWP(s32 x, s32 z, s32 to_layer)
    {
        if (path_index > 600 - 4)
            return false;
        path_index += 3;
        path[path_index] = x;
        path[path_index + 1] = z;
        path[path_index + 2] = to_layer;
        path[path_index + 3] = position.x;
        path[path_index + 4] = position.z;
        path[path_index + 5] = layer;
        faced_index = -1;
        ComputeCinematic(path_index + 3);
        return SetDestToWaypoint(path_index) != 2;
    }
    virtual bool IsMoving()
    {
        if (status == STATUS_MOVE && Abs(body_yaw_target - body_yaw) <= IntToFix(2))
            return Vec_LengthSq(&dir_to_waypoint) > FIXED(0.1);
        return false;
    }
    virtual void SetColStatus(s32 state)
    {
        if (wait_state == 1 && state == 0) {
            ComputeCinematic(path_index + 3);
            if (IsMoving())
                wait_ms = 500;
        }
        if (state == 1 && wait_state != 1) {
            wait_ms = 500;
            SetAnim(2);
        }
        wait_state = state;
    }
    virtual bool IsAirUnit();
    virtual void AddColPair(cColPair *pair);
    virtual void RemColPair(cColPair *pair);
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual void ReSolveCollision(bool clear);                                          // vt+0x158
    virtual void ResetFOW();                                                   // vt+0x15c

    void UpdateOrientation();
    void UpdateOrientationM();
    void UpdateTurretOrientation();
    void UpdateTurretOrientationM();
    void DropOnTerrain();
    bool TurnTowards3D(fixed x, fixed y, fixed z, bool slowly, u8 only_turret, u8 only_body);
    void SetLeash(fixed x, fixed z, s32 layer) __attribute__((noinline));
    void ComputeCinematic(s32 index);
    void UpdateAirPosition(PVector3 *position);
    void DoAction_Guard();
    void UpdateSelfHeal(s32 ms);
    void SetDamage(s32 damage);
    void SetFactionByType();
    void UpdateSpeedProfile(fixed dt, fixed max_speed, fixed min_speed, fixed moved);
    s32 GetColorScheme();
    s32 FindAssist();
    void DoAreaDamage();
    bool SolveOverlapping();
    void EndSideStep();
    void UpdateAirUnitTilt(PVector3 *before, PVector3 *now);
    s32 AirMove(fixed speed);
    s32 SetDestToWaypoint(s32 index);
    void ApplyPromotionStats();
    void DoDeath(s32 ms);
    void DoClearGarrison();
    void ChangeAllegiance();
    void ChangeAllegiance(s32 owner);    // the script passes the new owner
    void RequestPath(s32 x, s32 y, s32 z, s32 layer);
    void DoAction_Goto(s32 target, s32 x, s32 y, s32 z, s32 layer);
    void SpawnAircraftDeathExplosion();
    void SetAnim(s32 column);
    s32 GroundStep(fixed max_speed);
    void RefreshCrawlingAnim();
    void DoAction_Attack(s32 target, s32 x, s32 y, s32 z, s32 layer);
    void UpdateOrderScriptedPath();
    inline CEntity *Scan() __attribute__((always_inline)) { return CEntity_FindTarget(this, GetAllegiance(), sight_sq, range_sq, type, 0); }
    inline void LookForTarget();
    inline bool CanPick(u32 mask);
    bool IsDead() { return status == STATUS_DYING || status == STATUS_CORPSE; }
    void DoDeploy();
    bool ComputeBulletPosition(PVector3 *at, s32 barrel);
    void ComputeAirCinematic(fixed x0, fixed z0, fixed x1, fixed z1, fixed x2, fixed z2);
    void Unit_AI_Demolish();
    void UpdateOrderAttack();
    void UpdateOrderMove();
    void Unit_AI_Guard();
    void DoAction_Patrol(s32 id);
    void DoAction_Demolish(s32 id);
    void DoAction_Garrison(s32 id);
    void DoDemolish();
    void DoWaitForPath();
    void UpdateDying(s32 ms);
    void Explode();
    s32 MoveOnWaypoints(fixed max_speed);
    void Init2M();
    void DoStay();
    void Unit_AI_Garrisson();
    void DoLaunchBullets();
    void Fire(bool moving);
    void DoFire();
    void DoMove();
    void PlayMoveStartSound()
    {
        if (!this)
            return;
        if (!IsVisible())
            return;
        if (flags & FLAG_FOGGED)
            return;
        s32 now = time(0);
        s32 since = now - g_MoveSoundWindowStart;
        if (g_RedAlert3->screen == 3)
            return;
        if (since > 2 && g_MoveSoundWindowStart != 0) {
            g_MoveSoundWindowStart = 0;
            g_MoveSoundCount = 0;
        } else if (g_MoveSoundCount <= 3) {
            g_MoveSoundCount++;
            g_MoveSoundWindowStart = now;
            printf("Sounds Playing: %i\n", g_MoveSoundCount);
        } else {
            printf("SOUNDS ARE FULL AT: %i\n", g_MoveSoundCount);
            return;
        }
        switch (type) {
        case 16:
            Event_play_sound(51, this);
            break;
        case 22:
            Event_play_sound(66, this);
            break;
        case 36:
            Event_play_sound(139, this);
            break;
        case 1:
            Event_play_sound(61, this);
            break;
        case 13:
            Event_play_sound(52, this);
            break;
        case 33:
            Event_play_sound(134, this);
            break;
        case 3:
            Event_play_sound(60, this);
            break;
        case 11:
            Event_play_sound(54, this);
            break;
        case 34:
            Event_play_sound(135, this);
            break;
        case 17:
            Event_play_sound(67, this);
            break;
        case 19:
            Event_play_sound(49, this);
            break;
        case 37:
            Event_play_sound(142, this);
            break;
        case 15:
            Event_play_reseted_sound(69, this);
            break;
        case 23:
            Event_play_reseted_sound(58, this);
            break;
        case 35:
            Event_play_reseted_sound(137, this);
            break;
        case 38:
            Event_play_sound(144, this);
            break;
        }
    }
    void PlayFireSound(CEntity *shot)
    {
        if (!this)
            return;
        if (!IsVisible())
            return;
        if (flags & FLAG_FOGGED)
            return;
        switch (type) {
        case 0:
            Event_play_reseted_sound(89, 90, 91, this);
            break;
        case 10:
            Event_play_reseted_sound(83, 84, this);
            break;
        case 29:
            Event_play_reseted_sound(125, 126, 127, this);
            break;
        case 24:
            Event_play_reseted_sound(96, 97, this);
            break;
        case 9:
            Event_play_reseted_sound(80, 81, 82, this);
            break;
        case 30:
            Event_play_reseted_sound(128, this);
            break;
        case 2:
            Event_play_reseted_sound(100, 101, this);
            break;
        case 25:
            Event_play_reseted_sound(55, this);
            break;
        case 32:
            Event_play_reseted_sound(131, this);
            break;
        case 1:
            Event_play_reseted_sound(62, this);
            break;
        case 13:
            Event_play_reseted_sound(53, this);
            break;
        case 33:
            Event_play_reseted_sound(133, this);
            break;
        case 3:
            Event_play_reseted_sound(59, this);
            break;
        case 11:
            Event_play_reseted_sound(56, this);
            break;
        case 34:
            Event_play_reseted_sound(136, this);
            break;
        case 17:
            Event_play_reseted_sound(68, this);
            break;
        case 19:
            Event_play_reseted_sound(50, this);
            break;
        case 37:
            Event_play_reseted_sound(143, this);
            break;
        case 16: case 22:
            Event_play_reseted_sound(64, shot);
            break;
        case 36:
            Event_play_reseted_sound(140, shot);
            break;
        case 20:
            Event_play_reseted_sound(70, this);
            break;
        case 26:
            Event_play_reseted_sound(116, this);
            break;
        case 38:
            Event_play_reseted_sound(145, this);
            break;
        case 5:
            Event_play_reseted_sound(113, 114, 115, this);
            break;
        case 6:
            Event_play_reseted_sound(107, 108, 109, this);
            break;
        case 28:
            Event_play_reseted_sound(121, this);
            break;
        }
    }
    void PlayDeathSound()
    {
        if (!this)
            return;
        if (!IsVisible()) {
            if (GetAllegiance() == 0)
                PlayEvaEvent(28, 4);
            return;
        }
        if (flags & FLAG_FOGGED)
            return;
        switch (type) {
        case 0:
            Event_play_reseted_sound(92, this);
            break;
        case 29:
            Event_play_reseted_sound(123, 124, this);
            break;
        case 7:
            Event_play_reseted_sound(87, 88, this);
            break;
        case 12:
            Event_play_reseted_sound(74, 75, this);
            break;
        case 27:
            Event_play_reseted_sound(118, 119, this);
            break;
        case 6:
            Event_play_reseted_sound(104, 105, 106, this);
            break;
        case 5:
            Event_play_reseted_sound(110, 111, 112, this);
            break;
        case 28:
            Event_play_reseted_sound(120, 120, 120, this);
            break;
        case 4:
            Event_play_reseted_sound(94, 95, this);
            break;
        case 18:
            Event_play_reseted_sound(76, 77, this);
            break;
        case 31:
            Event_play_reseted_sound(130, this);
            break;
        case 24:
            Event_play_reseted_sound(98, 99, this);
            break;
        case 9:
            Event_play_reseted_sound(78, 79, this);
            break;
        case 30:
            Event_play_reseted_sound(129, this);
            break;
        case 2:
            Event_play_reseted_sound(102, 103, this);
            break;
        case 10: case 25:
            Event_play_reseted_sound(85, 86, this);
            break;
        case 32:
            Event_play_reseted_sound(132, this);
            break;
        case 1: case 3: case 11: case 13: case 33: case 34:
            Event_play_reseted_sound(71, 72, 73, this);
            break;
        case 16:
            Event_play_reseted_sound(65, this);
            break;
        case 22:
            Event_play_reseted_sound(117, this);
            break;
        case 36:
            Event_play_reseted_sound(141, this);
            break;
        }
    }
    void deploy_unit()
    {
        if (!this)
            return;
        if (!IsVisible())
            return;
        switch (type) {
        case 15: case 23:
            Event_play_reseted_sound(57, this);
            break;
        case 35:
            Event_play_reseted_sound(138, this);
            break;
        }
    }

    s8 group;                           // 0x11d
    s32 hp, max_hp;                     // 0x120
    fixed v_max, start_speed;           // 0x128
    fixed reveal_radius;                // 0x130
    fixed sight_sq, leash_sq, range_sq; // 0x134
    s32 reload_ms;                      // 0x140
    s32 damage;                         // 0x144
    s32 armour;                         // 0x148
    s32 bullet;                         // 0x14c
    s8 rank;                            // 0x150
    s8 self_heal_idle_s;                // 0x151
    s32 xp_per_rank, xp;                // 0x154
    s16 rank_damage, rank_reload;       // 0x15c, percent
    s16 self_heal_hp;                   // 0x160
    s16 self_heal_ms;                   // 0x162
    s16 self_heal_min_rank;             // 0x164
    bool is_vehicle;                    // 0x166
    u8 death_style;                     // 0x167
    u8 init_flag;                       // 0x168
    u8 has_turret;                      // 0x169
    s32 engaged_target;                 // 0x16c
    u8 turret_octant;                   // 0x170
    s32 v174, v178;
    s32 v17c, v180, v184;
    s32 v188[24];
    u8 v1e8;
    s32 target;                         // 0x1ec
    s32 path[600];                      // 0x1f0: x, z, layer; goal first
    s32 path_request;                   // 0xb50
    s32 path_index, faced_index;        // 0xb54
    s32 order;                          // 0xb5c
    bool was_attacked;                  // 0xb60
    s8 vb61, vb62;
    s16 scan_counter;                   // 0xb64
    s16 idle_ms;                        // 0xb66
    s16 scan_gate;                      // 0xb68
    u64 last_shot;                      // 0xb6c, ms
    bool shot_moving;                   // 0xb74
    s32 container;                      // 0xb78
    s32 stats22;                        // 0xb7c
    s32 alt_target;                     // 0xb80
    s32 bonus_damage;                   // 0xb84
    s16 suppressed;                     // 0xb88
    s8 no_flinch;                       // 0xb8a
    bool invulnerable;                  // 0xb8b
    u32 stats_mask;                     // 0xb8c
    s32 path_waypoint, path_wait;       // 0xb90
    s32 resume_flag, resume_order, resume_target;               // 0xb98
    PVector3 reveal;                    // 0xba4
    s32 fog_ms;                         // 0xbb0
    fixed pick_box[4];                  // 0xbb4
    fixed outer_radius, inner_radius;   // 0xbc4
    s32 saved_order, saved_target, saved_x, saved_y, saved_z, saved_layer;      // 0xbcc
    fixed bank;                         // 0xbe4
    bool move_requested;                // 0xbe8
    bool death_sound;                   // 0xbe9
    u8 selected;                        // 0xbea
    CTerrainEOS *fog_chunk;             // 0xbec
    bool waypoint_reached;              // 0xbf0
    s32 fog_chunk_index;                // 0xbf4
    fixed path_time, path_distance, speed;                      // 0xbf8
    fixed accel_distance, cruise_distance, decel_distance;      // 0xc04
    fixed accel_time, cruise_time, decel_time;                  // 0xc10
    fixed accel_rate, cruise_rate, decel_rate;                  // 0xc1c
    PVector3 climb[3];                  // 0xc28: the curve an aircraft's height follows
    s32 wait_state;                     // 0xc4c
    s32 wait_ms;                        // 0xc50
    PVector3 dir_to_waypoint;           // 0xc54
    fixed min_x, max_x, min_z, max_z;   // 0xc60
    CAutoVec<cColPair *> *pairs;        // 0xc70
    u8 attack_move;                     // 0xc74
    PVector3 entry_position;            // 0xc78
    s32 bracket_stamp;                  // 0xc84
    PVector3 rally;                     // 0xc88
    u64 last_sent;                      // 0xc94, ms
};
#endif
