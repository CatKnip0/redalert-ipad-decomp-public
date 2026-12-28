// The computer player.
#include "player.h"
#include "game.h"

struct ScriptRunner { u8 pad_0[4]; s16 state; u8 pad_6[0x14 - 6]; };
struct CBox { PVector3 min, max; };
class CMeshSlot {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10();
    virtual CBox *GetBounds();                                                      // vt+0x14
};
static inline u8 &WasHit(CBuilding *b) { return ((u8 *)b)[0x194]; }

extern CMeshSlot *g_UnitMeshSlots[];
extern ScriptRunner g_ScriptRunners[];
extern s32 g_AiUnitCap, g_AiBuildCount, g_AiBuildCap;
extern s32 g_SabotageFrames[3][17];
extern s32 g_Waypoints[];               // id, x, z, layer, next
extern s32 g_LevelStoreUnknown1037A4, g_LevelStoreUnknown1037A8;     // the centre GetAiGroupCentre found

s32 Level_HasPower(s32 owner);
CEntity *Level_GetEntityById(s32 kind, s32 id);
CBuilding *Level_FindSpawnBuilding(s32 type, s32 owner);
s32 UtilEntity_Get_WayPoint(s32 id);
void GetAiGroupCentre(s32 group, s32 owner);
void Script_RunScript(s32 slot);
s32 Level_Group_GetLeader(s32 choice);
s32 GetSuperWeaponStat(s32 which, s32 stat);
s16 *GetBuildingAnimEntry(s32 type, s32 state, s32 faction);
s32 CTerrainEOS_IsFreeForBuildingForAI(Terrain *terrain, s32 x0, s32 x1, s32 z0, s32 z1);
s32 CTerrainEOS_IsInTerrain(Terrain *terrain, fixed z0, fixed x0, fixed z1, fixed x1);
s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 sub);
s32 StartBuilding(s32 type, s32 x, s32 z, s32 owner, s32 faction, s32 quick, void *item);
CEntity *Level_SpawnBuilding(s32 type, s32 x, s32 z, s32 a, s32 owner, s32 faction, s32 b);
s32 ReleasePlacedBuilding(s32 job, s32 x, s32 z, s32 slot);
void Level_UnpauseBuild(s32 job);

class MasterAI : public Player {
public:
    virtual void AI_Init();
    virtual void AI_Clean();
    virtual void AI_Release();
    virtual void Update();
    virtual void Init_Seeds();
    virtual void AI_BuildStructure(s32 type, s32 x, s32 z, s32 id);
    virtual void TrainUnit(s32 type, s32 producer);
    virtual void Attack(s32 group, s32 waypoint, fixed x, fixed z, s32 layer, s32 only_order);
    virtual void UseSW(s32 which, s32 x, s32 z);
    CEntity *FindConstructionYard();
    void FeedSeeds(fixed x, fixed z, s32 slot);
    void ReallocBuildTask(s32 type, s32 x, s32 z);
    void EvaluateDanger();
    s32 EvaluateSituation();
    bool FriendlyNear(CEntity *target, s32 which);
};

CEntity *MasterAI::FindConstructionYard()
{
    for (s32 i = 128; i < 256; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *e = g_EntityPool[i];
            if (e->type == 0 && e->owner == 1)
                return e;
        }
    return 0;
}

void MasterAI::Init_Seeds()
{
    CEntity *yard = FindConstructionYard();
    if (yard)
        base_ref_top = base_ref_east = base_ref_bottom = base_ref_west = base_ref_search = yard->slot;
}

void MasterAI::AI_Clean()
{
    for (s32 i = 0; i < 128; i++) {
        groups[i].members = 0;
        groups[i].active = 0;
        groups[i].arrived = 0;
        groups[i].path_waypoint = -1;
    }
    frame_counter = 0;
    ai_script_slot = -1;
}

void MasterAI::AI_Init()
{
    superweapon_timers[0] = 0;
    superweapon_timers[1] = 0;
    superweapon_timers[2] = 0;
    superweapon_timers[3] = 0;
    AI_Clean();
}

void MasterAI::AI_Release()
{
}

void MasterAI::FeedSeeds(fixed x, fixed z, s32 slot)
{
    CEntity *e = Level_GetEntity(base_ref_top);
    if (!e || e->position.z > z)
        base_ref_top = slot;
    e = Level_GetEntity(base_ref_bottom);
    if (!e || z > e->position.z)
        base_ref_bottom = slot;
    e = Level_GetEntity(base_ref_east);
    if (!e || e->position.x < x)
        base_ref_east = slot;
    e = Level_GetEntity(base_ref_west);
    if (!e || x < e->position.x)
        base_ref_west = slot;
}

void MasterAI::ReallocBuildTask(s32 type, s32 x, s32 z)
{
    if (Level_GetEntity(base_ref_top)) {
        base_ref_search = base_ref_top;
        g_RedAlert3->GetOpponent()->AI_BuildStructure(type, x, z, 0);
    } else if (Level_GetEntity(base_ref_bottom)) {
        base_ref_search = base_ref_bottom;
        g_RedAlert3->GetOpponent()->AI_BuildStructure(type, x, z, 0);
    } else if (Level_GetEntity(base_ref_west)) {
        base_ref_search = base_ref_west;
        g_RedAlert3->GetOpponent()->AI_BuildStructure(type, x, z, 0);
    } else if (Level_GetEntity(base_ref_east)) {
        base_ref_search = base_ref_east;
        g_RedAlert3->GetOpponent()->AI_BuildStructure(type, x, z, 0);
    }
}

static inline bool SameSlot(s32 a, s32 b) { return a == b; }
void MasterAI::EvaluateDanger()
{
    CUnit *hurt = 0;
    for (s32 i = 0; i < 128; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *u = (CUnit *)g_EntityPool[i];
            if (u->GetAllegiance() == 1 && *(u8 *)&u->was_attacked == 1) {
                if (g_UnitStats[u->type * 45 + 11] >= 0)
                    hurt = u;
                u->was_attacked = 0;
            }
        }
    CBuilding *hit = 0;
    for (s32 i = 128; i < 256; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CBuilding *b = (CBuilding *)g_EntityPool[i];
            if (b->owner == 1 && WasHit(b) == 1) {
                if (GetBuildingStat(b->faction, b->type, 11) >= 0)
                    hit = b;
                WasHit(b) = 0;
            }
        }
    if (hit) {
        s32 slot = hit->slot;
        fixed x, z;
        s32 layer;
        for (s32 i = 0; i < 128; i++)
            if (g_EntitySlotInUse[i] == 1) {
                CUnit *enemy = (CUnit *)g_EntityPool[i];
                
                if (enemy->GetAllegiance() == 0 && SameSlot(enemy->target, slot)) {

                    x = enemy->position.x;
                    z = enemy->position.z;
                    layer = enemy->layer;
                    if (x && z)
                        goto gather;
                    goto building_done;
                }
            }
        goto building_done;
gather:
        for (s32 i = 0; i < 128; i++)
            if (g_EntitySlotInUse[i] == 1) {
                CUnit *u = (CUnit *)g_EntityPool[i];
                if (u->GetAllegiance() == 1 && u->order == 1 && u->target < 0 && !(u->flags & 0x4000) &&
                    u->container == -1 &&
                    Abs(u->position.x - hit->position.x) + Abs(u->position.z - hit->position.z) < 360) {
                    if (u->GetGroup() > 0 && u->GetGroup() < 128) {
                        if (groups[u->GetGroup()].members > 0)
                            groups[u->GetGroup()].members--;
                    }
                    groups[127].members++;
                    u->group = 127;
                }
            }
        Attack(127, -1, x, z, layer, 1);
    }
building_done:
    if (hurt) {
        s32 slot = hurt->slot;
        s32 id;
        fixed x, z;
        s32 layer;
        for (s32 i = 0; i < 128; i++)
            if (g_EntitySlotInUse[i] == 1) {
                CUnit *enemy = (CUnit *)g_EntityPool[i];
                
                if (enemy->GetAllegiance() == 0 && SameSlot(enemy->target, slot)) {

                    id = enemy->container;
                    if (id == -1)
                        id = enemy->slot;
                    x = enemy->position.x;
                    z = enemy->position.z;
                    layer = enemy->layer;
                    if (x && z)
                        goto help;
                    return;
                }
            }
        return;
help:
        for (s32 i = 0; i < 128; i++)
            if (g_EntitySlotInUse[i] == 1) {
                CUnit *u = (CUnit *)g_EntityPool[i];
                if (u->GetAllegiance() == 1 && u->order == 1 && u->target < 0 && u->container == -1 &&
                    Abs(u->position.x - hurt->position.x) + Abs(u->position.z - hurt->position.z) < 180) {
                    u->DoAction(3, id, x, 0, z, layer, 0);
                    return;
                }
            }
    }
}

void MasterAI::TrainUnit(s32 type, s32 producer)
{
    if (g_UnitStats[type * 45 + 10] > g_AiMoney)
        return;
    if (g_AiUnitCount >= g_AiUnitCap)
        return;
    if (!Level_HasPower(1))
        return;
    CBuilding *b;
    if (producer <= 0 || !(b = (CBuilding *)Level_GetEntityById(6, producer))) {
        b = Level_FindSpawnBuilding(type, 1);
        if (!b)
            return;
    }
    b->SpawnNewUnit(type);
}

s32 MasterAI::EvaluateSituation()
{
    for (s32 i = 0; i < 128; i++)
        if (groups[i].members > 0 && groups[i].arrived > 0)
            groups[i].arrived = 0;
    if (defence_response_on)
        EvaluateDanger();
    for (s32 i = 0; i < 128; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *u = (CUnit *)g_EntityPool[i];
            if (u->GetGroup() > 0 && u->GetGroup() < 128 && u->GetAllegiance() == 1 && groups[u->GetGroup()].members > 0 &&
                groups[u->GetGroup()].active == 1 && u->order == 1 && u->target < 0 && (u->flags & FLAG_ARRIVED)) {
                groups[u->GetGroup()].arrived++;
                if (groups[u->GetGroup()].arrived >= 0) {
                    if (groups[u->GetGroup()].path_waypoint > 0) {
                        s32 at = UtilEntity_Get_WayPoint(groups[u->GetGroup()].path_waypoint);
                        if (at != -1 && u->status != 5) {
                            s32 next = g_Waypoints[at + 4];
                            if (next > 0) {
                                s32 to = UtilEntity_Get_WayPoint(next);
                                if (to != -1)
                                    Attack(u->GetGroup(), next, g_Waypoints[to + 1], g_Waypoints[to + 2],
                                                g_Waypoints[to + 3], -1);
                            }
                        }
                    }
                } else if (groups[u->GetGroup()].arrived >= groups[u->GetGroup()].members) {
                    if (groups[u->GetGroup()].path_waypoint > 0) {
                        s32 at = UtilEntity_Get_WayPoint(groups[u->GetGroup()].path_waypoint);
                        if (at != -1) {
                            s32 next = g_Waypoints[at + 4];
                            if (next > 0) {
                                s32 to = UtilEntity_Get_WayPoint(next);
                                if (to != -1) {
                                    Attack(u->GetGroup(), next, g_Waypoints[to + 1], g_Waypoints[to + 2],
                                                g_Waypoints[to + 3], -1);
                                    continue;
                                }
                            }
                        }
                    }
                    groups[u->GetGroup()].active = 0;
                }
            }
        }
    return 0;
}

void MasterAI::Update()
{
    frame_counter++;
    for (s32 i = 0; i < 4; i++)
        if (superweapon_timers[i] > 0)
            superweapon_timers[i]--;
    if (frame_counter > 7) {
        EvaluateSituation();
        if (ai_script_slot >= 0 && ai_script_on && g_ScriptRunners[ai_script_slot].state == 4)
            Script_RunScript(ai_script_slot);
        frame_counter = 0;
    }
}

void MasterAI::AI_BuildStructure(s32 type, s32 x, s32 z, s32 id)
{
    s32 half_w, half_d;
    s32 cost = GetBuildingStat(g_AiFaction, type, 16);
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (cost > g_AiMoney)
        return;
    if (g_SabotageFrames[1][0] > 0)
        return;
    if (g_AiBuildCount >= g_AiBuildCap)
        return;
    s32 need = GetBuildingStat(g_AiFaction, type, 3);
    if (!need)
        return;
    for (s32 i = 0; need > 0; i++, need >>= 1)
        if (need & 1)
            if (!EntityCount_Get(6, i, 1, 0))
                return;

    s16 *anim;
    s32 width, depth, reach;
    fixed ref_x, ref_z, px, pz;
    s32 tries, job;
    goto where;
search: {
        CEntity *ref = Level_GetEntity(base_ref_search);
        if (!ref) {
            ReallocBuildTask(type, x, z);
            return;
        }
        s32 spacing = GetBuildingStat(g_AiFaction, ref->type, 9);
        anim = GetBuildingAnimEntry(ref->type, 0, g_AiFaction);
        if (*anim != -1) {
            CBox *box = g_UnitMeshSlots[*anim]->GetBounds();
            width = box->max.x - box->min.x;
            box = g_UnitMeshSlots[*anim]->GetBounds();
            depth = box->max.y - box->min.y;
        } else
            width = depth = 0;
        ref_x = ref->position.x;
        ref_z = ref->position.z;
        if (ref_x <= 0 || ref_z <= 0)
            return;
        reach = (s32)(spacing * 4.0f);
    }
place:
    anim = GetBuildingAnimEntry(type, 0, g_AiFaction);
    if (*anim != -1) {
        CBox *box = g_UnitMeshSlots[*anim]->GetBounds();
        width += box->max.x - box->min.x;
        box = g_UnitMeshSlots[*anim]->GetBounds();
        depth += box->max.y - box->min.y;
    }
    {
    half_w = width / 2;
    half_d = depth / 2;
    tries = 60;
again:
        PVector3 dir = ZERO;
        s32 a = Utils_Random(-64, 64);
        s32 b = Utils_Random(-64, 64);
        s32 c = Utils_Random(-64, 64);
        dir.x = IntToFix(a);
        dir.y = IntToFix(b);
        dir.z = IntToFix(c);
        dir.Normalize();
        px = dir.x * reach + ref_x;
        pz = dir.z * reach + ref_z;
        if (tries-- == 0)
            goto give_up;
        fixed x0 = px - half_w, x1 = half_w + px;
        fixed z0 = pz - half_d, z1 = half_d + pz;
        if (!CTerrainEOS_IsFreeForBuildingForAI(terrain, FixToInt(x0), FixToInt(x1), FixToInt(z0), FixToInt(z1)))
            goto again;
        if (!CTerrainEOS_IsInTerrain(terrain, z0, x0, z1, x1))
            goto again;
    }
    job = StartBuilding(type, x, z, 1, g_AiFaction, 0, 0);
    if (job >= 0)
        goto finish;
    return;
give_up:
    if (reach > 0) {
        base_ref_search = (&base_ref_top)[Utils_Random(0, 3)];
        g_RedAlert3->GetOpponent()->AI_BuildStructure(type, x, z, 0);
    }
    return;
finish: {
        s32 cx = FixToInt(px), cz = FixToInt(pz);
        CEntity *built = Level_SpawnBuilding(type, cx, cz, 0, 1, g_AiFaction, 0);
        if (ReleasePlacedBuilding(job, cx, cz, built->slot))
            Level_UnpauseBuild(job);
        built->id = id;
        FeedSeeds(px, pz, built->slot);
        g_AiMoney -= GetBuildingStat(built->faction, type, 16);
        g_StatisticsInts[1]++;
        built->SetState(0);
    }
    return;
where:
    if (x <= 0 || z <= 0)
        goto search;
    ref_x = x;
    ref_z = z;
    reach = width = depth = 0;
    goto place;
}

void MasterAI::Attack(s32 group, s32 waypoint, fixed x, fixed z, s32 layer, s32 only_order)
{
    if ((u32)group >= 128)
        return;
    if (waypoint > 0) {
        s32 at = UtilEntity_Get_WayPoint(waypoint);
        if (at != -1) {
            x = g_Waypoints[at + 1];
            z = g_Waypoints[at + 2];
            layer = g_Waypoints[at + 3];
        }
    }
    GetAiGroupCentre(group, 1);
    for (s32 i = 0; i < 128; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *u = (CUnit *)g_EntityPool[i];
            if (u->GetGroup() == group && u->GetAllegiance() == 1 && !(u->flags & FLAG_NOT_SELECTABLE) &&
                u->container == -1 && (only_order < 0 || u->order == only_order)) {
                fixed dx = u->position.x - g_LevelStoreUnknown1037A4;
                fixed dz = u->position.z - g_LevelStoreUnknown1037A8;
                while (Abs(dx) + Abs(dz) > 64) {
                    dx >>= 1;
                    dz >>= 1;
                }
                u->DoAction(2, -1, x + dx, 0, z + dz, layer, 0);
                groups[u->GetGroup()].active = 1;
                groups[u->GetGroup()].path_waypoint = waypoint;
            }
        }
}

static inline s32 Magnitude(s32 a) { return (a + (a >> 31)) ^ (a >> 31); }

inline __attribute__((always_inline)) bool MasterAI::FriendlyNear(CEntity *target, s32 which)
{
    s32 radius = GetSuperWeaponStat(which, 1);
    for (s32 i = 128; i < 256; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *e = g_EntityPool[i];
            if (e->owner == 1 && e->type != 5 &&
                Magnitude(target->position.x - e->position.x) + Magnitude(target->position.z - e->position.z) < radius)
                return true;
        }
    return false;
}

void MasterAI::UseSW(s32 which, s32 x, s32 z)
{
    if (superweapon_timers[which] > 0)
        return;
    if (!Level_HasPower(1))
        return;
    fixed yard_x, yard_z;
    s32 nearest, best;
    while (x <= 0 && z <= 0) {
        CEntity *target = Level_GetEntity(Level_Group_GetLeader(1));
        if (!target)
            goto second;
        if (FriendlyNear(target, which)) {
second:
            target = Level_GetEntity(Level_Group_GetLeader(2));
            if (!target)
                goto none;
        }
        if (FriendlyNear(target, which)) {
none:
            yard_x = 0;
            yard_z = 0;
            for (s32 i = 128; i < 256; i++)
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = g_EntityPool[i];
                    if (e->owner == 1 && e->type == 0) {
                        yard_x = e->position.x;
                        yard_z = e->position.z;
                        break;
                    }
                }
            nearest = -1;
            best = 0;
            for (s32 i = 128; i < 256; i++)
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = g_EntityPool[i];
                    if (e->owner == 0 && e->type == 2) {
                        s32 d = Abs(yard_x - e->position.x) + Abs(yard_z - e->position.z);
                        if (d < best || nearest == -1) {
                            nearest = i;
                            best = d;
                        }
                    }
                }
            if (nearest >= 0)
                break;
            for (s32 i = 128; i < 256; i++)
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = g_EntityPool[i];
                    if (e->owner == 0 && e->type == 0)
                        return;
                }
        }
        break;
    }
    // A counting loop without effect stood here. Nothing is left of it but the compiler's guess how often each part runs, and with
    // it the registers of the loop above; its length and what it was for are unknown.
    for (s32 i = 0; i < 4; i++)
        ;
}

// from the path search's file; index.tsv lists it under MasterAI
s32 g_PathRequestRing[65 * 13];
s32 Pathfinder_GetPathStatus(s32 i)
{
    return g_PathRequestRing[i];
}
