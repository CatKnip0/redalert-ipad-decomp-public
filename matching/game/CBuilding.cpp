#include "game.h"
#include "zero.h"
#include "expansion.h"

struct GLES {
    void glPushMatrix();
    void glPopMatrix();
    void glTranslatex(fixed x, fixed y, fixed z);
    void glRotatex(fixed angle, fixed x, fixed y, fixed z);
    void glDepthMask(u8 on);
};
class CParticleEffect {
public:
    virtual ~CParticleEffect();
    s32 UpdatePEf(s32 ms);
    s32 RenderPEf(GLES *gl);
    void SetEffectLastLoop(s32 a);
};
struct AttachPoint {
    PVector3 *at;
    u32 flags;
};
#define Particles g_ParticleEngine

struct BuildingStats {                  // 0x94 bytes, one table a faction
    s32 exit_x, exit_z, facing;
    s32 v0c[3];
    u32 producible[2];                  // 0x18
    s32 v20[2];
    s32 hp, range, reload, damage, armour, bullet;                                  // 0x28
    s32 v40, power;                     // 0x44: positive drains, negative supplies
    s32 v48[14];
    s32 pick_pad[4];                    // 0x80, thousandths
    s32 v90;
};
extern s32 g_BuildingStatsAllied[17][37], g_BuildingStatsJapan[17][37], g_BuildingStatsSoviet[17][37];

enum BuildingStat {
    STAT_COST = 16, STAT_POWER, STAT_SINK_TIME = 21, STAT_PAY_MS, STAT_PAY, STAT_REPAIR_DELAY_MS, STAT_REPAIR_HP,
    STAT_REPAIR_MS, STAT_REPAIR_COST, STAT_REVEAL = 36
};

struct CTurner { s8 TurnTowards3D(fixed x, fixed y, fixed z, bool slowly, u8 only_turret, u8 only_body); };
struct HudMessage {
    HudMessage(s32 id, s32 a, s32 ms) : id(id), a(a), ms(ms) {}
    s32 id, a, ms;
};
struct CHudMessages;
void cFastCQueue_tHUDText_EnQ(CHudMessages *messages, const HudMessage &message);
#define Messages ((CHudMessages *)((u8 *)g_SelectionManager + 0x1a44))
void cHUDData_AddBlip(CSelectionManager *manager, const PVector3 *at, s32 kind);

extern s32 g_PlayerEconomy, g_PlayerPowerUsed, g_AiPowerOutput, g_AiPowerUsed, g_PlayerBuildCount, g_AiBuildCount;
#define g_PlayerPower g_PlayerEconomy
extern s32 g_SabotageFrames[3][17];
extern s32 g_SmeTeamTextureTableB[][4];
extern s32 g_BuildupMeshSlotTable[3][15][3];
extern s32 g_DamageTable[][4];
extern s32 g_FrameCounter_103c7c, g_LevelIndex, g_Difficulty;
extern u32 g_DownloadedMapId;
extern s32 g_BuildSlots[];
extern s32 g_BuildJobs[];                // 9 a job: the type, 6 the category
extern const PMatrix3D IDENTITY;

s32 GetBuildTime(s32 owner, s32 category, s32 type);
const void *GetBuildingAnimEntry(s32 type, s32 state, s32 faction);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *mesh, s32 texture, bool all);
void Instance_SetMesh(CMeshKeyFrameAnimation *mesh, s32 slot, s32 texture, s32 a);
PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *mesh);
s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *mesh, GLES *gl);
void CMeshKeyFrameAnimation_YDefaultRotate(CMeshKeyFrameAnimation *mesh, fixed yaw);
void CMeshKeyFrameAnimation_Update(CMeshKeyFrameAnimation *mesh, s32 ms);
bool RayAABB(const PVector3 &from, PVector3 to, const PAABB3 &box, PVector3 *at);
void *CTerrainSceneNode_GetSectorPointer(World *world, const PVector3 *position);
void CTerrainPatch_AddShadow(void *chunk, s32 texture, const PVector3 *position, const PMatrix3D &matrix);
bool CTerrainEOS_CheckWithinCollisionBoundary(Terrain *terrain, s32 x, s32 z, s32 width, s32 height);
s32 Pathfinder_HasCollision(s32 x, s32 layer, s32 z, s32 to_layer);      // compared with 1 as a number
bool CEntity_IsCollidingWithTerrain(fixed x, fixed z, s32 layer);
void CEntity_EraseCollision(CEntity *entity);
void CEntity_ApplyCollision(CEntity *entity);
void Level_DeleteEntity(s32 id);
void Level_IncEntityNo(s32 kind, s32 type, s32 owner, s32 a);
void Level_DecEntityNo(s32 kind, s32 type, s32 owner, s32 a);
CEntity *FindExpansionPointAt(fixed x, fixed z, s32 radius);
s32 Level_HasPower(s32 owner);
void CEntity_FreeRotation(CEntity *entity, fixed x, fixed y, fixed z);
CEntity *CEntity_FireBullet(CEntity *from, s32 owner, s32 bullet, s32 damage, s32 target, PVector3 at, bool use_at);
void CBuilding_UpdateLowPowerFlicker(CBuilding *building);
void Event_building_under_attack(CBuilding *building);
void CUnit_ReceiveExperience(CEntity *attacker, s32 hp, s32 damage, s32 faction, s32 kind, s32 type, s32 rank);
void *NetPacker_EncapsulatePacketTakeDamage(s32 id, s32 damage, s32 bullet, s32 attacker);
void *NetPacker_EncapsulatePacketBuildingUpdate(s32 id, s16 hp, s16 status);
void *NetPacker_EncapsulateUnitSpawn(s32 slot, s32 type, s32 x, s32 z, s32 layer, s32 owner, s32 a, s32 b);
s32 Level_GetUnusedEntityIndex(s32 kind, s32 owner);
CUnit *SpawnUnit(s32 type, s32 x, s32 z, s32 layer, s32 owner, s32 a, s8 b, bool c);
PVector3 CTerrainSceneNode_ConvertPositionBackwards(World *world, const PVector3 *position);

static inline bool IsCapturable(s32 type)
{
    return type == 8 || (u32)(type - 15) <= 1;
}

void CBuilding::Load2(CStream *stream)
{
    s8 byte = 0;
    SetSelected(false);
    stream->Read(&byte, 1);
    type = byte;
    stream->Read(&byte, 1);
    owner = byte;
    stream->Read(&byte, 1);
    faction = byte;
    stream->Read(&byte, 1);
    if (byte)
        flags |= 0x1000;
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        if (owner == 1)
            owner = 0;
        else if (owner == 0)
            owner = 1;
    }
}

s32 CBuilding_GetMinDistanceForRallyPoint(CBuilding *building)
{
    if (building->type == 3)
        return 2;
    return building->type == 4 ? 10 : 12;
}

void CBuilding::SellBuilding()
{
    SetState(BUILDING_SOLD);
}

void CBuilding::StartAttack(CEntity *entity)
{
    if (hp <= 0)
        return;
    if (needs_power) {
        if (owner == 0) {
            if (g_PlayerPowerUsed > g_PlayerPower || g_SabotageFrames[0][1] > 0)
                return;
        } else if (owner == 1) {
            if (g_AiPowerUsed > g_AiPowerOutput || g_SabotageFrames[1][1] > 0)
                return;
        }
    }
    target = entity->slot;
    SetState(BUILDING_FIRING);
}

void CBuilding::DoDemolish()
{
    if (g_GameClock - status_timer > 3000)
        SetState(BUILDING_DESTROYED);
}

s32 CBuilding::GetColorScheme()
{
    s32 colour = g_TeamColourTable[g_PlayerFaction][g_AiFaction][owner];
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        s32 side;
        if (owner == 0)
            side = 1;
        else if (owner == 1)
            side = 0;
        else
            side = 2;
        colour = g_TeamColourTable[g_AiFaction][g_PlayerFaction][side];
    }
    return g_SmeTeamTextureTableB[faction][colour];
}

void CBuilding::Reset()
{
    fog_ms = -2000;
    counted = false;
    SetSelected(false);
    last_draw_frame = 0;
    bracket_stamp = 0;
    type = -1;
    status = BUILDING_ACTIVE;
    (ConstVector &)exit_offset = ZERO_PLAIN;
    owner = 0;
    octant = 0;
    producible[3] = 0;
    producible[4] = 0;
    hp = 0;
    hp_last_update = 0;
    build_gain = 0;
    max_hp = 0;
    armed = false;
    has_turret = false;
    needs_power = false;
    range_sq = 0;
    reload_ms = 0;
    kind = CLASS_BUILDING;
    damage = 0;
    bullet = armour = 0;
    target = -1;
    ai_attacked = false;
    attacked_alarm = -1;
    low_power_latch = v196 = 0;
    charging = false;
    v19c = -1;
    last_shot = g_GameClock;
    flags = 0;
    pick_pad[0] = 0;
    pick_pad[1] = 0;
    pick_pad[2] = 0;
    pick_pad[3] = 0;
    was_complete = false;
    hit = false;
}

fixed Building_GetTypeYaw(s32 type, s32 faction)
{
    switch (faction) {
    case 0:
        switch (type) {
        case 0: case 2: case 3: case 4: case 5: case 8: case 9: case 13: case 14: case 15: case 16:
            goto plus;
        }
        break;
    case 1:
        switch (type) {
        case 0: case 3: case 7: case 9: case 10: case 13:
            goto minus;
        case 1: case 2: case 4: case 5: case 8: case 15: case 16:
            goto plus;
        }
        break;
    case 2:
        switch (type) {
        case 0: case 2: case 4: case 7: case 8: case 15: case 16:
            goto plus;
        case 3: case 5: case 9: case 10: case 14:
            goto minus;
        }
        break;
    }
    return 0;
minus:
    return -(45 << 16);
plus:
    return 45 << 16;
}

void CBuilding::SetLastLoopHookEffects(s32 set)
{
    for (s32 i = 0; i < damage_fx_count[set]; i++)
        if (damage_fx[set][i])
            damage_fx[set][i]->SetEffectLastLoop(-1);
}

void CBuilding::LoadFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size;
    CEntity::LoadFromFile(stream);
    size = 0;
    stream->Read(&size, 4);
    stream->Read(&buffer[0], size);
    u8 *p = buffer;
#define GET(field, n) PMemCopy(&field, p, n); p += n
    GET(script_id, 4);
    GET(selected, 1);
    GET(last_draw_frame, 4);
    GET(bracket_stamp, 4);
    GET(anim_state, 4);
    GET(exit_offset, 12);
    GET(producible, 12);
    GET(producible[3], 4);
    GET(producible[4], 4);
    GET(hp, 4);
    GET(hp_last_update, 4);
    GET(max_hp, 4);
    GET(build_gain, 4);
    GET(hit_at, 8);
    GET(repaired_at, 8);
    GET(damaged, 1);
    GET(armed, 1);
    GET(has_turret, 1);
    GET(needs_power, 1);
    GET(range_sq, 4);
    GET(reload_ms, 4);
    GET(damage, 4);
    GET(armour, 4);
    GET(bullet, 4);
    GET(target, 4);
    GET(primary, 1);
    GET(counted, 1);
    GET(ai_attacked, 1);
    GET(attacked_alarm, 1);
    GET(v196, 1);
    GET(low_power_latch, 1);
    GET(charging, 1);
    GET(v19c, 4);
    GET(damage_multiplier, 1);
    GET(last_shot, 4);
    GET(blink_time, 4);
    GET(blink, 1);
    GET(v1b0, 4);
    GET(offline, 1);
    GET(script_hold, 1);
    GET(reveal_radius, 4);
    GET(rally, 12);
    GET(pick_pad[0], 4);
    GET(pick_pad[1], 4);
    GET(pick_pad[2], 4);
    GET(pick_pad[3], 4);
    GET(fog_ms, 4);
    GET(facing_yaw, 4);
#undef GET
}

u16 Crc16_Update(const void *data, s32 size, u16 crc);

u16 CBuilding::SaveToFile(CStream *stream, u16 crc)
{
    crc = CEntity::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *p = buffer;
#define PUT(field, n) p = (u8 *)PMemCopy(p, &field, n)
    PUT(script_id, 4);
    PUT(selected, 1);
    PUT(last_draw_frame, 4);
    PUT(bracket_stamp, 4);
    PUT(anim_state, 4);
    PUT(exit_offset, 12);
    PUT(producible, 12);
    PUT(producible[3], 4);
    PUT(producible[4], 4);
    PUT(hp, 4);
    PUT(hp_last_update, 4);
    PUT(max_hp, 4);
    PUT(build_gain, 4);
    PUT(hit_at, 8);
    PUT(repaired_at, 8);
    PUT(damaged, 1);
    PUT(armed, 1);
    PUT(has_turret, 1);
    PUT(needs_power, 1);
    PUT(range_sq, 4);
    PUT(reload_ms, 4);
    PUT(damage, 4);
    PUT(armour, 4);
    PUT(bullet, 4);
    PUT(target, 4);
    PUT(primary, 1);
    PUT(counted, 1);
    PUT(ai_attacked, 1);
    PUT(attacked_alarm, 1);
    PUT(v196, 1);
    PUT(low_power_latch, 1);
    PUT(charging, 1);
    PUT(v19c, 4);
    PUT(damage_multiplier, 1);
    PUT(last_shot, 4);
    PUT(blink_time, 4);
    PUT(blink, 1);
    PUT(v1b0, 4);
    PUT(offline, 1);
    PUT(script_hold, 1);
    PUT(reveal_radius, 4);
    PUT(rally, 12);
    PUT(pick_pad[0], 4);
    PUT(pick_pad[1], 4);
    PUT(pick_pad[2], 4);
    PUT(pick_pad[3], 4);
    PUT(fog_ms, 4);
    PUT(facing_yaw, 4);
#undef PUT
    s32 used = p - buffer;
    s32 size = used;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, used);
    return Crc16_Update(buffer, used, crc);
}

void CBuilding::FindExpansionPoint()
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 width = *(u16 *)((u8 *)terrain + 0x4e) >> 2;
    CExpansionPoint *best = 0;
    s32 best_distance = IntToFix(width * width + (*(u16 *)((u8 *)terrain + 0x50) >> 2) * (*(u16 *)((u8 *)terrain + 0x50) >> 2) + 1);
    for (s32 i = 1570; i != 1580; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CExpansionPoint *point = (CExpansionPoint *)Level_GetEntity(i);
            if (!point->IsTaken()) {
                PVector3 at = point->position;
                fixed distance = FixMul((at.x - position.x) >> 2, (at.x - position.x) >> 2) +
                                 FixMul((at.z - position.z) >> 2, (at.z - position.z) >> 2);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = point;
                }
            }
        }
    }
    expansion = best;
    if (best)
        best->SetTaken(true);
}

void CBuilding::SetPositionAll(const PVector3 &to)
{
    CEntity_EraseCollision(this);
    position = to;
    PVector3 point = position + exit_offset;
    SetRallyPosition(point);
    CEntity_ApplyCollision(this);
}

void CBuilding::DeleteEffects()
{
    if (dust_fx) {
        delete dust_fx;
        dust_fx = 0;
    }
    if (fire_fx) {
        delete fire_fx;
        fire_fx = 0;
    }
    for (s32 set = 0; set < 2; set++) {
        for (s32 i = 0; i < damage_fx_count[set]; i++) {
            if (damage_fx[set][i]) {
                delete damage_fx[set][i];
                damage_fx[set][i] = 0;
            }
        }
        if (damage_fx[set])
            delete[] damage_fx[set];
        damage_fx[set] = 0;
        damage_fx_count[set] = 0;
    }
}

void CBuilding::RemoveHookEffects(s32 set)
{
    for (s32 i = 0; i < damage_fx_count[set]; i++) {
        if (damage_fx[set][i]) {
            delete damage_fx[set][i];
            damage_fx[set][i] = 0;
        }
    }
    if (damage_fx[set])
        delete[] damage_fx[set];
    damage_fx[set] = 0;
    damage_fx_count[set] = 0;
}

s32 CBuilding::RenderEffects(GLES *gl)
{
    s32 drawn_count = 0;
    if (dust_fx)
        drawn_count = dust_fx->RenderPEf(gl);
    if (fire_fx)
        drawn_count += fire_fx->RenderPEf(gl);
    for (s32 set = 0; set < 2; set++)
        for (s32 i = 0; i < damage_fx_count[set]; i++)
            if (damage_fx[set][i])
                drawn_count += damage_fx[set][i]->RenderPEf(gl);
    return drawn_count;
}

void CBuilding::AddHookEffects(s32 owned, s32 burst, s32 set)
{
    RemoveHookEffects(set);
    if (!body)
        return;
    damage_fx_count[set] = body->mesh->muzzles;
    AttachPoint **points = body->GetInstantHooksForCurrentFrame(this);
    if (damage_fx_count[set] > 0 && points) {
        damage_fx[set] = new CParticleEffect *[damage_fx_count[set]];
        for (s32 i = 0; i < damage_fx_count[set]; i++) {
            damage_fx[set][i] = 0;
            if (points[i]->flags & 0x40) {
                if (!(flags & FLAG_FOGGED) || !g_SelectionManager->fog)
                    Particles->AddParticleEffect(*points[i]->at, burst);
            }
            if (points[i]->flags & 2)
                damage_fx[set][i] = Particles->CreateParticleEffect(*points[i]->at, owned);
        }
    }
}

void CBuilding::UpdateEffects(s32 ms)
{
    if (dust_fx && dust_fx->UpdatePEf(ms) == 1) {
        if (dust_fx) {
            delete dust_fx;
            dust_fx = 0;
        }
    }
    if (status == BUILDING_CONSTRUCTING)
        return;
    if (damaged) {
        if (!fire_fx)
            fire_fx = Particles->CreateParticleEffect(position, 1);
    } else if (fire_fx) {
        fire_fx->SetEffectLastLoop(-1);
    }
    if (fire_fx && fire_fx->UpdatePEf(ms) == 1) {
        if (fire_fx) {
            delete fire_fx;
            fire_fx = 0;
        }
    }
    if (status != BUILDING_CONSTRUCTING && status != BUILDING_DESTROYED && status != BUILDING_C4 &&
        status != BUILDING_SOLD) {
        s32 third = max_hp / 3;
        s32 two_thirds = max_hp * 2 / 3;
        if (hp_last_update < two_thirds && hp >= two_thirds) {
            SetLastLoopHookEffects(0);
            SetLastLoopHookEffects(1);
        } else if (hp_last_update < third && hp >= third) {
            SetLastLoopHookEffects(0);
            AddHookEffects(2, 6, 1);
        }
        if (hp_last_update >= third && hp < third) {
            SetLastLoopHookEffects(1);
            AddHookEffects(1, 6, 0);
            if (!(flags & FLAG_FOGGED) || !g_SelectionManager->fog)
                Particles->AddParticleEffect(position, 8);
        } else if (hp_last_update >= two_thirds && hp < two_thirds) {
            SetLastLoopHookEffects(0);
            AddHookEffects(2, 6, 1);
            if (!(flags & FLAG_FOGGED) || !g_SelectionManager->fog)
                Particles->AddParticleEffect(position, 8);
        }
    }
    for (s32 set = 0; set < 2; set++) {
        for (s32 i = 0; i < damage_fx_count[set]; i++) {
            if (damage_fx[set][i] && damage_fx[set][i]->UpdatePEf(ms) == 1) {
                if (damage_fx[set][i]) {
                    delete damage_fx[set][i];
                    damage_fx[set][i] = 0;
                }
            }
        }
    }
}

void CBuilding::SetAnim(s32 state, bool force)
{
    if (state != 2) {
        s32 now = GetLife();
        s32 full = GetInitialLife();
        if (now < full * 2 / 3) {
            if (now < full / 3)
                state = 5;
            else
                state = 6;
        }
    }
    s32 again = force;
    if ((anim_state == state) & (again == 0))
        return;
    anim_state = state;
    {
        const void *meshes = GetBuildingAnimEntry(type, state, faction);
        s32 texture = GetColorScheme();
        body->SetBuildingAnimation(meshes, texture, -1);
    }
    if (has_turret) {
        switch (type) {
        case 10: {
            {
                const void *meshes = GetBuildingAnimEntry(11, state, faction);
                s32 texture = GetColorScheme();
                turret->SetBuildingAnimation(meshes, texture, -1);
            }
            if (extra)
                {
                const void *meshes = GetBuildingAnimEntry(12, state, faction);
                s32 texture = GetColorScheme();
                extra->SetBuildingAnimation(meshes, texture, -1);
            }
            break;
        }
        case 5: {
            {
                const void *meshes = GetBuildingAnimEntry(6, state, faction);
                s32 texture = GetColorScheme();
                turret->SetBuildingAnimation(meshes, texture, -1);
            }
            break;
        }
        }
    }
    if (state == 8 || state == 3 || state == 7 || state == 2 || state == 1) {
        if (has_turret)
            turret->layer_flags[0] &= ~0x100;
        body->layer_flags[0] &= ~0x100;
    } else {
        if (has_turret)
            turret->layer_flags[0] |= 0x100;
        body->layer_flags[0] |= 0x100;
    }
    facing_yaw = Building_GetTypeYaw(type, faction);
    CMeshKeyFrameAnimation_YDefaultRotate(body, facing_yaw);
    CMeshKeyFrameAnimation *instance = body;
    instance->matrix = instance->base_matrix;
    instance->world_matrix = IDENTITY;
}

static inline bool LacksPower(CBuilding *building)
{
    if (!building->needs_power)
        return false;
    return !Level_HasPower(building->owner);
}

bool CBuilding::EvaluateFireSituation()
{
    CEntity *entity = Level_GetEntity(target);
    if (LacksPower(this)) {
        status_timer = g_GameClock;
        last_shot = g_GameClock;
    } else if (!entity || entity->GetLife() <= 0) {
        if (type == 5 && faction == 1 && v19c != -1)
            return false;
        status_timer = g_GameClock;
    } else if (DistanceSq(entity->position, position) > range_sq) {
        status_timer = g_GameClock;
    } else if (entity->GetAllegiance() == owner) {
        status_timer = g_GameClock;
    } else {
        return false;
    }
    target = -1;
    SetState(BUILDING_ACTIVE);
    return true;
}

void CBuilding::EvaluateStaySituation()
{
    if (!armed)
        return;
    if (g_GameClock - status_timer >= 1000) {
        status_timer = g_GameClock;
        if (!(flags & FLAG_NO_AUTO_TARGET)) {
            CEntity *found = ::CEntity_FindTarget(this, owner, range_sq, range_sq, -1, 100);
            if (found)
                StartAttack(found);
        }
    }
}

void CBuilding::DoDie(bool sold)
{
    if (sold) {
        s32 ms = GetBuildingStat(GetFaction(), type, STAT_SINK_TIME) * 125;
        if (g_GameClock - status_timer < ms) {
            position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0) + FIXED(0.05);
            s64 progress = FixDiv((s32)IntToFix(g_GameClock - status_timer), IntToFix(ms));
            PAABB3 *bounds = CMeshKeyFrameAnimation_GetCollisionBox(body);
            position.y -= FixMul(progress, bounds->max.y - bounds->min.y) * 2;
            return;
        }
    }
    if ((flags & (FLAG_FOGGED | 0x1000)) == (FLAG_FOGGED | 0x1000)) {
        void *chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        if (chunk && body) {
            PMatrix3D matrix = body->matrix;
            CTerrainPatch_AddShadow(chunk, body->footprint_texture, &position, matrix);
        }
    }
    if (counted) {
        s32 power = GetBuildingStat(faction, type, STAT_POWER);
        if (type == 1) {
            if (owner == 0)
                g_PlayerPower += power;
            else if (owner == 1)
                g_AiPowerOutput += power;
        }
        if (owner == 0) {
            if (power > 0)
                g_PlayerPowerUsed -= power;
            if (!sold)
                g_StatisticsInts[5]++;
        } else if (owner == 1) {
            if (power > 0)
                g_AiPowerUsed -= power;
            if (!sold)
                g_StatisticsInts[4]++;
        }
    }
    if (sold && was_complete) {
        s32 refund = GetBuildingStat(faction, type, STAT_COST) * 65 / 100;
        if (owner == 0)
            g_PlayerMoney += refund;
        else if (owner == 1)
            g_AiMoney += refund;
    }
    Level_DeleteEntity(slot);
}

void CBuilding::DoActivate()
{
    if (body->EndedAnimation())
        SetState(BUILDING_ACTIVE);
}

void CBuilding::UpdateCaptureFlag()
{
    if (!IsCapturable(type))
        return;
    if (owner == 2)
        return;
    s32 colour = g_TeamColourTable[g_PlayerFaction][g_AiFaction][owner];
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        s32 side;
        if (GetAllegiance() == 0)
            side = 1;
        else if (GetAllegiance() == 1)
            side = 0;
        else
            side = 2;
        colour = g_TeamColourTable[g_AiFaction][g_PlayerFaction][side];
    }
    s32 side_faction = owner == 0 ? g_PlayerFaction : g_AiFaction;
    flag->ClearLayers();
    Instance_SetMesh(flag, side_faction * 14 + 133, g_SmeTeamTextureTableB[side_faction][colour], 0);
    flag->Loop();
    u32 count = body->mesh->muzzles;
    AttachPoint **points = body->GetInstantHooksForCurrentFrame(this);
    for (u32 i = 0; i != count; i++) {
        if (points[i]->flags & 0x20) {
            flag_pos = *points[i]->at;
            break;
        }
    }
}

static inline s32 *StatsOf(s32 faction)
{
    switch (faction) {
    case 0:
        return &g_BuildingStatsSoviet[0][0];
    case 1:
        return &g_BuildingStatsAllied[0][0];
    case 2:
        return &g_BuildingStatsJapan[0][0];
    default:
        return 0;
    }
}

void CBuilding::Init()
{
    damaged = false;
    fog_ms = -2000;
    last_sent = 0;
    s32 *table = StatsOf(faction);
    s32 row = type * 37;
    SetSelected(false);
    last_draw_frame = 0;
    build_gain = 0;
    exit_offset.x = IntToFix(table[row]);
    exit_offset.y = 0;
    exit_offset.z = IntToFix(table[row + 1]);
    PVector3 exit = position + exit_offset;
    SetRallyPosition(exit);
    octant = table[row + 2];
    producible[3] = table[row + 6];
    producible[4] = table[row + 7];
    hp = max_hp = table[row + 10];
    range_sq = FixMul(IntToFix(table[row + 11]), IntToFix(table[row + 11]));
    reload_ms = table[row + 12];
    armour = table[row + 14];
    bullet = table[row + 15];
    damage = table[row + 13];
    if (damage == -1)
        damage = GetBulletStat(bullet, 0);
    armed = false;
    has_turret = false;
    needs_power = false;
    pick_pad[0] = (fixed)(table[row + 32] * 0.001f * 65536.0f);
    pick_pad[1] = (fixed)(table[row + 33] * 0.001f * 65536.0f);
    pick_pad[2] = (fixed)(table[row + 34] * 0.001f * 65536.0f);
    pick_pad[3] = (fixed)(table[row + 35] * 0.001f * 65536.0f);
    status_timer = g_GameClock;
    target = -1;
    switch (type) {
    case 5:
        low_power_latch = 0;
        charging = false;
        armed = true;
        needs_power = true;
        if (faction == 2) {
            turret_turn_updates = 10;
            has_turret = true;
        }
        break;
    case 10:
        turret_turn_updates = 10;
        has_turret = true;
        armed = true;
        needs_power = true;
        break;
    }
    ai_attacked = false;
    attacked_alarm = -1;
    build_gain = 0;
    script_id = -1;
    reveal_radius = IntToFix(GetBuildingStat(GetFaction(), GetSubType(), STAT_REVEAL));
}

void CBuilding::TryFire()
{
    if (type == 5 && faction == 1) {
        if (g_GameClock - last_shot > reload_ms - 999 && target != -1 && !charging) {
            if (low_power_latch)
                return;
            damage_multiplier = 1;
            GetBulletStat(bullet, 3);
            last_shot = g_GameClock;
            charging = true;
            return;
        }
        if (g_GameClock - last_shot > reload_ms) {
            if (flags & FLAG_NO_AUTO_TARGET)
                return;
            last_shot = g_GameClock;
            charging = false;
            SetAnim(2, false);
            if (target != -1)
                CEntity_FireBullet(this, owner, bullet, damage * damage_multiplier, target, position, 0);
            damage_multiplier = 1;
            return;
        }
    } else {
        if (g_GameClock - last_shot > reload_ms) {
            if (flags & FLAG_NO_AUTO_TARGET)
                return;
            last_shot = g_GameClock;
            SetAnim(2, false);
            CEntity_FireBullet(this, owner, bullet, damage, target, position, 0);
            return;
        }
    }
    if (body->EndedAnimation())
        SetAnim(0, false);
}

void CBuilding::DoFire()
{
    if (has_turret) {
        if (Abs(turret_yaw - turret_yaw_target) >= IntToFix(2))
            return;
        if (extra && Abs(barrel_yaw - barrel_yaw_target) >= IntToFix(2))
            return;
    }
    if (EvaluateFireSituation())
        return;
    CEntity *entity = Level_GetEntity(target);
    if (!entity) {
        v19c = -1;
        return;
    }
    fixed tx = entity->position.x, px = position.x, ty = entity->position.y, py = position.y, tz = entity->position.z, pz = position.z;
    if (has_turret && g_GameClock - status_timer > 2000) {
        fixed x = tx - px, z = tz - pz, y = ty - py;
        s32 angle = body_angle;
        if (((CTurner *)this)->TurnTowards3D(x, 0, z, true, 0, 0)) {
            body_yaw_start = body_yaw = body_yaw_target = IntToFix(angle);
            CEntity_FreeRotation(this, x, y, z);
            status_timer = g_GameClock;
        }
    }
    TryFire();
}

static bool CBuilding_IsPositionValid(CBuilding *factory, PVector3 at, s32 radius, CUnit *unit)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 cell_x = FixToInt(FixDiv(at.x, terrain->cell_size));
    s32 cell_z = FixToInt(FixDiv(at.z, terrain->cell_size));
    if (!CTerrainEOS_CheckWithinCollisionBoundary(terrain, cell_x, cell_z, 20, 20))
        return false;
    if (!unit->IsAirUnit()) {
        if (Pathfinder_HasCollision(cell_x, factory->layer, cell_z, factory->layer) == 1)
            return false;
    }
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CUnit *other = (CUnit *)Level_GetEntity(i);
        if (other->IsAirUnit() != unit->IsAirUnit())
            continue;
        s32 dx = FixToInt(other->position.x) - FixToInt(at.x), dz = FixToInt(other->position.z) - FixToInt(at.z);
        if (dx * dx + dz * dz < radius * radius)
            return false;
        PVector3 rally = other->rally;
        dx = FixToInt(rally.x) - FixToInt(at.x);
        dz = FixToInt(rally.z) - FixToInt(at.z);
        if (radius * radius > dx * dx + dz * dz)
            return false;
    }
    return true;
}

PVector3 CBuilding_GetPositionNearRallyPoint(CBuilding *factory, CUnit *unit)
{
    PVector3 at = *factory->GetRallyPos();
    s32 radius = CBuilding_GetMinDistanceForRallyPoint(factory);
    if (CBuilding_IsPositionValid(factory, at, radius, unit))
        return at;
    for (s32 ring = 1; ring < 10; ring++) {
        at = *factory->GetRallyPos();
        at.x -= IntToFix(radius * ring);
        at.z -= IntToFix(radius * ring);
        for (s32 i = 0; i < ring * 2; i++) {
            if (CBuilding_IsPositionValid(factory, at, radius, unit))
                return at;
            at.x += IntToFix(radius);
        }
        for (s32 i = 0; i < ring * 2; i++) {
            if (CBuilding_IsPositionValid(factory, at, radius, unit))
                return at;
            at.z += IntToFix(radius);
        }
        for (s32 i = 0; i < ring * 2; i++) {
            if (CBuilding_IsPositionValid(factory, at, radius, unit))
                return at;
            at.x -= IntToFix(radius);
        }
        for (s32 i = 0; i < ring * 2; i++) {
            if (CBuilding_IsPositionValid(factory, at, radius, unit))
                return at;
            at.z -= IntToFix(radius);
        }
    }
    // any spot on the map near the rally point, free or not; the offsets are a few 65536ths
    for (s32 i = 0; i < 5; i++) {
        PVector3 spot = *factory->GetRallyPos();
        spot.x += radius * Utils_Random(-10, 10);
        spot.z += radius * Utils_Random(-10, 10);
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        u16 w = *(u16 *)((u8 *)terrain + 0x4e), h = *(u16 *)((u8 *)terrain + 0x50);
        s32 width = w, height = h;
        s32 cell_x = FixToInt(FixDiv(spot.x, terrain->cell_size));
        if (cell_x < 0)
            continue;
        if (width <= cell_x)
            continue;
        s32 cell_z = FixToInt(FixDiv(spot.z, terrain->cell_size));
        if (cell_z < 0)
            continue;
        if (height <= cell_z)
            continue;
        return spot;
    }
    return *factory->GetRallyPos();
}

void CBuilding::Destructor()
{
    if (expansion)
        expansion->SetTaken(false);
    damaged = false;
    offline = false;
    blink = false;
    DeleteEffects();
    CEntity_EraseCollision(this);
    if (GetAllegiance() == 0)
        ClearFOW(position.x, position.z);
    if (turret) {
        delete turret;
        turret = 0;
    }
    if (extra) {
        delete extra;
        extra = 0;
    }
    CSceneManager::GetInstance()->RemoveSceneNode(this);
}

CBuilding::~CBuilding()
{
    if (crane) {
        delete crane;
        crane = 0;
    }
    if (flag) {
        delete flag;
        flag = 0;
    }
    DeleteEffects();
}

CBuilding::CBuilding(s32 a) : CEntity(0, a)
{
    selected = false;
    last_draw_frame = 0;
    hp = 0;
    hp_last_update = 0;
    damaged = false;
    primary = false;
    counted = false;
    crane_done[0] = false;
    crane_done[1] = false;
    crane = 0;
    anim_state = -1;
    crane_pos = ZERO;
    dust_fx = 0;
    fire_fx = 0;
    rally = ZERO;
    flag = 0;
    flag_pos = ZERO;
    expansion = 0;
    crane = new CMeshKeyFrameAnimation;
    flag = new CMeshKeyFrameAnimation;
    crane->mesh_count = 0;
    type = -1;
    kind = CLASS_BUILDING;
    owner = 0;
    faction = 0;
    exit_offset = ZERO;
    *(PVector3 *)producible = ZERO;
    producible[3] = 0;
    producible[4] = 0;
    max_hp = 0;
    repaired_at = 0;
    armed = false;
    has_turret = false;
    needs_power = false;
    range_sq = 0;
    reload_ms = 0;
    damage = 0;
    armour = 0;
    bullet = 0;
    ai_attacked = false;
    attacked_alarm = 0;
    v196 = 0;
    low_power_latch = 0;
    charging = false;
    target = -1;
    v19c = -1;
    damage_multiplier = 0;
    last_shot = g_GameClock;
    blink_time = g_GameClock;
    v1b0 = 0;
    blink = false;
    offline = false;
    script_hold = false;
    pick_pad[0] = 0;
    pick_pad[1] = 0;
    pick_pad[2] = 0;
    pick_pad[3] = 0;
    PMemSet(damage_fx_count, 0, sizeof damage_fx_count);
    PMemSet(damage_fx, 0, sizeof damage_fx);
    Reset();
    last_sent = 0;
}

void CBuilding::ReAdd2Scene()
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0) + FIXED(0.05);
    SetPosition(position);
    terrain_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
    CSceneManager::GetInstance()->RegisterSceneNode(this);
}

s32 CBuilding::GetColorScheme(s32 owner, s32 faction)
{
    s32 colour = g_TeamColourTable[g_PlayerFaction][g_AiFaction][owner];
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        s32 side;
        if (owner == 0)
            side = 1;
        else if (owner == 1)
            side = 0;
        else
            side = 2;
        colour = g_TeamColourTable[g_AiFaction][g_PlayerFaction][side];
    }
    return g_SmeTeamTextureTableB[faction][colour];
}

s32 CBuilding::Render(GLES *gl)
{
    if (!drawn)
        return 0;
    s32 count = CEntity::Render(gl);
    if (IsCapturable(type)) {
        gl->glPushMatrix();
        gl->glTranslatex(flag_pos.x, flag_pos.y, flag_pos.z);
        s32 first = CMeshKeyFrameAnimation_Render(flag, gl);
        gl->glPopMatrix();
        count += first + CMeshKeyFrameAnimation_Render(flag, gl);
    }
    last_draw_frame = g_FrameCounter_103c7c;
    if (status == BUILDING_CONSTRUCTING) {
        gl->glDepthMask(1);
        gl->glPushMatrix();
        gl->glTranslatex(crane_pos.x, crane_pos.y, crane_pos.z);
        gl->glRotatex(facing_yaw, 0, IntToFix(1), 0);
        count += CMeshKeyFrameAnimation_Render(crane, gl);
        gl->glPopMatrix();
    }
    return RenderEffects(gl) + count;
}

CUnit *CBuilding::SpawnNewUnit(u32 type)
{
    if (type >= 64)
        return 0;
    if ((s32)type < 32) {
        if (!(producible[3] & 1 << type))
            return 0;
    } else {
        if (!(producible[4] & 1 << (type - 32)))
            return 0;
    }
    PVector3 at(position.x + exit_offset.x, 0, position.z + exit_offset.z);
    at = CTerrainSceneNode_ConvertPositionBackwards(CSceneManager::GetInstance()->world, &at);
    // the same call in both arms: the compiler joined them, but each arm kept its registers
    CUnit *unit;
    if (owner == 0) {
        if (g_RedAlert3->online == 1)
            g_RedAlert3->GetOpponent()->Send(NetPacker_EncapsulateUnitSpawn(Level_GetUnusedEntityIndex(5, 1), type, FixToInt(at.x), FixToInt(at.z), layer, owner, 0, 0));
        unit = ::SpawnUnit(type, FixToInt(at.x), FixToInt(at.z), layer, owner, 0, 0, 0);
    } else {
        unit = ::SpawnUnit(type, FixToInt(at.x), FixToInt(at.z), layer, owner, 0, 0, 0);
    }
    if (unit) {
        at = CBuilding_GetPositionNearRallyPoint(this, unit);
        unit->DoAction(2, -1, at.x, at.y, at.z, layer, 0);
        PMemCopy(&unit->rally, &at, sizeof at);
        if (owner == 1) {
            g_AiMoney -= Level_GetUnitStats(type, 10);
            g_StatisticsInts[3]++;
        }
    }
    return unit;
}

void CBuilding::SetState(s32 to)
{
    s32 from = status;
    if (from == to)
        return;
    if (from == BUILDING_DESTROYED)
        return;
    if (from == BUILDING_C4 && to != BUILDING_DESTROYED)
        return;
    if (from == BUILDING_FIRING)
        charging = false;
    switch (to) {
    case BUILDING_CONSTRUCTING:
        status_timer = 0;
        crane_done[0] = false;
        crane_done[1] = false;
        crane_pos = position;
        SetAnim(8, false);
        crane->mesh_count = 0;
        {
            crane->AddSubMesh(((const s32 *)g_BuildupMeshSlotTable)[type * 3 + faction * 45]);
        }
        if (faction != 2) {
            crane->AddSubMesh(g_BuildupMeshSlotTable[faction][type][2]);
        }
        {
            s32 texture = GetColorScheme();
            CMeshKeyFrameAnimation_UpdateAnimTexData(crane, texture, 0);
        }
        if (faction != 2 && !dust_fx && type != 14)
            dust_fx = Particles->CreateParticleEffect(position, 3);
        break;
    case BUILDING_ACTIVE:
        status_timer = g_GameClock;
        SetAnim(0, false);
        break;
    case BUILDING_FIRING:
        status_timer = 0;
        SetAnim(2, false);
        break;
    case BUILDING_SOLD:
        offline = false;
        blink = false;
        if (from != BUILDING_CONSTRUCTING)
            was_complete = true;
        else
            was_complete = false;
        if (g_RedAlert3->online != 1) {
            SetFOW(position.x, position.z);
            CheckFOW();
        }
        if (dust_fx)
            dust_fx->SetEffectLastLoop(-1);
        crane_pos = position;
        status_timer = g_GameClock;
        SetAnim(1, false);
        if (counted) {
            Level_DecEntityNo(CLASS_BUILDING, type, owner, 0);
            if (owner == 0)
                g_PlayerBuildCount--;
            if (owner == 1)
                g_AiBuildCount--;
        }
        break;
    case BUILDING_STATUS_6:
        SetAnim(7, false);
        break;
    case BUILDING_DESTROYED:
        status_timer = g_GameClock;
        if (dust_fx)
            dust_fx->SetEffectLastLoop(-1);
        SetAnim(3, false);
        if (hp > 0)
            hp = 0;
        if (counted) {
            Level_DecEntityNo(CLASS_BUILDING, type, owner, 0);
            if (owner == 0)
                g_PlayerBuildCount--;
            if (owner == 1)
                g_AiBuildCount--;
        }
        if (!(flags & FLAG_FOGGED) || !g_SelectionManager->fog)
            Particles->AddParticleEffect(position, 0);
        break;
    case BUILDING_C4:
        status_timer = g_GameClock;
        SetAnim(0, false);
        break;
    }
    status = to;
}

void CBuilding::Init2(bool keep_status)
{
    switch (type) {
    case 2:
        FindExpansionPoint();
        break;
    case 5:
        turret = new CMeshKeyFrameAnimation;
        break;
    case 10:
        turret = new CMeshKeyFrameAnimation;
        extra = new CMeshKeyFrameAnimation;
        break;
    }
    anim_state = -1;
    SetAnim(0, false);
    blink_time = g_GameClock;
    blink = false;
    if (keep_status)
        SetState(status);
    else
        SetState(BUILDING_ACTIVE);
    ReAdd2Scene();
    CEntity_ApplyCollision(this);
    if (type == 2) {
        target = -1;
        CEntity *point = FindExpansionPointAt(position.x, position.z, 64);
        if (point)
            target = point->slot;
    }
    if (owner == 0)
        SetFOW(position.x, position.z);
    else {
        flags |= FLAG_FOGGED;
        CheckFOW();
    }
}

bool CBuilding::RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit_out)
{
    if (!(mask & 2))
        return false;
    if ((mask & 1) && (flags & FLAG_HIDDEN))
        return false;
    PVector3 at;
    PVector3 start;
    PAABB3 box;
    Vec16_16_Sub(&start, &from, &position);
    if (mask & 0x10) {
        box = *(body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : (PAABB3 *)0);
        box.min.x -= pick_pad[1];
        box.min.y -= pick_pad[3];
        box.min.z -= pick_pad[1];
        box.max.x += pick_pad[0];
        box.max.y += pick_pad[2];
        box.max.z += pick_pad[0];
        if (!RayAABB(start, direction + start, box, &at))
            return false;
    } else {
        box = *(body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : (PAABB3 *)0);
        if (!RayAABB(start, direction + start, box, &at))
            return false;
    }
    hit_out->at = at + position;
    hit_out->layer = layer;
    hit_out->distance = (at - start).LengthSafe();
    hit_out->entity = this;
    hit_out->hit = 1;
    return true;
}

void CBuilding::CheckFOW()
{
    if (!GetAllegiance())
        return;
    PAABB3 *box = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
    if (((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->min.x, position.z + box->min.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->max.x, position.z + box->min.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->max.x, position.z + box->max.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->min.x, position.z + box->max.z)) {
        if (!(flags & FLAG_FOGGED))
            flags |= 0x1000;
        flags |= FLAG_FOGGED;
    } else
        flags &= ~FLAG_FOGGED;
}

void CBuilding::ScatterUnitsFromFootprint()
{
    PAABB3 *box = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
    fixed width = box->max.x - box->min.x;
    box = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
    fixed depth = box->max.y - box->min.y;                  // the height, where the depth is meant
    for (s32 i = 0; i != 128; i++) {
        CUnit *unit = (CUnit *)Level_GetEntity(i);
        if (g_EntitySlotInUse[i] != 1)
            continue;
        if (unit->kind != CLASS_UNIT || unit->status != 0)
            continue;
        if (unit->position.x < position.x - width / 2 || unit->position.x > position.x + width / 2)
            continue;
        if (unit->position.z < position.z - depth / 2 || unit->position.z > position.z + depth / 2)
            continue;
        s32 tries = 30;
        fixed x, z;
        bool found = false;
        do {
            if (!tries--)
                break;
            s32 side = Utils_Random(0, 1) * 2 - 1;
            x = position.x, z = position.z;
            fixed random_x = Utils_Random(-360, 360);
            PVector3 way(random_x, 0, Utils_Random(-360, 360));
            way.Normalize();
            x = way.x * 4 + x + side + width * side / 2;
            z = way.z * 4 + z + side + depth * side / 2;
            found = CEntity_IsCollidingWithTerrain(x, z, Utils_Random(0, 1));
        } while (!found);
        if (found) {
            unit->position.x = x;
            unit->position.z = z;
            unit->DropOnTerrain();
            unit->SolveOverlapping();
        }
    }
}

void CBuilding::DoStay()
{
    EvaluateStaySituation();
    if (type == 2) {
        if (owner != 2 && g_SabotageFrames[owner][2] <= 0) {
            s32 interval = GetBuildingStat(faction, 2, STAT_PAY_MS);
            if (g_GameClock - status_timer > interval) {
                status_timer = g_GameClock;
                s32 pay = GetBuildingStat(faction, type, STAT_PAY);
                CGarrison *point = (CGarrison *)expansion;
                if (point) {
                    s32 left = point->reserve;
                    if (left != -1) {
                        if (pay > left)
                            pay = left;
                        if (left >= 1000 && left - pay < 1000) {
                            PlayEvaEvent(21, 4);
                            if (owner == 0) {
                                HudMessage message(0x201, -1, 5000);
                                cFastCQueue_tHUDText_EnQ(Messages, message);
                            }
                        } else if (left > 0 && left - pay <= 0) {
                            PlayEvaEvent(22, 4);
                            if (owner == 0) {
                                HudMessage message(0x202, -1, 5000);
                                cFastCQueue_tHUDText_EnQ(Messages, message);
                                cHUDData_AddBlip(g_SelectionManager, &position, 3);
                            }
                        }
                        ((CGarrison *)expansion)->reserve = left - pay;
                    }
                }
                if (owner == 0) {
                    if ((g_LevelIndex >= 1 && g_LevelIndex <= 8 || g_LevelIndex == 24 && g_DownloadedMapId >= 3000) &&
                        g_Difficulty == 0 && g_RedAlert3->online != 1)
                        pay += pay / 5;
                    g_PlayerMoney += pay;
                } else if (owner == 1)
                    g_AiMoney += pay;
            }
        }
        SetAnim(0, false);
        return;
    }
    s32 spare;
    if (owner == 0)
        spare = g_PlayerPower - g_PlayerPowerUsed;
    else if (owner == 1)
        spare = g_AiPowerOutput - g_AiPowerUsed;
    else
        spare = 0xfffc;
    if (spare <= 0 || g_SabotageFrames[owner][1] > 0) {
        if (faction == 1)
            low_power_latch = -1;
        SetAnim(4, false);
    } else {
        if (faction == 1 && low_power_latch == -1)
            low_power_latch = 0;
        SetAnim(0, false);
    }
    if ((spare <= 0 || script_hold) && type != 1 && type != 0) {
        CBuilding_UpdateLowPowerFlicker(this);
        offline = true;
    } else
        offline = false;
}

void CBuilding::Update(s32 ms)
{
    drawn = true;
    if (flags & FLAG_HIDDEN)
        drawn = false;
    if (stun_ms > 0 && hp > 0) {
        stun_ms -= ms;
        UpdateEffects(ms);
        hp_last_update = hp;
    } else {
        bool remembered = false;
        if (g_SelectionManager->fog) {
            fog_ms -= ms;
            if (fog_ms < 0) {
                CheckFOW();
                fog_ms = (GetSubType() + 1) * 500;
            }
            if ((flags & (FLAG_FOGGED | 0x1000)) == (FLAG_FOGGED | 0x1000)) {
                g_SelectionManager->on_screen[128 + g_SelectionManager->remembered_count++] = this;
                remembered = true;
            } else if (flags & FLAG_FOGGED)
                drawn = false;
        }
        if (!remembered && drawn) {
            g_SelectionManager->on_screen[g_SelectionManager->on_screen_count++] = this;
            CSelectionManager *selection = g_SelectionManager;
            if (!selection->fog || !(flags & (FLAG_INSIDE_CONTAINER | FLAG_FOGGED | FLAG_HIDDEN))) {
                selection->pickable[selection->pickable_count].entity = this;
                selection->pickable_count++;
            }
        }
        CEntity::Update(ms);
        if (status != BUILDING_CONSTRUCTING && status != BUILDING_SOLD && status != BUILDING_DESTROYED &&
            status != BUILDING_C4) {
            CSelectionManager *manager = g_SelectionManager;
            s32 bit = GetSubType();
            manager->owner_flags[GetAllegiance()] |= 1 << bit;
        }
        if (flags & FLAG_SKIP_UPDATE) {
            UpdateEffects(ms);
            hp_last_update = hp;
        } else {
            if (hp < max_hp && owner != 0) {
                if (PGetTime() - hit_at > GetBuildingStat(faction, type, STAT_REPAIR_DELAY_MS) &&
                    PGetTime() - repaired_at > GetBuildingStat(faction, type, STAT_REPAIR_MS)) {
                    s32 add = GetBuildingStat(faction, type, STAT_REPAIR_HP);
                    s32 cost = GetBuildingStat(faction, type, STAT_REPAIR_COST);
                    if (g_AiMoney - cost > 0) {
                        g_AiMoney -= cost;
                        if (hp + add < max_hp) {
                            hp += add;
                            if (damaged && hp > max_hp / 2) {
                                SetAnim(0, false);
                                damaged = false;
                            }
                        } else
                            hp = max_hp;
                    }
                    repaired_at = PGetTime();
                }
            }
            switch (status) {
            case BUILDING_CONSTRUCTING:
                counted = false;
                CMeshKeyFrameAnimation_Update(crane, ms);
                break;
            case BUILDING_ACTIVE:
                counted = true;
                DoStay();
                break;
            case BUILDING_FIRING:
                counted = true;
                DoFire();
                break;
            case BUILDING_DESTROYED:
                DoDie(false);
                break;
            case BUILDING_SOLD:
                DoDie(true);
                break;
            case BUILDING_STATUS_6:
                counted = true;
                DoActivate();
                break;
            case BUILDING_C4:
                DoDemolish();
                break;
            }
            UpdateEffects(ms);
            if (IsCapturable(type))
                CMeshKeyFrameAnimation_Update(flag, ms);
            hp_last_update = hp;
            if (g_MultiplayerFlag == 1 && g_GameClock - last_sent >= 1000) {
                last_sent = g_GameClock;
                g_RedAlert3->GetOpponent()->WriteBuildingUpdate(NetPacker_EncapsulatePacketBuildingUpdate(slot, hp, status));
            }
        }
    }
}

void CBuilding::ChangeAllegiance(s32 to)
{
    if (owner == to)
        return;
    s32 power = GetBuildingStat(faction, type, STAT_POWER);
    if (counted) {
        Level_DecEntityNo(CLASS_BUILDING, type, owner, 0);
        Level_IncEntityNo(CLASS_BUILDING, type, to, 0);
        s32 old = owner;
        if (old == 0)
            g_PlayerBuildCount--;
        else if (old == 1)
            g_AiBuildCount--;
        if (type == 1) {
            if (old == 0)
                g_PlayerPower += power;
            else if (old == 1)
                g_AiPowerOutput += power;
        }
        if (old == 0) {
            ClearFOW(position.x, position.z);
            if (power > 0)
                g_PlayerPowerUsed -= power;
        } else if (old == 1) {
            if (power > 0)
                g_AiPowerUsed -= power;
        }
    }
    CEntity_EraseCollision(this);
    if (to == 0) {
        SetFOW(position.x, position.z);
        CheckFOW();
    }
    owner = (s8)to;
    {
        s32 texture = GetColorScheme();
        CMeshKeyFrameAnimation_UpdateAnimTexData(body, texture, 0);
    }
    CEntity_ApplyCollision(this);
    if (counted) {
        if (owner == 0) {
            if (power > 0)
                g_PlayerPowerUsed += power;
            if (type == 1)
                g_PlayerPower -= power;
            if (g_PlayerPowerUsed > g_PlayerPower) {
                PlayEvaEvent(23, 4);
                HudMessage message(0x1e0, -1, 5000);
                cFastCQueue_tHUDText_EnQ(Messages, message);
            }
        } else if (owner == 1) {
            if (power > 0)
                g_AiPowerUsed += power;
            // the computer's supply follows a captured power plant only in online games
            if (g_RedAlert3->online == 1 && type == 1)
                g_AiPowerOutput -= power;
        }
        if (owner == 0)
            g_PlayerBuildCount++;
        else if (owner == 1)
            g_AiBuildCount++;
    }
    UpdateCaptureFlag();
}

void CBuilding::TakeDamage(s32 amount, s32 warhead, s32 attacker, u8 remote)
{
    if (g_RedAlert3->online == 1) {
        if (g_MultiplayerFlag == 1)
            g_RedAlert3->GetOpponent()->WriteTakeDamage(NetPacker_EncapsulatePacketTakeDamage(slot, amount, warhead, attacker));
        else if (!remote)
            return;
    }
    if (status == BUILDING_SOLD || status == BUILDING_DESTROYED)
        return;
    if (owner == 0) {
        if (attacked_alarm < 0)
            ai_attacked = false;
        attacked_alarm = 30;
        Event_building_under_attack(this);
    } else
        ai_attacked = true;
    s32 factor = g_DamageTable[warhead][armour];
    if (hp > 0) {
        s32 scaled = FixToInt(amount * factor);
        if (warhead != 2)
            amount = scaled;
        else {                                              // a share of the full hit points
            s32 share = max_hp * scaled;
            amount = share / 100;
            if (share % 100 != 0)
                amount++;
        }
        if (owner != 0 || !(g_CheatBits & 2)) {
            hp -= amount;
            if (warhead == 2)
                stun_ms = 5000;
        }
        hit_at = PGetTime();
        repaired_at = PGetTime();
        CEntity *source = Level_GetEntity(attacker);
        if (source && source->kind == CLASS_UNIT)
            CUnit_ReceiveExperience(source, hp, amount, faction, CLASS_BUILDING, type, GetVeterancy());
        if (hp <= 0) {
            if (owner == 0) {
                if (type == 0)
                    PlayEvaEvent(16, 3);
            } else if (owner == 1 && type == 0)
                PlayEvaEvent(17, 3);
            hp = 0;
            SetState(BUILDING_DESTROYED);
            for (s32 i = 0; i != 256; i++) {
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *entity = Level_GetEntity(i);
                    if (entity->GetTarget() == slot)
                        entity->SetTarget(-1);
                }
            }
        } else if (hp < max_hp >> 1)
            damaged = true;
    }
    hit = true;
}

void CBuilding::SetPosition(fixed x, fixed y, fixed z)
{
    position.x = x;
    position.y = y;
    position.z = z;
    SetRallyPosition(position + exit_offset);
}

void CBuilding::SetPosition(const PVector3 &to)
{
    position = to;
    SetRallyPosition(position + exit_offset);
}

void CBuilding::SetRallyPosition(PVector3 point)
{
    rally = point;
}

PVector3 *CBuilding::GetRallyPos()
{
    return &rally;
}

s32 CBuilding::GetTarget()
{
    return target;
}

void CBuilding::SetTarget(s32 to)
{
    target = to;
}

bool CBuilding::IsSelected()
{
    return selected;
}

bool CBuilding::IsPrimary()
{
    return primary;
}
static inline bool IsInFOW(const CEntity *entity) { return (entity->flags & FLAG_FOGGED) != 0; }

struct FlagHalves { u16 low, high; };
void CBuilding::SetSelected(bool on)
{
    s32 want = on;
    if (g_SelectionManager->fog && ((want != 0) & ((FlagHalves *)&flags)->high))
        selected = false;
    else
        selected = on;
}

void CBuilding::SetPrimary(bool on)
{
    primary = on;
}

bool CBuilding::IsVisible()
{
    return g_FrameCounter_103c7c - last_draw_frame < 2;
}

s32 CBuilding::GetCommands()
{
    return armed ? 16 : 0;
}

s32 CBuilding::GetSubType()
{
    return type;
}

fixed CBuilding::GetFOWRange()
{
    return reveal_radius;
}

s32 CBuilding::GetSelFrame()
{
    return bracket_stamp;
}

void CBuilding::SetSelFrame(s32 stamp)
{
    bracket_stamp = stamp;
}

void CBuilding::AddLife(s32 add)
{
    hp += add;
}

void CBuilding::SetLife(s32 to)
{
    hp = to;
}

s32 CBuilding::GetBulletId()
{
    return bullet;
}

bool CBuilding::CanAttackAir()
{
    return type == 10;
}

bool CBuilding::CanAttackSol()
{
    return type != 10;
}

CExpansionPoint *CBuilding::GetExpansionPoint()
{
    return expansion;
}

void CBuilding::SetBuildStatus(s32 progress, s32 slot_index)
{
    if (progress < 0)
        return;
    s32 before = build_gain;
    fixed ratio = FixDiv(IntToFix(progress), IntToFix(360));
    // the site starts with a quarter of the hit points and 5 more, and gains the rest of the 75 %
    build_gain = FixToInt(FixMul(FIXED(max_hp * 0.25f * 3.0f + 5.0f), ratio));
    s32 now = hp - before + build_gain;
    hp = now;
    if (now >= max_hp)
        hp = max_hp;
    if (slot_index == -1)
        return;
    s32 total = GetBuildTime(GetAllegiance(), g_BuildJobs[slot_index * 9 + 6], g_BuildJobs[slot_index * 9]);
    if (faction == 2 && total - g_BuildSlots[slot_index] > 1500 && !crane_done[0]) {
        crane_done[0] = true;
        crane->AddSubMesh(g_BuildupMeshSlotTable[faction][type][2]);
        crane->layer_flags[crane->mesh_count - 1] |= 0x100;
        {
            s32 texture = GetColorScheme();
            CMeshKeyFrameAnimation_UpdateAnimTexData(crane, texture, 0);
        }
    }
    if (total - g_BuildSlots[slot_index] < 8000) {
        position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0) + FIXED(0.05);
        s32 rest = total - g_BuildSlots[slot_index];
        s64 down = IntToFix(1) - FixDiv(IntToFix(rest), IntToFix(8000));
        PAABB3 *bounds = CMeshKeyFrameAnimation_GetCollisionBox(body);
        s64 height = bounds->max.y - bounds->min.y;
        position.y -= height * down >> 16;
    }
    if (g_BuildSlots[slot_index] < 1500 && !crane_done[1]) {
        crane_done[1] = true;
        crane->mesh_count = 0;
        crane->AddSubMesh(g_BuildupMeshSlotTable[faction][type][1]);
        {
            s32 texture = GetColorScheme();
            CMeshKeyFrameAnimation_UpdateAnimTexData(crane, texture, 0);
        }
    }
}

void CBuilding::BuildComplete(bool silent)
{
    if (status == BUILDING_DESTROYED) {
        if (dust_fx)
            dust_fx->SetEffectLastLoop(-1);
        return;
    }
    s32 *table = StatsOf(faction);
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0) + FIXED(0.05);
    s32 power = table[type * 37 + STAT_POWER];
    Level_IncEntityNo(CLASS_BUILDING, type, owner, 0);
    low_power_latch = 0;
    charging = false;
    v19c = -1;
    last_shot = g_GameClock;
    SetBuildStatus(360, -1);
    if (owner == 0) {
        g_PlayerBuildCount++;
        if (power > 0) {
            g_PlayerPowerUsed = power + g_PlayerPowerUsed;
            if (g_PlayerPower < g_PlayerPowerUsed && !silent) {
                PlayEvaEvent(23, 4);
                HudMessage message(0x1e0, -1, 5000);
                cFastCQueue_tHUDText_EnQ(Messages, message);
            }
        } else
            g_PlayerPower -= power;
    } else if (owner == 1) {
        g_AiBuildCount++;
        if (power > 0)
            g_AiPowerUsed += power;
        else
            g_AiPowerOutput -= power;
    }
    if (dust_fx)
        dust_fx->SetEffectLastLoop(-1);
    SetState(BUILDING_ACTIVE);
}
