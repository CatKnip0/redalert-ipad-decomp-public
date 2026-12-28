#include "game.h"
#include "zero.h"

bool CUnit_CheckWithinCollisionRegions(CUnit *unit, fixed x, fixed y, fixed z);
bool UtilEntity_IsUnitInTrigger(s32 area, CUnit *unit, fixed x, fixed y, fixed z);
extern s32 g_AreaCount, g_AreaRecords[];              // 18 words an area
bool CTerrainEOS_CheckWithinCollisionBoundary(Terrain *terrain, s32 x, s32 z, s32 a, s32 b);
bool CEntity_IsCollidingWithTerrain(fixed x, fixed z, s32 layer);
s32 ComputeShortestAngle(s32 from, s32 to);
void CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(CMeshKeyFrameAnimation *model, fixed degrees, fixed x, fixed y, fixed z);
const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
void Level_IncEntityNo(s32 kind, s32 type, s32 owner, s8 group);
void UtilEntity_CheckTriggers(CUnit *unit, fixed x, fixed y, fixed z);
static inline bool InRange(s32 v, s32 low, s32 high) { return v >= low && v <= high; }
CTerrainEOS *CTerrainSceneNode_GetSectorPointer(World *world, const PVector3 *position);
extern "C" void *memcpy(void *to, const void *from, u32 size);
void CEntity_Get3DOrientation(CEntity *entity, PVector3 *out, u8 octant);
void Level_DeleteEntity(s32 slot);
CEntity *CEntity_FindTarget(CEntity *from, s32 owner, fixed sight_sq, fixed range_sq, s32 type, s32 a);
s32 UtilEntity_Get_WayPoint(s32 id);
extern s32 g_Waypoints[];               // id, x, z, layer, next, wait
s32 FindGarrisonSlot(s32 owner);
CEntity *Level_SpawnEntity(s32 kind, bool a);
PVector3 ***CMeshKeyFrame_GetHooksForFrame(CMesh *mesh, u16 frame);
s32 Level_GetUnitAnimStats(s32 type, s32 column);
extern CMeshKeyFrameAnimation *g_UnitMeshSlots[];
s32 Pathfinder_RequestPath(fixed from_x, fixed from_z, s32 from_layer, fixed x, fixed z, s32 layer);
s32 Pathfinder_UpdatePathData(s32 request, fixed from_x, fixed from_z, s32 from_layer, fixed x, fixed z, s32 layer);
s32 Pathfinder_GetPathStatus(s32 request);
s32 Pathfinder_CopyOutPath(s32 request, s32 *to, s32 size);
void CEntity_Demolish(CEntity *building, CUnit *by);
void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a);
CEntity *CEntity_FireBullet(CUnit *from, s32 owner, s32 bullet, s32 damage, s32 target, PVector3 at, s32 barrel);
void Level_DecEntityNo(s32 kind, s32 type, s32 owner, s8 group);
void Event_building_capture(CBuilding *building);
void Event_unit_under_atack(CUnit *unit);
bool RayAABB(const PVector3 &from, PVector3 to, const PAABB3 &box, PVector3 *at);
void PAABB3_Add(PAABB3 *box, fixed x, fixed y, fixed z);
static const fixed g_DamageTable[5][4] = {   // by warhead and armour
    { FIXED(1), FIXED(0.5), FIXED(0.25), FIXED(0.25) },
    { FIXED(1), FIXED(1), FIXED(0.5), FIXED(1) },
    { FIXED(1), FIXED(1), FIXED(1), FIXED(1) },
    { FIXED(1), FIXED(1), FIXED(1), FIXED(1) },
    { FIXED(1), 0, 0, 0 },
};
void *NetPacker_EncapsulateRequestPathQuerry(s32 slot, s32 x, s32 y, s32 z, s32 layer);
void *NetPacker_EncapsulateRequestPathResponse(s32 slot, const s32 *path, s32 index);
void *NetPacker_EncapsulateActionPacket(s32 slot, s32 order, s32 target, s32 x, s32 y, s32 z, s32 layer);
void *NetPacker_EncapsulatePacketGarrisonBuildingAddUnit(s32 garrison, s32 slot);
void *BuildMsg_CaptureBuilding(s32 slot, s32 building, s32 owner);
void *NetPacker_EncapsulatePacketUnitReady(s32 slot);
void *NetPacker_EncapsulatePacketUnitUpdate(s32 slot, s16 target, fixed x, fixed y, fixed z, s8 status, s8 order, s16 hp);
void *NetPacker_EncapsulatePacketTakeDamage(s32 slot, s32 damage, s32 bullet, s32 attacker);

inline void CUnit::LookForTarget()
{
    if (--scan_counter > 0)
        return;
    scan_counter = 100;
    if (flags & FLAG_NO_AUTO_TARGET)
        return;
    if (target != -1 && DistanceSq(position, g_EntityPool[target]->position) <= sight_sq)
        return;
    CEntity *enemy = Scan();
    if (enemy)
        target = enemy->slot;
}
inline bool CUnit::CanPick(u32 mask)
{
    if (!(mask & 2))
        return false;
    if (flags & FLAG_INSIDE_CONTAINER)
        return false;
    if (mask & 1) {
        if (flags & FLAG_HIDDEN)
            return false;
        if (flags & FLAG_FOGGED && g_SelectionManager->fog)
            return false;
    }
    return !IsDead();
}

void CUnit::UpdateOrientation()
{
    fixed left = body_yaw_target - body_yaw;
    if (Abs(left) < FIXED(0.01)) {
        body_yaw = body_yaw_target;
    } else {
        fixed total = body_yaw_target - body_yaw_start;
        fixed step = FixDiv(total, FixMul(IntToFix(body_turn_updates), FixDiv(Abs(total), IntToFix(360))));
        if (Abs(step) <= Abs(left))
            left = step;
        body_yaw += left;
        body->SetYRotate(body_yaw);
    }
    body_angle = FixToInt(body_yaw);
}

void CUnit::UpdateOrientationM()
{
    fixed left = body_yaw_target - body_yaw;
    if (Abs(left) < FIXED(0.01)) {
        body_yaw = body_yaw_target;
    } else {
        fixed total = body_yaw_target - body_yaw_start;
        fixed turn = FixMul(FixDiv(total, Abs(total)), IntToFix(360));
        fixed time = FixDiv(FixMul(Abs(total), IntToFix(body_turn_updates)), IntToFix(360));
        fixed step = FixMul(FixDiv(turn, time), g_FrameDtSeconds);
        if (Abs(step) > Abs(left))
            body_yaw += left;
        else
            body_yaw += step;
        body->SetYRotate(body_yaw);
    }
    body_angle = FixToInt(body_yaw);
}

void CUnit::UpdateTurretOrientation()
{
    fixed left = turret_yaw_target - turret_yaw;
    if (Abs(left) >= FIXED(0.01)) {
        fixed total = turret_yaw_target - turret_yaw_start;
        fixed step = FixDiv(total, FixMul(IntToFix(turret_turn_updates), FixDiv(Abs(total), IntToFix(360))));
        if (Abs(step) <= Abs(left))
            left = step;
        turret_yaw += left;
        turret->SetYRotate(turret_yaw);
        if (extra)
            extra->SetYRotate(turret_yaw);
    } else {
        turret_yaw = turret_yaw_target;
        turret->SetYRotate(turret_yaw);
    }
    turret_angle = FixToInt(turret_yaw);
}

void CUnit::UpdateTurretOrientationM()
{
    fixed left = turret_yaw_target - turret_yaw;
    if (Abs(left) >= FIXED(0.01)) {
        fixed total = turret_yaw_target - turret_yaw_start;
        fixed turn = FixMul(FixDiv(total, Abs(total)), IntToFix(360));
        fixed time = FixDiv(FixMul(Abs(total), IntToFix(turret_turn_updates)), IntToFix(360));
        fixed step = FixMul(FixDiv(turn, time), g_FrameDtSeconds);
        if (Abs(step) > Abs(left))
            turret_yaw += left;
        else
            turret_yaw += step;
        turret->SetYRotate(turret_yaw);
        if (extra)
            extra->SetYRotate(turret_yaw);
    } else {
        turret_yaw = turret_yaw_target;
        turret->SetYRotate(turret_yaw);
    }
    turret_angle = FixToInt(turret_yaw);
}

void CUnit::DropOnTerrain()
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, layer);
}

bool CUnit::TurnTowards3D(fixed x, fixed y, fixed z, bool slowly, u8 only_turret, u8 only_body)
{
    PVector3 to(x, y, z);
    to.Normalize();
    s32 angle = FixToInt(PAcos(PVector3_Dot(&forward, &to)) * 360);
    if (!only_turret)
        direction = to;
    if (0 > to.x)
        angle = -angle;
    if (!slowly) {
        if (!only_turret) {
            body_angle = angle;
            body->SetYRotate(IntToFix(angle));
            body_yaw = body_yaw_start = body_yaw_target = IntToFix(angle);
        }
        if (!only_body && turret) {
            turret_angle = angle;
            turret->SetYRotate(IntToFix(angle));
            turret_yaw = turret_yaw_start = turret_yaw_target = IntToFix(turret_angle);
        }
    } else {
        if (!only_turret) {
            s32 now = body_angle % 360;
            body_angle = now;
            angle = ComputeShortestAngle(now, angle);
            body_yaw = body_yaw_start = IntToFix(now);
            body_yaw_target = IntToFix(angle);
        }
        if (!only_body) {
            turret_angle %= 360;
            turret_yaw = turret_yaw_start = IntToFix(turret_angle);
            turret_yaw_target = IntToFix(ComputeShortestAngle(turret_angle, angle));
        }
    }
    return true;
}

void CUnit::SetLeash(fixed x, fixed z, s32 to_layer)
{
    waypoint->guard_x = x;
    waypoint->guard_z = z;
    waypoint->guard_layer = to_layer;
}

void SetEntityMaxSpeed(CUnit *unit, s32 speed)
{
    unit->v_max = (fixed)(speed * 0.1f * 65536.0f);
}

void CUnit::ComputeCinematic(s32 index)
{
    speed = start_speed;
    path_time = 0;
    path_distance = 0;
    if (index < 0) {
        accel_distance = 0;
        accel_rate = 0;
        cruise_time = 0;
        cruise_distance = 0;
        cruise_rate = 0;
        decel_distance = 0;
        decel_rate = 0;
        return;
    }
    fixed distance = 0;
    for (s32 i = 0; i < index - 2; i += 3)
        distance += Abs(path[i + 3] - path[i]) + Abs(path[i + 4] - path[i + 1]);
    accel_rate = FixDiv(v_max - start_speed, accel_time);
    accel_distance = FixDiv(FixMul(v_max, v_max) - FixMul(start_speed, start_speed), FixMul(accel_rate, IntToFix(2)));
    decel_rate = FixDiv(v_max - start_speed, decel_time);
    decel_distance = FixDiv(FixMul(v_max, v_max) - FixMul(start_speed, start_speed), FixMul(decel_rate, IntToFix(2)));
    cruise_rate = 0;
    cruise_distance = distance - decel_distance - accel_distance;
    cruise_time = FixDiv(cruise_distance, v_max);
}

void CUnit::UpdateAirPosition(PVector3 *at)
{
    fixed t = path_distance ? FixDiv(FixMul(v_max, path_time), path_distance) : 0;
    if (t > IntToFix(1))
        t = IntToFix(1);
    fixed u = IntToFix(1) - t;
    at->y = FixMul(climb[0].y, FixMul(u, u)) + FixMul(climb[1].y, FixMul(FixMul(IntToFix(2), t), u)) +
        FixMul(climb[2].y, FixMul(t, t));
    path_time += g_FrameDtSeconds;
}

void CUnit::DoAction_Guard()
{
    if (hp <= 0)
        return;
    target = -1;
    scan_counter = 0;
    path_index = -1;
    SetState(STATUS_IDLE);
    SetLeash(position.x, position.z, layer);
}

void CUnit::CheckEmpty()
{
    fog_chunk = 0;
    reveal.x = IntToFix(-1000);
    reveal.y = 0;
    reveal.z = IntToFix(-1000);
    fog_ms = -2000;
}

void CUnit::UpdateSelfHeal(s32 ms)
{
    if (rank >= self_heal_min_rank || g_SelectionManager->owner_flags[GetAllegiance()] & 0x10000) {
        if (hp < max_hp && hp > 0) {
            s32 period = g_RedAlert3->online == 1 ? 1000 : 100;
            s32 times = (self_heal_ms + ms) / period;
            if (times < 0)
                times = 0;
            hp += self_heal_hp * times;
            self_heal_ms += ms - times * period;
            if (self_heal_ms < 0)
                self_heal_ms = 0;
            if (hp > max_hp)
                hp = max_hp;
        } else {
            self_heal_ms = 0;
        }
    } else {
        self_heal_ms = 0;
    }
}

void CUnit::SetDamage(s32 to)
{
    damage = to;
}

void CUnit::SetFactionByType()
{
    switch (type) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 7: case 8: case 15: case 16: case 17: case 20: case 21: case 24:
        SetFaction(0);
        break;
    case 6: case 9: case 10: case 11: case 12: case 13: case 14: case 18: case 19: case 22: case 23: case 25: case 26:
        SetFaction(1);
        break;
    case 27: case 28: case 29: case 30: case 31: case 32: case 33: case 34: case 35: case 36: case 37: case 38:
        SetFaction(2);
        break;
    }
}

void CUnit::UpdateSpeedProfile(fixed dt, fixed max_speed, fixed min_speed, fixed moved)
{
    path_time += dt;
    path_distance += moved;
    if (path_distance <= accel_distance) {
        speed += FixMul(dt, accel_rate);
        if (speed > max_speed)
            speed = max_speed;
    } else if (path_distance >= accel_distance + cruise_distance) {
        speed -= FixMul(dt, decel_rate);
        if (speed < min_speed)
            speed = min_speed;
    } else {
        speed = max_speed;
    }
}

bool CUnit::IsAirUnit()
{
    return type == 16 || type == 17 || type == 20 || type == 22 || type == 19 || type == 26 || type == 36 || type == 37 ||
        type == 38;
}

bool IsInfantryLikeTarget(CEntity *entity)
{
    return entity->type == 0 || entity->type == 24 || entity->type == 2 || entity->type == 10 || entity->type == 9 ||
        entity->type == 25 || entity->type == 29 || entity->type == 30 || entity->type == 32;
}

s32 CUnit::GetColorScheme()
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
    s32 texture = g_SmeTeamTextureTableA[faction][colour];
    if (texture == -1)
        texture = g_SmeTeamTextureTableA[faction][g_TeamColourTable[g_PlayerFaction][g_AiFaction][2]];
    return texture;
}

void CUnit::ExitGarrison()
{
    container = -1;
    flags &= ~FLAG_INSIDE_CONTAINER;
    position = entry_position;
}

void CUnit::LoadFromFile(CStream *stream)
{
    CEntity::LoadFromFile(stream);
    s32 size = 0;
    u8 data[4096];
    u8 *at = data;
    stream->Read(&size, sizeof size);
    stream->Read(at, size);
    PMemCopy(&group, at, sizeof group); at += sizeof group;
    PMemCopy(&hp, at, sizeof hp); at += sizeof hp;
    PMemCopy(&max_hp, at, sizeof max_hp); at += sizeof max_hp;
    PMemCopy(&v_max, at, sizeof v_max); at += sizeof v_max;
    PMemCopy(&start_speed, at, sizeof start_speed); at += sizeof start_speed;
    PMemCopy(&sight_sq, at, sizeof sight_sq); at += sizeof sight_sq;
    PMemCopy(&leash_sq, at, sizeof leash_sq); at += sizeof leash_sq;
    PMemCopy(&range_sq, at, sizeof range_sq); at += sizeof range_sq;
    PMemCopy(&reload_ms, at, sizeof reload_ms); at += sizeof reload_ms;
    PMemCopy(&damage, at, sizeof damage); at += sizeof damage;
    PMemCopy(&armour, at, sizeof armour); at += sizeof armour;
    PMemCopy(&bullet, at, sizeof bullet); at += sizeof bullet;
    PMemCopy(&rank, at, sizeof rank); at += sizeof rank;
    PMemCopy(&self_heal_idle_s, at, sizeof self_heal_idle_s); at += sizeof self_heal_idle_s;
    PMemCopy(&xp_per_rank, at, sizeof xp_per_rank); at += sizeof xp_per_rank;
    PMemCopy(&xp, at, sizeof xp); at += sizeof xp;
    PMemCopy(&rank_damage, at, sizeof rank_damage); at += sizeof rank_damage;
    PMemCopy(&rank_reload, at, sizeof rank_reload); at += sizeof rank_reload;
    PMemCopy(&self_heal_hp, at, sizeof self_heal_hp); at += sizeof self_heal_hp;
    PMemCopy(&self_heal_ms, at, sizeof self_heal_ms); at += sizeof self_heal_ms;
    PMemCopy(&self_heal_min_rank, at, sizeof self_heal_min_rank); at += sizeof self_heal_min_rank;
    PMemCopy(&is_vehicle, at, sizeof is_vehicle); at += sizeof is_vehicle;
    PMemCopy(&death_style, at, sizeof death_style); at += sizeof death_style;
    PMemCopy(&drawn, at, sizeof drawn); at += sizeof drawn;
    PMemCopy(&init_flag, at, sizeof init_flag); at += sizeof init_flag;
    PMemCopy(&has_turret, at, sizeof has_turret); at += sizeof has_turret;
    PMemCopy(&engaged_target, at, sizeof engaged_target); at += sizeof engaged_target;
    PMemCopy(&turret_octant, at, sizeof turret_octant); at += sizeof turret_octant;
    PMemCopy(&v174, at, sizeof v174); at += sizeof v174;
    PMemCopy(&v178, at, sizeof v178); at += sizeof v178;
    PMemCopy(&v17c, at, sizeof v17c); at += sizeof v17c;
    PMemCopy(&v180, at, sizeof v180); at += sizeof v180;
    PMemCopy(&v184, at, sizeof v184); at += sizeof v184;
    PMemCopy(&v188, at, sizeof v188); at += sizeof v188;
    PMemCopy(&v1e8, at, sizeof v1e8); at += sizeof v1e8;
    PMemCopy(&target, at, sizeof target); at += sizeof target;
    PMemCopy(&path, at, sizeof path); at += sizeof path;
    PMemCopy(&path_request, at, sizeof path_request); at += sizeof path_request;
    PMemCopy(&path_index, at, sizeof path_index); at += sizeof path_index;
    PMemCopy(&faced_index, at, sizeof faced_index); at += sizeof faced_index;
    PMemCopy(&order, at, sizeof order); at += sizeof order;
    PMemCopy(&was_attacked, at, sizeof was_attacked); at += sizeof was_attacked;
    PMemCopy(&vb61, at, sizeof vb61); at += sizeof vb61;
    PMemCopy(&vb62, at, sizeof vb62); at += sizeof vb62;
    PMemCopy(&scan_counter, at, sizeof scan_counter); at += sizeof scan_counter;
    PMemCopy(&idle_ms, at, sizeof idle_ms); at += sizeof idle_ms;
    PMemCopy(&scan_gate, at, sizeof scan_gate); at += sizeof scan_gate;
    PMemCopy(&last_shot, at, sizeof last_shot); at += sizeof last_shot;
    PMemCopy(&shot_moving, at, sizeof shot_moving); at += sizeof shot_moving;
    PMemCopy(&container, at, sizeof container); at += sizeof container;
    PMemCopy(&stats22, at, sizeof stats22); at += sizeof stats22;
    PMemCopy(&alt_target, at, sizeof alt_target); at += sizeof alt_target;
    PMemCopy(&bonus_damage, at, sizeof bonus_damage); at += sizeof bonus_damage;
    PMemCopy(&suppressed, at, sizeof suppressed); at += sizeof suppressed;
    PMemCopy(&no_flinch, at, sizeof no_flinch); at += sizeof no_flinch;
    PMemCopy(&invulnerable, at, sizeof invulnerable); at += sizeof invulnerable;
    PMemCopy(&stats_mask, at, sizeof stats_mask); at += sizeof stats_mask;
    PMemCopy(&path_waypoint, at, sizeof path_waypoint); at += sizeof path_waypoint;
    PMemCopy(&path_wait, at, sizeof path_wait); at += sizeof path_wait;
    PMemCopy(&reveal, at, sizeof reveal); at += sizeof reveal;
    PMemCopy(&fog_ms, at, sizeof fog_ms); at += sizeof fog_ms;
    PMemCopy(&pick_box[0], at, sizeof pick_box[0]); at += sizeof pick_box[0];
    PMemCopy(&pick_box[1], at, sizeof pick_box[1]); at += sizeof pick_box[1];
    PMemCopy(&pick_box[2], at, sizeof pick_box[2]); at += sizeof pick_box[2];
    PMemCopy(&pick_box[3], at, sizeof pick_box[3]); at += sizeof pick_box[3];
    PMemCopy(&outer_radius, at, sizeof outer_radius); at += sizeof outer_radius;
    PMemCopy(&inner_radius, at, sizeof inner_radius); at += sizeof inner_radius;
    PMemCopy(&saved_order, at, sizeof saved_order); at += sizeof saved_order;
    PMemCopy(&saved_target, at, sizeof saved_target); at += sizeof saved_target;
    PMemCopy(&saved_x, at, sizeof saved_x); at += sizeof saved_x;
    PMemCopy(&saved_y, at, sizeof saved_y); at += sizeof saved_y;
    PMemCopy(&saved_z, at, sizeof saved_z); at += sizeof saved_z;
    PMemCopy(&saved_layer, at, sizeof saved_layer); at += sizeof saved_layer;
    PMemCopy(&bank, at, sizeof bank); at += sizeof bank;
    PMemCopy(&selected, at, sizeof selected); at += sizeof selected;
    PMemCopy(&waypoint_reached, at, sizeof waypoint_reached); at += sizeof waypoint_reached;
    PMemCopy(&fog_chunk_index, at, sizeof fog_chunk_index); at += sizeof fog_chunk_index;
    PMemCopy(&path_time, at, 0x54); at += 0x54;
    PMemCopy(&wait_state, at, sizeof wait_state); at += sizeof wait_state;
    PMemCopy(&dir_to_waypoint, at, sizeof dir_to_waypoint); at += sizeof dir_to_waypoint;
    PMemCopy(&min_x, at, 0x10); at += 0x10;
    PMemCopy(&attack_move, at, sizeof attack_move); at += sizeof attack_move;
    PMemCopy(&entry_position, at, sizeof entry_position); at += sizeof entry_position;
    PMemCopy(&bracket_stamp, at, sizeof bracket_stamp); at += sizeof bracket_stamp;
    PMemCopy(&rally, at, sizeof rally); at += sizeof rally;
}

u16 CUnit::SaveToFile(CStream *stream, u16 crc)
{
    u8 data[4096];
    void *at = data;
    u16 sum = CEntity::SaveToFile(stream, crc);
    at = PMemCopy(at, &group, sizeof group);
    at = PMemCopy(at, &hp, sizeof hp);
    at = PMemCopy(at, &max_hp, sizeof max_hp);
    at = PMemCopy(at, &v_max, sizeof v_max);
    at = PMemCopy(at, &start_speed, sizeof start_speed);
    at = PMemCopy(at, &sight_sq, sizeof sight_sq);
    at = PMemCopy(at, &leash_sq, sizeof leash_sq);
    at = PMemCopy(at, &range_sq, sizeof range_sq);
    at = PMemCopy(at, &reload_ms, sizeof reload_ms);
    at = PMemCopy(at, &damage, sizeof damage);
    at = PMemCopy(at, &armour, sizeof armour);
    at = PMemCopy(at, &bullet, sizeof bullet);
    at = PMemCopy(at, &rank, sizeof rank);
    at = PMemCopy(at, &self_heal_idle_s, sizeof self_heal_idle_s);
    at = PMemCopy(at, &xp_per_rank, sizeof xp_per_rank);
    at = PMemCopy(at, &xp, sizeof xp);
    at = PMemCopy(at, &rank_damage, sizeof rank_damage);
    at = PMemCopy(at, &rank_reload, sizeof rank_reload);
    at = PMemCopy(at, &self_heal_hp, sizeof self_heal_hp);
    at = PMemCopy(at, &self_heal_ms, sizeof self_heal_ms);
    at = PMemCopy(at, &self_heal_min_rank, sizeof self_heal_min_rank);
    at = PMemCopy(at, &is_vehicle, sizeof is_vehicle);
    at = PMemCopy(at, &death_style, sizeof death_style);
    at = PMemCopy(at, &drawn, sizeof drawn);
    at = PMemCopy(at, &init_flag, sizeof init_flag);
    at = PMemCopy(at, &has_turret, sizeof has_turret);
    at = PMemCopy(at, &engaged_target, sizeof engaged_target);
    at = PMemCopy(at, &turret_octant, sizeof turret_octant);
    at = PMemCopy(at, &v174, sizeof v174);
    at = PMemCopy(at, &v178, sizeof v178);
    at = PMemCopy(at, &v17c, sizeof v17c);
    at = PMemCopy(at, &v180, sizeof v180);
    at = PMemCopy(at, &v184, sizeof v184);
    at = PMemCopy(at, &v188, sizeof v188);
    at = PMemCopy(at, &v1e8, sizeof v1e8);
    at = PMemCopy(at, &target, sizeof target);
    at = PMemCopy(at, &path, sizeof path);
    at = PMemCopy(at, &path_request, sizeof path_request);
    at = PMemCopy(at, &path_index, sizeof path_index);
    at = PMemCopy(at, &faced_index, sizeof faced_index);
    at = PMemCopy(at, &order, sizeof order);
    at = PMemCopy(at, &was_attacked, sizeof was_attacked);
    at = PMemCopy(at, &vb61, sizeof vb61);
    at = PMemCopy(at, &vb62, sizeof vb62);
    at = PMemCopy(at, &scan_counter, sizeof scan_counter);
    at = PMemCopy(at, &idle_ms, sizeof idle_ms);
    at = PMemCopy(at, &scan_gate, sizeof scan_gate);
    at = PMemCopy(at, &last_shot, sizeof last_shot);
    at = PMemCopy(at, &shot_moving, sizeof shot_moving);
    at = PMemCopy(at, &container, sizeof container);
    at = PMemCopy(at, &stats22, sizeof stats22);
    at = PMemCopy(at, &alt_target, sizeof alt_target);
    at = PMemCopy(at, &bonus_damage, sizeof bonus_damage);
    at = PMemCopy(at, &suppressed, sizeof suppressed);
    at = PMemCopy(at, &no_flinch, sizeof no_flinch);
    at = PMemCopy(at, &invulnerable, sizeof invulnerable);
    at = PMemCopy(at, &stats_mask, sizeof stats_mask);
    at = PMemCopy(at, &path_waypoint, sizeof path_waypoint);
    at = PMemCopy(at, &path_wait, sizeof path_wait);
    at = PMemCopy(at, &reveal, sizeof reveal);
    at = PMemCopy(at, &fog_ms, sizeof fog_ms);
    at = PMemCopy(at, &pick_box[0], sizeof pick_box[0]);
    at = PMemCopy(at, &pick_box[1], sizeof pick_box[1]);
    at = PMemCopy(at, &pick_box[2], sizeof pick_box[2]);
    at = PMemCopy(at, &pick_box[3], sizeof pick_box[3]);
    at = PMemCopy(at, &outer_radius, sizeof outer_radius);
    at = PMemCopy(at, &inner_radius, sizeof inner_radius);
    at = PMemCopy(at, &saved_order, sizeof saved_order);
    at = PMemCopy(at, &saved_target, sizeof saved_target);
    at = PMemCopy(at, &saved_x, sizeof saved_x);
    at = PMemCopy(at, &saved_y, sizeof saved_y);
    at = PMemCopy(at, &saved_z, sizeof saved_z);
    at = PMemCopy(at, &saved_layer, sizeof saved_layer);
    at = PMemCopy(at, &bank, sizeof bank);
    at = PMemCopy(at, &selected, sizeof selected);
    at = PMemCopy(at, &waypoint_reached, sizeof waypoint_reached);
    at = PMemCopy(at, &fog_chunk_index, sizeof fog_chunk_index);
    at = PMemCopy(at, &path_time, 0x54);
    at = PMemCopy(at, &wait_state, sizeof wait_state);
    at = PMemCopy(at, &dir_to_waypoint, sizeof dir_to_waypoint);
    at = PMemCopy(at, &min_x, 0x10);
    at = PMemCopy(at, &attack_move, sizeof attack_move);
    at = PMemCopy(at, &entry_position, sizeof entry_position);
    at = PMemCopy(at, &bracket_stamp, sizeof bracket_stamp);
    at = PMemCopy(at, &rally, sizeof rally);
    s32 used = (u8 *)at - data;
    s32 size = used;
    stream->Write(&size, 4);
    sum = Crc16_Update(&size, 4, sum);
    stream->Write(data, used);
    return Crc16_Update(data, used, sum);
}

s32 CUnit::FindAssist()
{
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CUnit *unit = (CUnit *)Level_GetEntity(i);
        if (unit == this || unit->kind != CLASS_UNIT)
            continue;
        if (GetAllegiance() == unit->GetAllegiance() && unit->target != -1) {
            CEntity *enemy = g_EntityPool[unit->target];
            if (enemy->kind != CLASS_UNIT)
                continue;
            s32 dx = (position.x - unit->position.x) >> 16, dz = (position.z - unit->position.z) >> 16;
            s32 ex = (position.x - enemy->position.x) >> 16, ez = (position.z - enemy->position.z) >> 16, sx = ex * ex, sz = ez * ez;
            if (IntToFix(dx * dx + dz * dz) <= sight_sq && IntToFix(sz + sx) > range_sq)
                return unit->slot;
        }
    }
    return -1;
}

void CUnit::DoAreaDamage()
{
    PAABB3 box = *CMeshKeyFrameAnimation_GetCollisionBox(body);
    box.Translate(position);
    s32 full_hp = Level_GetUnitStats(type, 0);
    for (s32 i = 0; i < 256; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *entity = Level_GetEntity(i);
            if (box.Contains(entity->position) && GetAllegiance() != entity->GetAllegiance())
                entity->TakeDamage(full_hp / 2, 1, slot, 0);
        }
    }
}

void CUnit::AddColPair(cColPair *pair)
{
    if (!pairs)
        pairs = new CAutoVec<cColPair *>(8, 4);
    pairs->Push(pair);
}

bool CUnit::SolveOverlapping()
{
    if (g_MultiplayerFlag == 2 || IsAirUnit())
        return false;
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CEntity *unit = Level_GetEntity(i);
        if (unit == this || unit->kind != CLASS_UNIT || unit->status != STATUS_IDLE)
            continue;
        fixed room = GetHRadius() + unit->GetHRadius();
        if (Abs(position.x - unit->position.x) + Abs(position.z - unit->position.z) >= room)
            continue;
        fixed x, z;
        s32 tries = 60;
        do {
            PVector3 way = ZERO;
            s32 dx = Utils_Random(-64, 64), dz = Utils_Random(-64, 64);
            way.x = IntToFix(dx);
            way.y = 0;
            way.z = IntToFix(dz);
            way.Normalize();
            x = position.x + FixMul(way.x, room - GetHRadius());
            z = position.z + FixMul(way.z, room - GetHRadius());
        } while (CEntity_IsCollidingWithTerrain(x, z, layer) && --tries);
        DoAction(ORDER_MOVE, -1, x, unit->position.y, z, layer, 0);
        return true;
    }
    return false;
}

void CUnit::EndSideStep()
{
    if (flags & FLAG_SIDE_STEP && saved_order > 0) {
        DoAction(saved_order, saved_target, saved_x, saved_y, saved_z, saved_layer, 0);
    } else {
        flags |= FLAG_ARRIVED;
        if (GetFaction() == g_PlayerFaction || !SolveOverlapping()) {
            if (order <= ORDER_MOVE)
                DoAction(ORDER_GUARD, -1, -1, -1, -1, -1, 0);
            else
                SetState(STATUS_IDLE);
        }
    }
    flags &= ~FLAG_SIDE_STEP;
}

// an area without a number forbids flying
bool CUnit_CheckWithinCollisionRegions(CUnit *unit, fixed x, fixed y, fixed z)
{
    for (s32 i = 0, at = 0; i < g_AreaCount; at += 18, i++)
        if (g_AreaRecords[at + 4] == -1)
            if (UtilEntity_IsUnitInTrigger(at, unit, x, y, z))
                return true;
    return false;
}

void CUnit::UpdateAirUnitTilt(PVector3 *before, PVector3 *now)
{
    PVector3 way;
    Vec16_16_Sub(&way, now, before);
    if (way == ZERO)
        return;
    way.Normalize();
    PVector3 flat = way;
    flat.y = 0;
    if (flat == ZERO)
        return;
    flat.Normalize();
    fixed left = FixDiv(PAcos(PVector3_Dot(&flat, &way)) * 360, IntToFix(1)) - bank;
    fixed step = left ? FixMul(FixDiv(left, Abs(left)), g_FrameDtSeconds) : 0;
    bank += step;
    CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(body, bank, IntToFix(1), 0, 0);
}

s32 CUnit::AirMove(fixed max_speed)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    PVector3 *at = &position;
    Waypoint *to = waypoint;
    fixed x = at->x, z = at->z;
    fixed to_x = to->x - x, to_z = to->z - z;
    fixed distance = Abs(to_x) + Abs(to_z);
    PVector3 before = *at;
    if (distance <= FixMul(FixMul(max_speed, g_FrameDtSeconds), 0x16a09)) {
        position.x = to->x;
        position.z = to->z;
        UpdateAirPosition(&position);
        UpdateAirUnitTilt(&before, &position);
        return 1;
    }
    fixed dx = FixMul(FixMul(direction.x, v_max), g_FrameDtSeconds);
    fixed dz = FixMul(FixMul(direction.z, v_max), g_FrameDtSeconds);
    fixed nx = position.x + dx, nz = position.z + dz;
    s32 cell = terrain->cell_size;
    if (CUnit_CheckWithinCollisionRegions(this, nx, position.y, nz))
        return 2;
    if (!CTerrainEOS_CheckWithinCollisionBoundary(terrain, FixToInt(FixDiv(nx, cell)), FixToInt(FixDiv(nz, cell)), 0, 0))
        return 2;
    position.x += dx;
    position.z += dz;
    UpdateAirPosition(&position);
    UpdateAirUnitTilt(&before, &position);
    return 0;
}

s32 CUnit::SetDestToWaypoint(s32 index)
{
    ReSolveCollision(false);
    if (index < 0) {
        body_yaw = body_yaw_start = body_yaw_target = 0;
        return 1;
    }
    if (path[index + 2] == 1) {
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        if (terrain->blocked[1][terrain->width * FixToInt(path[index + 1]) + FixToInt(path[index])] > 10)
            return 2;
    }
    waypoint->x = path[index];
    waypoint->z = path[index + 1];
    waypoint->layer = path[index + 2];
    dir_to_waypoint.x = waypoint->x - position.x;
    dir_to_waypoint.y = 0;
    dir_to_waypoint.z = waypoint->z - position.z;
    if (Vec_LengthSq(&dir_to_waypoint) > FIXED(0.1)) {
        dir_to_waypoint.Normalize2();
        TurnTowards3D(dir_to_waypoint.x, 0, dir_to_waypoint.z, true, false, true);
    }
    fixed dx = dir_to_waypoint.x, dz = dir_to_waypoint.z;
    min_x += dx;
    max_x += dx;
    min_z += dz;
    max_z += dz;
    fixed length = PVector3_Length(&dir_to_waypoint);
    if (length > 0)
        dir_to_waypoint /= length;
    else
        dir_to_waypoint = ZERO;
    return 0;
}

void CUnit::ApplyPromotionStats()
{
    damage = (s32)(GetBulletStat(bullet, 0) * (float)(100 + rank * rank_damage) / 100.0f);
    reload_ms = (s32)(Level_GetUnitStats(type, 5) * (float)(100 - rank * rank_reload) / 100.0f);
}

void CUnit::Init()
{
    s32 row = type * 45;
    layer = 0;
    max_hp = hp = g_UnitStats[row + 0];
    v_max = (fixed)(g_UnitStats[row + 1] * 0.1f * 65536.0f);
    start_speed = FixDiv(v_max, IntToFix(4));
    reveal_radius = FixMul(IntToFix(g_UnitStats[row + 2]), 0x11999);
    sight_sq = FixMul(IntToFix(g_UnitStats[row + 2]), IntToFix(g_UnitStats[row + 2]));
    leash_sq = FixMul(IntToFix(g_UnitStats[row + 3]), IntToFix(g_UnitStats[row + 3]));
    range_sq = FixMul(IntToFix(g_UnitStats[row + 4]), IntToFix(g_UnitStats[row + 4]));
    reload_ms = g_UnitStats[row + 5];
    armour = g_UnitStats[row + 7];
    bullet = g_UnitStats[row + 8];
    damage = g_UnitStats[row + 6];
    if (damage == -1)
        damage = GetBulletStat(bullet, 0);
    body_turn_updates = g_UnitStats[row + 33];
    turret_turn_updates = g_UnitStats[row + 34];
    accel_time = FixDiv(IntToFix(g_UnitStats[row + 35]), IntToFix(10));
    decel_time = FixDiv(IntToFix(g_UnitStats[row + 36]), IntToFix(10));
    pick_box[0] = (fixed)(g_UnitStats[row + 37] * 0.001f * 65536.0f);
    pick_box[1] = (fixed)(g_UnitStats[row + 38] * 0.001f * 65536.0f);
    pick_box[2] = (fixed)(g_UnitStats[row + 39] * 0.001f * 65536.0f);
    pick_box[3] = (fixed)(g_UnitStats[row + 40] * 0.001f * 65536.0f);
    inner_radius = (fixed)(g_UnitStats[row + 42] * 0.001f * 65536.0f);
    outer_radius = (fixed)(g_UnitStats[row + 43] * 0.001f * 65536.0f);
    xp = 0;
    xp_per_rank = g_UnitStats[row + 12];
    rank_damage = g_UnitStats[row + 13];
    rank_reload = g_UnitStats[row + 14];
    self_heal_hp = g_UnitStats[row + 15];
    self_heal_min_rank = g_UnitStats[row + 16];
    self_heal_idle_s = g_UnitStats[row + 17];
    stats22 = g_UnitStats[row + 22];
    stats_mask = g_UnitStats[row + 26];
    is_vehicle = g_UnitStats[row + 18] == 1;
    status_timer = 0;
    scan_counter = 0;
    idle_ms = 0;
    scan_gate = 0;
    reveal.y = 0;
    has_turret = false;
    selected = 0;
    reveal.x = IntToFix(-1000);
    reveal.z = IntToFix(-1000);
    fog_ms = -2000;
    flags &= ~FLAG_FIRE_ON_MOVE;
    SetVisible(false);
    v1e8 = 2;
    container = -1;
    Level_Group_Add(this, group);
    DropOnTerrain();
    if (IsAirUnit())
        position.y += IntToFix(Level_GetUnitStats(type, 41));
    fixed x = position.x, radius = inner_radius, z = position.z;
    max_z = z + radius;
    min_z = z - radius;
    max_x = x + radius;
    min_x = x - radius;
    switch (type) {
    case 1: case 3: case 33: case 34:
        has_turret = true;
        turret_octant = octant;
        v1e8 = 2;
        break;
    case 13:
        flags &= ~FLAG_FIRE_ON_MOVE;
        v1e8 = 2;
        has_turret = true;
        turret_octant = octant;
        break;
    case 11:
        flags &= ~FLAG_FIRE_ON_MOVE;
        alt_target = -1;
        v1e8 = 2;
        has_turret = true;
        turret_octant = octant;
        break;
    case 4: case 6: case 18: case 31:
        flags &= ~FLAG_FIRE_ON_MOVE;
        break;
    case 8:
        flags &= ~FLAG_FIRE_ON_MOVE;
    case 15: case 23: case 35:
        v1e8 = 2;
        break;
    case 14:
        flags &= ~FLAG_FIRE_ON_MOVE;
        alt_target = -1;
        v1e8 = 2;
        break;
    }
    path_request = -1;
    path_index = -1;
    vb61 = -1;
    init_flag = 0;
    was_attacked = false;
    shot_moving = false;
    last_shot = g_GameClock + 1 + reload_ms;
    alt_target = -1;
    suppressed = 0;
    resume_flag = -1;
    resume_order = -1;
    resume_target = -1;
    bonus_damage = 0;
    no_flinch = false;
    invulnerable = false;
    attack_move = false;
    PVector3 facing;
    CEntity_Get3DOrientation(this, &facing, octant);
    TurnTowards3D(facing.x, facing.y, facing.z, false, false, false);
    if (prop_angle) {
        PVector3 to = AXIS_Z;
        to.RotateY(prop_angle);
        direction = to;
        s32 angle = FixToInt(prop_angle);
        turret_angle = body_angle = angle;
        body->SetYRotate(IntToFix(angle));
        if (turret)
            turret->SetYRotate(IntToFix(turret_angle));
        body_yaw = body_yaw_start = body_yaw_target = IntToFix(angle);
        turret_yaw = turret_yaw_start = turret_yaw_target = IntToFix(turret_angle);
    }
    order = -1;
    Level_IncEntityNo(CLASS_UNIT, type, GetAllegiance(), GetGroup());
    if (GetAllegiance() == 0)
        g_PlayerUnitCount++;
    if (GetAllegiance() == 1)
        g_AiUnitCount++;
    UtilEntity_CheckTriggers(this, position.x, position.y, position.z);
}

void CUnit::ResetFOW()
{
    if (fog_chunk)
        fog_chunk->RemUnit(this);
    fog_chunk = 0;
    reveal.x = IntToFix(-1000);
    reveal.y = 0;
    reveal.z = IntToFix(-1000);
    fog_ms = -2000;
    flags &= ~FLAG_FOGGED;
}

void CUnit::Destructor()
{
    last_shot = 0;
    bank = 0;
    rank = 0;
    xp = 0;
    alt_target = -1;
    invulnerable = false;
    has_turret = false;
    stats_mask = 0;
    if (GetAllegiance() == 0)
        ClearFOW(reveal.x, reveal.z);
    g_CollisionManager->UnRegisterEnt(this);
    if (fog_chunk) {
        fog_chunk->RemUnit(this);
        fog_chunk = 0;
    }
    target = -1;
    engaged_target = -1;
    if (turret) {
        delete turret;
        turret = 0;
    }
    if (extra) {
        delete extra;
        extra = 0;
    }
    CSceneManager::GetInstance()->RemoveSceneNode(this);
    Squad_RemoveUnit(this);
}

void CUnit_ReceiveExperience(CUnit *unit, s32 victim_hp, s32 a, s32 victim_faction, s32 victim_kind, s32 victim_type, s32 victim_rank)
{
    if (victim_hp > 0)
        return;
    if (victim_kind == CLASS_UNIT) {
        unit->xp += Level_GetUnitStats(victim_type, 10) * (victim_rank + 1);
    } else if (victim_kind == CLASS_BUILDING) {
        unit->xp += GetBuildingStat(victim_faction, victim_type, 16);
    }
    if (unit->xp >= unit->xp_per_rank && unit->rank < 3) {
        unit->rank++;
        unit->xp = 0;
        unit->ApplyPromotionStats();
    }
}

void CUnit::Reset()
{
    death_sound = false;
    layer = 0;
    saved_order = -1;
    status = STATUS_IDLE;
    fog_chunk_index = 0;
    fog_chunk = 0;
    type = -1;
    SetAllegiance(0);
    octant = 0;
    was_attacked = false;
    vb61 = -1;
    hp = 0;
    max_hp = 0;
    (ConstVector &)dir_to_waypoint = ZERO_PLAIN;
    v_max = 0;
    flags &= ~FLAG_FIRE_ON_MOVE;
    pick_box[0] = 0;
    pick_box[1] = 0;
    pick_box[2] = 0;
    pick_box[3] = 0;
    wait_state = 0;
    has_turret = false;
    selected = 0;
    SetVisible(false);
    group = 0;
    v17c = -1;
    kind = CLASS_UNIT;
    v180 = -1;
    v184 = -1;
    PMemSet(v188, 0, sizeof v188);
    waypoint = (Waypoint *)new char[sizeof(Waypoint)];
    self_heal_idle_s = 1;
    xp_per_rank = 1;
    shot_moving = false;
    rank_damage = 0;
    rank_reload = 0;
    self_heal_hp = 0;
    target = -1;
    self_heal_min_rank = 0;
    order = 0;
    idle_ms = 0;
    path_request = -1;
    last_shot = 0;
    suppressed = 0;
    path_index = -1;
    container = -1;
    rank = 0;
    xp = 0;
    is_vehicle = false;
    stats22 = 0;
    alt_target = -1;
    bonus_damage = 0;
    no_flinch = false;
    invulnerable = false;
    stats_mask = 0;
    flags = 0;
    path_waypoint = -1;
    path_wait = 0;
    (ConstVector &)entry_position = ZERO_PLAIN;
}

bool CUnit::Render()
{
    if (!drawn)
        return false;
    return CEntity::Render();
}

void CUnit::DoDeath(s32 ms)
{
    status_timer -= ms;
    if (status_timer < 2500) {
        const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(body);
        position.y -= FixMul(box->max.y - box->min.y, FixDiv(IntToFix(ms), IntToFix(1250)));
    }
    if (status_timer <= 0)
        Level_DeleteEntity(slot);
}

void CUnit::DoClearGarrison()
{
    status_timer--;
    if (status_timer <= 0) {
        CEntity *into = Level_GetEntity(target);
        if (into && into->GetLife() > 0)
            into->GarrisonBld_Evacuate(false);
        DoAction(1, -1, -1, -1, -1, -1, 0);
    }
}

void CUnit::UpdateOrderScriptedPath()
{
    if (status == STATUS_PATH_WAIT)
        return;
    if (status == STATUS_MOVE) {
        CEntity *enemy = Scan();
        if (enemy) {
            if (DistanceSq(position, enemy->position) <= range_sq) {
                resume_order = ORDER_SCRIPT_PATH;
                resume_flag = 1;
                resume_target = target;
                target = enemy->slot;
                DoAction(1, resume_target, position.x, position.y, position.z, layer, 0);
            }
        }
    }
    if (--scan_counter <= 0) {
        scan_counter = 100;
        if (!(flags & FLAG_NO_AUTO_TARGET)) {
            if (target != -1 && DistanceSq(position, g_EntityPool[target]->position) <= sight_sq) {
            } else {
                CEntity *enemy = Scan();
                if (enemy)
                    target = enemy->slot;
            }
        }
    }
    if (status != STATUS_IDLE || path_index >= 0)
        return;
    if (path_wait > 0) {
        path_wait--;
        if (target != -1) {
            CEntity *enemy = Level_GetEntity(target);
            if (!enemy || enemy->GetLife() <= 0) {
                target = -1;
                scan_counter = 300;
                return;
            }
            if (status != STATUS_AIM && status != STATUS_FIRING && DistanceSq(position, enemy->position) <= range_sq) {
                SetState(STATUS_AIM);
                return;
            }
            if (type != 7)
                target = -1;
        } else if (--scan_counter <= 0) {
            scan_counter = 100;
            if (!(flags & FLAG_NO_AUTO_TARGET)) {
                if (target != -1 && DistanceSq(position, g_EntityPool[target]->position) <= sight_sq) {
                } else {
                    CEntity *enemy = Scan();
                    if (enemy)
                        target = enemy->slot;
                }
            }
        }
    } else {
        s32 at = UtilEntity_Get_WayPoint(path_waypoint);
        if (at >= 0) {
            if (g_Waypoints[at + 4] >= 0) {
                DoAction(8, g_Waypoints[at + 4], -1, -1, -1, -1, 0);
                return;
            }
            DoAction(1, -1, -1, -1, -1, -1, 0);
            if (GetFaction() != g_PlayerFaction)
                SolveOverlapping();
        } else {
            DoAction(1, -1, -1, -1, -1, -1, 0);
            if (GetFaction() != g_PlayerFaction)
                SolveOverlapping();
        }
    }
}

void CUnit::DoDeploy()
{
    Level_DeleteEntity(slot);
    CGarrison *base;
    if (g_RedAlert3->online == 1) {
        s32 to = FindGarrisonSlot(GetAllegiance());
        if (to == -1)
            return;
        base = (CGarrison *)g_EntityPool[to];
        g_EntitySlotInUse[to] = 1;
        base->EntityConstructor(11);
    } else {
        base = (CGarrison *)Level_SpawnEntity(11, true);
    }
    if (!base)
        return;
    base->SetPosition(position.x, 0, position.z);
    base->Init();
    base->SetFaction(GetFaction());
    switch (GetFaction()) {
    case 0:
        base->name = 168;
        break;
    case 1:
        base->name = 286;
        break;
    case 2:
        base->name = 428;
        break;
    }
    base->v180 = 2;
    base->v16c(GetAllegiance());
    base->v15c();
    CMeshKeyFrameAnimation_UpdateAnimTexData(base->body, GetColorScheme(), 1);
    base->placed_by_vehicle = true;
    base->Init2(false);
    Level_IncEntityNo(6, 14, GetAllegiance(), 0);
}

void CUnit::ChangeAllegiance()
{
    CMeshKeyFrameAnimation_UpdateAnimTexData(body, GetColorScheme(), 0);
}

// Not written yet. It has to stand here: the compiler jumps to a function (instead of calling it) only if it is
// further up in the same file.
static inline void SetVector(PVector3 &v, fixed x, fixed y, fixed z) { v.x = x; v.y = y; v.z = z; }

bool CUnit::ComputeBulletPosition(PVector3 *at, s32 barrel)
{
    *at = position;
    if (has_turret) {
        if (barrel >= turret->mesh->muzzles)
            return false;
        PVector3 ***points = CMeshKeyFrame_GetHooksForFrame(turret->mesh, turret->frame);
        s32 anim = Level_GetUnitAnimStats(type, 0);
        if (anim != -1)
            g_UnitMeshSlots[anim]->v14();
        PVector3 offset;
        if (points) {
            PVector3 *from = points[barrel][0];
            SetVector(offset, from->x, from->y, from->z);
        } else {
            offset.x = 0;
            offset.z = offset.y = 0;
        }
        offset.RotateY(IntToFix(turret_angle));
        at->x = turret->mesh->muzzle_x + offset.x;
        at->y = turret->mesh->muzzle_y + offset.y;
        at->z = turret->mesh->muzzle_z + offset.z;
        at->x += position.x;
        at->y += position.y;
        at->z += position.z;
    }
    return true;
}

void CUnit::ComputeAirCinematic(fixed x0, fixed z0, fixed x1, fixed z1, fixed x2, fixed z2)
{
    fixed height = IntToFix(Level_GetUnitStats(type, 41));
    climb[0].x = x0;
    climb[0].y = 0;
    climb[0].z = z0;
    climb[0].y = height + CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &climb[0], 1);
    climb[1].x = x1;
    climb[1].y = 0;
    climb[1].z = z1;
    climb[1].y = height + CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &climb[1], 1);
    climb[2].x = x2;
    climb[2].y = 0;
    climb[2].z = z2;
    climb[2].y = height + CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &climb[2], 1);
    path_time = 0;
    s64 dx = x2 - x0, dz = z2 - z0, dy = climb[2].y - climb[0].y;
    path_distance = PFSqrt((dx * dx >> 16) + (dy * dy >> 16) + (dz * dz >> 16));
}

void CUnit::RequestPath(s32 x, s32 y, s32 z, s32 to_layer)
{
    move_requested = false;
    if (g_MultiplayerFlag == 2 && !IsAirUnit()) {
        g_RedAlert3->GetOpponent()->WriteRequestPathQuerry(NetPacker_EncapsulateRequestPathQuerry(slot, x, y, z, to_layer));
        SetState(STATUS_PATH_WAIT);
        return;
    }
    if (IsAirUnit()) {
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        s32 cell = terrain->cell_size;
        if (!CTerrainEOS_CheckWithinCollisionBoundary(terrain, FixToInt(FixDiv(x, cell)), FixToInt(FixDiv(z, cell)), 0, 0))
            return;
        float t = 1;
        for (s32 i = 1; i < 14; i++) {
            t -= 1 / 13.0f;
            fixed part = (fixed)(t * 65536.0f);
            path[i * 3] = position.x + FixMul(part, x - position.x);
            path[i * 3 + 1] = position.z + FixMul(part, z - position.z);
            path[i * 3 + 2] = layer;
        }
        path_index = 14 * 3;
        path[path_index] = position.x;
        path[path_index + 1] = position.z;
        path[path_index + 2] = layer;
        path[0] = x;
        path[1] = z;
        path[2] = to_layer;
        path_index -= 2 * 3;
        ComputeAirCinematic(path[path_index + 6], path[path_index + 7], path[path_index + 3], path[path_index + 4], path[path_index], path[path_index + 1]);
        move_start.x = path[0];
        move_start.y = 0;
        move_start.z = path[1];
        move_start.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &move_start, path[2]);
        SetDestToWaypoint(path_index);
        SetState(STATUS_MOVE);
        faced_index = -1;
        return;
    }
    path_index = faced_index = -1;
    if (path_request != -1)
        path_request = Pathfinder_UpdatePathData(path_request, position.x, position.z, layer, x, z, to_layer);
    else
        path_request = Pathfinder_RequestPath(position.x, position.z, layer, x, z, to_layer);
    if (path_request == -1) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    SetState(STATUS_PATH_WAIT);
}

static inline bool IsEngineer(const CUnit *unit) { return unit->type == 6; }

void CUnit::Unit_AI_Demolish()
{
    CEntity *building = Level_GetEntity(target);
    if (!building) {
        target = -1;
        if (status == STATUS_IDLE)
            DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    if (!IsEngineer(this))
        return;
    s64 dx = position.x - building->position.x, dz = position.z - building->position.z;
    if ((dx * dx + dz * dz) >> 16 <= range_sq >> 1) {
        if (status != STATUS_SPECIAL_ACTION)
            SetState(STATUS_SPECIAL_ACTION);
    } else if (status == STATUS_IDLE) {
        RequestPath(building->position.x, 0, building->position.z, building->layer);
    }
}

void CUnit::UpdateOrderAttack()
{
    if (g_RedAlert3->online != 1 && status == STATUS_MOVE && GetAllegiance() == 1) {
        CEntity *enemy = Scan();
        if (enemy) {
            if (DistanceSq(position, enemy->position) <= range_sq) {
                if (resume_order != ORDER_MOVE) {
                    resume_flag = 1;
                    resume_order = ORDER_ATTACK;
                    resume_target = target;
                }
                target = enemy->slot;
            }
        }
    }
    if (target == -1) {
        if (g_RedAlert3->online != 1 && resume_order == ORDER_MOVE && order != ORDER_DIE) {
            order = ORDER_MOVE;
            status = STATUS_IDLE;
            RequestPath(path[0], 0, path[1], path[2]);
            return;
        }
        if (status != STATUS_IDLE)
            return;
        if (GetFaction() != g_PlayerFaction) {
            if (SolveOverlapping())
                return;
        }
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    CEntity *enemy = Level_GetEntity(target);
    if (!enemy || enemy->GetLife() <= 0) {
        target = -1;
        EndSideStep();
        return;
    }
    if (status != STATUS_AIM && status != STATUS_FIRING && DistanceSq(position, enemy->position) <= range_sq && !(type == 4 || type == 18) && !(type == 31) && !(type == 6 && enemy->kind == 6)) {
        SetState(STATUS_AIM);
        return;
    }
    if (status == STATUS_IDLE) {
        if (((type == 4 || type == 18 || type == 31) && (enemy->kind == 6 || enemy->kind == 9)) ||
            (type == 6 && enemy->kind == 6 && !(enemy->flags & FLAG_UNTARGETABLE))) {
            const PAABB3 *box = enemy->body ? CMeshKeyFrameAnimation_GetCollisionBox(enemy->body) : 0;
            PVector3 at = enemy->position;
            fixed min_x = box->min.x, min_z = box->min.z, max_x = box->max.x, max_z = box->max.z;
            s32 x = FixToInt(position.x), z = FixToInt(position.z);
            if (InRange(x, FixToInt(at.x + min_x) - 1, FixToInt(at.x + max_x) + 1) &&
                InRange(z, FixToInt(at.z + min_z) - 1, FixToInt(at.z + max_z) + 1))
                SetState(STATUS_AIM);
        } else {
            RequestPath(enemy->position.x, 0, enemy->position.z, enemy->layer);
        }
    } else if (status == STATUS_MOVE) {
        fixed ex = enemy->position.x, ez = enemy->position.z;
        fixed dx = position.x - ex, dz = position.z - ez;
        if (((s64)dx * dx + (s64)dz * dz) >> 16 >= sight_sq)
            return;
        fixed gx = waypoint->x - ex, gz = waypoint->z - ez;
        if (path_index >= 0) {
            gx = path[path_index % 3] - ex;
            gz = path[path_index % 3 + 1] - ez;
        }
        if (((s64)gx * gx + (s64)gz * gz) >> 16 > sight_sq)
            EndSideStep();
    }
}

void CUnit::UpdateOrderMove()
{
    if (status == STATUS_PATH_WAIT)
        return;
    if (status == STATUS_IDLE) {
        if (path_index < 0) {
            EndSideStep();
            return;
        }
        RequestPath(path[0], 0, path[1], path[2]);
        return;
    }
    if (g_RedAlert3->online != 1 && status == STATUS_MOVE && GetAllegiance() == 1 && !(flags & FLAG_NO_AUTO_TARGET)) {
        CEntity *enemy = Scan();
        if (enemy) {
            fixed reach = sight_sq;
            if (type == 24)
                reach = range_sq;
            if (DistanceSq(position, enemy->position) <= reach) {
                resume_order = ORDER_MOVE;
                resume_flag = 1;
                resume_target = target;
                target = enemy->slot;
                DoAction(ORDER_ATTACK, target, enemy->position.x, enemy->position.y, enemy->position.z, layer, 0);
                return;
            }
        }
    }
    if (flags & FLAG_FIRE_ON_MOVE && suppressed == 0) {
        if (--scan_counter <= 0) {
            fixed sight = sight_sq;
            scan_counter = 100;
            if (!(flags & FLAG_NO_AUTO_TARGET)) {
                if (target != -1 && DistanceSq(position, g_EntityPool[target]->position) <= sight)
                    return;
                CEntity *enemy = Scan();
                if (enemy && target != enemy->slot)
                    target = enemy->slot;
            }
        }
    }
}

void CUnit::Unit_AI_Guard()
{
    if (target != -1) {
        if (status == STATUS_MOVE) {
            fixed gx = position.x - waypoint->guard_x, gz = position.z - waypoint->guard_z;
            if (((s64)gx * gx + (s64)gz * gz) >> 16 > leash_sq) {
                target = -1;
                scan_counter = 500;
                SetState(STATUS_IDLE);
                return;
            }
        }
        CEntity *enemy = Level_GetEntity(target);
        if (!enemy || enemy->GetLife() <= 0 || !CEntity_CanAttack(this, enemy, this)) {
            target = -1;
            SetState(STATUS_IDLE);
            scan_counter = 300;
            return;
        }
        fixed reach = range_sq;
        if (container >= 0)
            reach = FixMul(reach, FIXED(1.25));
        if (status != STATUS_AIM && status != STATUS_FIRING && DistanceSq(position, enemy->position) <= reach) {
            SetState(STATUS_IDLE);
            SetState(STATUS_AIM);
        } else if (status == STATUS_IDLE && container < 0) {
            RequestPath(enemy->position.x, enemy->position.y, enemy->position.z, enemy->layer);
        }
    } else {
        if (status == STATUS_IDLE) {
            fixed gx = position.x - waypoint->guard_x, gz = position.z - waypoint->guard_z;
            if ((((s64)gx * gx + (s64)gz * gz) >> 16 <= leash_sq >> 1 || scan_counter > 200) && !IsAirUnit() &&
                GetAllegiance() == 0 && type != 6 && type != 5 && type != 28) {
                s32 friend_slot = FindAssist();
                if (friend_slot != -1) {
                    fixed reach = GetHRadius() + g_EntityPool[friend_slot]->GetHRadius();
                    fixed side_x = FixMul(IntToFix(Utils_Random(0, 1) * 2 - 1), reach);
                    fixed side_z = FixMul(IntToFix(Utils_Random(0, 1) * 2 - 1), reach);
                    CEntity *other = g_EntityPool[friend_slot];
                    RequestPath(other->position.x + side_x, 0, other->position.z + side_z, other->layer);
                }
            }
        }
    }
    if (--scan_counter <= 0) {
        scan_counter = 100;
        if (!(flags & FLAG_NO_AUTO_TARGET)) {
            fixed sight = sight_sq, reach = range_sq;
            if (container >= 0) {
                sight = FixMul(sight, FIXED(1.25));
                reach = FixMul(reach, FIXED(1.25));
            }
            if (target != -1 && DistanceSq(position, g_EntityPool[target]->position) <= sight_sq)
                return;
            CEntity *enemy = CEntity_FindTarget(this, GetAllegiance(), sight, reach, type, 0);
            if (enemy)
                target = enemy->slot;
        }
    }
}

void CUnit::DoAction_Patrol(s32 id)
{
    if (hp <= 0)
        return;
    scan_counter = 0;
    s32 at = UtilEntity_Get_WayPoint(id);
    path_waypoint = id;
    if (at < 0) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    if (type == 7 && target != -1) {
        CEntity *enemy = g_EntityPool[target];
        DoAction(2, -1, enemy->position.x, enemy->position.y, enemy->position.z, enemy->layer, 0);
        return;
    }
    path_wait = g_Waypoints[at + 5];
    RequestPath(g_Waypoints[at + 1], 0, g_Waypoints[at + 2], g_Waypoints[at + 3]);
}

void CUnit::DoAction_Demolish(s32 id)
{
    if (hp <= 0)
        return;
    CEntity *building = Level_GetEntity(id);
    if (!building) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    if (!CEntity_CanAttack(this, building, this)) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    target = id;
    if (type != 6)
        return;
    s64 dx = position.x - building->position.x, dz = position.z - building->position.z;
    if ((dx * dx + dz * dz) >> 16 <= range_sq >> 1) {
        if (status != STATUS_SPECIAL_ACTION)
            SetState(STATUS_SPECIAL_ACTION);
        return;
    }
    RequestPath(building->position.x, building->position.y, building->position.z, building->layer);
    flags &= ~FLAG_FIRE_ON_MOVE;
}

void CUnit::DoAction_Garrison(s32 id)
{
    if (hp <= 0)
        return;
    if (!(Level_GetUnitStats(type, 26) & 0x40))
        return;
    CEntity *garrison = Level_GetEntity(id);
    if (!garrison) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    target = id;
    RequestPath(garrison->position.x, garrison->position.y, garrison->position.z, garrison->layer);
    flags &= ~FLAG_FIRE_ON_MOVE;
}

s32 CUnit::GroundStep(s32 a)
{
    switch (wait_state) {
    case 1:
        if (wait_ms <= 0)
            ReSolveCollision(true);
        else if (wait_ms < 100)
            SetAnim(2);
        return 0;
    case 2:
        wait_state = 0;
        return 2;
    }
    if (wait_ms > 0 && wait_ms < 100)
        SetAnim(3);
    Waypoint *to = waypoint;
    fixed x = position.x, z = position.z;
    PVector3 left(to->x - x, 0, to->z - z);
    if (PVector3_Dot(&left, &dir_to_waypoint) <= 0) {
        position.x = to->x;
        position.z = to->z;
        layer = to->layer;
        DropOnTerrain();
        return 1;
    }
    fixed dx = FixMul(FixMul(dir_to_waypoint.x, speed), g_FrameDtSeconds);
    x += dx;
    fixed dz = FixMul(FixMul(dir_to_waypoint.z, speed), g_FrameDtSeconds);
    z += dz;
    if (layer == 1) {
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        if (terrain->blocked[layer][terrain->width * FixToInt(z) + FixToInt(x)] > 10)
            return 2;
    }
    position.x = x;
    position.z = z;
    DropOnTerrain();
    UpdateSpeedProfile(g_FrameDtSeconds, a, start_speed, Abs(dx) + Abs(dz));
    return 0;
}

void CUnit::DoAction_Goto(s32 to_target, s32 x, s32 y, s32 z, s32 to_layer)
{
    if (hp <= 0)
        return;
    scan_counter = 0;
    flags &= ~FLAG_ARRIVED;
    RequestPath(x, y, z, to_layer);
}

void CUnit::DoDemolish()
{
    CEntity *building = Level_GetEntity(target);
    if (!building)
        target = -1;
    if (body->EndedAnimation()) {
        if (building)
            CEntity_Demolish(building, this);
        SetState(STATUS_IDLE);
        DoAction(0, -1, -1, -1, -1, -1, 0);
    }
}

void CUnit::DoWaitForPath()
{
    if (g_MultiplayerFlag == 2)
        return;
    if (Pathfinder_GetPathStatus(path_request) != 3) {
        if (Pathfinder_GetPathStatus(path_request) != 2)
            return;
    }
    {
        s32 index = Pathfinder_CopyOutPath(path_request, path, 600);
        path_request = -1;
        path_index = index;
        ComputeCinematic(index);
        if (path_index >= 0) {
            if (SetDestToWaypoint(path_index) != 2) {
                move_start.x = path[0];
                move_start.y = 0;
                move_start.z = path[1];
                move_start.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &move_start, path[2]);
                SetState(STATUS_MOVE);
                faced_index = -1;
            } else {
                SetState(STATUS_IDLE);
            }
        } else {
            SetState(STATUS_IDLE);
        }
        if (g_MultiplayerFlag == 1)
            g_RedAlert3->GetOpponent()->WriteRequestPathResponse(NetPacker_EncapsulateRequestPathResponse(slot, path, path_index));
    }
}

void CUnit::SpawnAircraftDeathExplosion()
{
    switch (type) {
    case 16: case 17: case 19: case 20: case 22: case 26: case 36: case 37: case 38:
        g_ParticleEngine->AddParticleEffect(position, 0);
    }
}

void CUnit::UpdateDying(s32 ms)
{
    if (IsAirUnit()) {
        status_timer -= ms;
        CMeshKeyFrameAnimation_GetCollisionBox(body);
        fixed fall = FixDiv(FixMul(IntToFix(Level_GetUnitStats(type, 41)), IntToFix(ms)), IntToFix(600));
        position.y -= fall;
    }
    if ((body->EndedAnimation() && (!has_turret || turret->EndedAnimation()) && !IsAirUnit()) ||
        (IsAirUnit() && status_timer <= 0)) {
        if (GetAllegiance() == 0)
            g_StatisticsInts[7]++;
        else if (GetAllegiance() == 1)
            g_StatisticsInts[6]++;
        SetState(STATUS_CORPSE);
        SpawnAircraftDeathExplosion();
    }
}

void CUnit::Explode()
{
    switch (type) {
    case 1: case 3: case 11: case 15: case 21: case 23: case 33: case 34: case 35:
        g_ParticleEngine->AddParticleEffect(position, 0);
        break;
    }
}

CUnit::~CUnit()
{
    if (waypoint)
        delete[] (char *)waypoint;
    waypoint = 0;
    if (pairs) {
        delete pairs;
        pairs = 0;
    }
}

CUnit::CUnit(s32 a, s32 b) : CEntity(a, b), wait_state(0), wait_ms(-1), dir_to_waypoint(ZERO), min_x(0), max_x(0),
    min_z(0), max_z(0), pairs(0), bracket_stamp(0)
{
    waypoint = 0;
    PMemSet(path, 0, sizeof path);
    Reset();
    death_style = 0;
    faced_index = -1;
    engaged_target = -1;
    PMemSet(&path_time, 0, 0x54);
    accel_time = FIXED(0.4);
    decel_time = FIXED(1.8);
    bank = 0;
    PMemSet(&rally, 0, sizeof rally);
    last_sent = 0;
}

void CUnit::EnterGarrison(CEntity *into)
{
    container = into->slot;
    flags |= FLAG_INSIDE_CONTAINER | FLAG_FIRE_ON_MOVE;
    SetSelected(false);
    entry_position = position;
    position = into->position;
}

void CUnit::Load2(CStream *stream)
{
    s8 value = 0;
    selected = 0;
    SetVisible(false);
    stream->Read(&value, 1);
    type = value;
    stream->Read(&value, 1);
    SetAllegiance(value);
    stream->Read(&value, 1);
    octant = value;
    stream->Read(&value, 1);
    group = value;
    stream->Read(&value, 1);
    rank = value;
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        if (owner == 1)
            owner = 0;
        else if (owner == 0)
            owner = 1;
    }
}

void CUnit::ReSolveCollision(bool clear)
{
    if (!pairs)
        return;
    s32 n = pairs->getLength();
    for (s32 i = 0; i < n; i++) {
        (*pairs)[i]->Retry();
        if (clear)
            (*pairs)[i]->next_check = 0;
    }
}

void CUnit::RemColPair(cColPair *pair)
{
    if (!pairs)
        return;
    s32 i = 0;
    s32 n = pairs->getLength();
    while (i < n) {
        if ((*pairs)[i] == pair) {
            pairs->RemoveAt(i);
            i--;
            n--;
        }
        i++;
    }
}

void CUnit::UpdateFOW(s32 ms)
{
    fixed dx = reveal.x - position.x, dz = reveal.z - position.z;
    fog_ms -= ms;
    if (Abs(dx) > IntToFix(2) || Abs(dz) > IntToFix(2) || fog_ms < 0) {
        CTerrainEOS *old = fog_chunk;
        fog_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        if (old != fog_chunk) {
            if (fog_chunk)
                fog_chunk_index = fog_chunk->fog_colours.PushBackSpare(this);
            else
                fog_chunk_index = -1;
            if (old)
                old->RemUnit(this);
        }
        if (GetAllegiance() == 0) {
            if (reveal.x > IntToFix(-100))
                ClearFOW(reveal.x, reveal.z);
            SetFOW(position.x, position.z);
        } else {
            CheckFOW();
        }
        reveal = position;
        fog_ms = 2000;
    }
}

void CUnit::SetAnim(s32 column)
{
    if (flags & FLAG_KEEP_ANIMATION)
        return;
    s32 anim = Level_GetUnitAnimStats(type, column);
    if (anim != -1) {
        s32 texture = GetColorScheme();
        Instance_SetMesh(body, anim, texture, -1);
        if (has_turret)
            Instance_SetMesh(turret, anim + 1, texture, -1);
    }
    if ((column == 4 && !IsAirUnit()) || column == 5) {
        if (has_turret)
            turret->PlayOnce();
        body->PlayOnce();
    } else {
        if (has_turret)
            turret->Loop();
        body->Loop();
    }
}

s32 CUnit::MoveOnWaypoints(fixed max_speed)
{
    s32 result, step;
    if (IsAirUnit()) {
        result = AirMove(max_speed);
        step = 6;
    } else {
        result = GroundStep(max_speed);
        step = 3;
    }
    if (result == 2)
        return 2;
    if (result == 1) {
        path_index -= step;
        if (path_index < 0)
            return 1;
        SetWPReached(true);
        if (IsAirUnit())
            ComputeAirCinematic(path[path_index + 6], path[path_index + 7], path[path_index + 3], path[path_index + 4],
                path[path_index], path[path_index + 1]);
        if (SetDestToWaypoint(path_index) == 2 && !IsAirUnit())
            return 2;
    }
    return 0;
}

void CUnit::Init2(bool with_reveal)
{
    SetFactionByType();
    switch (type) {
    case 1: case 3: case 11: case 13: case 33: case 34:
        turret = new CMeshKeyFrameAnimation;
        break;
    }
    SetAnim(2);
    if (!with_reveal)
        DoAction(0, -1, -1, -1, -1, -1, 0);
    else
        reveal.x = position.x + IntToFix(10);
    CSceneManager::GetInstance()->RegisterSceneNode(this);
    UpdateFOW(0);
    g_CollisionManager->RegisterEnt(this);
}

void CUnit::Init2M()
{
    SetFactionByType();
    switch (type) {
    case 1: case 3: case 11: case 13: case 33: case 34:
        turret = new CMeshKeyFrameAnimation;
        break;
    }
    SetAnim(2);
    CSceneManager::GetInstance()->RegisterSceneNode(this);
    UpdateFOW(0);
    g_CollisionManager->RegisterEnt(this);
}

void CUnit::DoStay()
{
    switch (type) {
    case 5: case 28:
        if (!(flags & FLAG_KEEP_ANIMATION)) {
            scan_gate++;
            if (scan_gate > 0)
                scan_gate = 0;
        }
        break;
    }
    if (suppressed != 0)
        return;
    status_timer++;
    if (status_timer == 50) {
        SetAnim(1);
    } else if (status_timer > 50 && body->EndedAnimation()) {
        PRand random(PGetTime());
        status_timer -= (random() + 100) % 201;
        SetAnim(2);
    }
}

void CUnit::RefreshCrawlingAnim()
{
    if (status == STATUS_IDLE)
        SetAnim(2);
    else if (status == STATUS_MOVE)
        SetAnim(3);
}

void CUnit::DoAction_Attack(s32 id, s32 x, s32 y, s32 z, s32 to_layer)
{
    if (hp <= 0)
        return;
    CEntity *enemy = Level_GetEntity(id);
    Event_unit_atack(this, enemy);
    if (!enemy) {
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    if (!CEntity_CanAttack(this, enemy, this)) {
        if (enemy->kind != 5)
            DoAction(2, -1, x, y, z, to_layer, 0);
        return;
    }
    target = enemy->slot;
    fixed ex = enemy->position.x, ez = enemy->position.z;
    fixed dx = position.x - ex, dz = position.z - ez;
    if (((s64)dx * dx + (s64)dz * dz) >> 16 <= range_sq && !(type == 4 || type == 18) && !(type == 31) && !(type == 6 && enemy->kind == 6)) {
        SetState(2);
        return;
    }
    if (x == -1 && z == -1) {
        x = enemy->position.x;
        y = 0;
        z = enemy->position.z;
    }
    RequestPath(x, y, z, to_layer);
}

void CUnit::DoAction(s32 to, s32 id, s32 x, s32 y, s32 z, s32 to_layer, u8 silent)
{
    if (order == ORDER_DIE)
        return;
    if (to == ORDER_ATTACK && id != -1) {
        CEntity *enemy = Level_GetEntity(id);
        if (!enemy) {
            to = ORDER_MOVE;
            id = -1;
        } else if (!(type == 4 || type == 18) && !(type == 31)) {
            u32 hidden = enemy->flags & FLAG_UNTARGETABLE;
            if (hidden) {
                to = ORDER_MOVE;
                id = -1;
            }
        }
    }
    order = to;
    if (((flags >> 18 ^ 1) & 1) && to != ORDER_GUARD) {
        saved_order = to;
        saved_target = id;
        saved_x = x;
        saved_y = y;
        saved_z = z;
        saved_layer = to_layer;
    }
    attack_move = false;
    PVector3 none(0, 0, 0);
    PMemCopy(&rally, &none, sizeof rally);
    switch (to) {
    case ORDER_MOVE:
        DoAction_Goto(id, x, y, z, to_layer);
        PlayMoveStartSound();
        break;
    case ORDER_ATTACK:
        DoAction_Attack(id, x, y, z, to_layer);
        break;
    case ORDER_ENTER_GARRISON:
        DoAction_Garrison(id);
        break;
    case ORDER_DIE:
        target = -1;
        SetState(STATUS_DYING);
        break;
    case ORDER_SPECIAL_ON_BUILDING:
        DoAction_Demolish(id);
        break;
    case ORDER_SET_TARGET:
        if (hp > 0)
            target = id;
        break;
    case ORDER_SCRIPT_PATH:
        DoAction_Patrol(id);
        break;
    case ORDER_ATTACK_MOVE:
        attack_move = true;
        DoAction_Goto(id, x, y, z, to_layer);
        break;
    default:
        order = ORDER_GUARD;
        DoAction_Guard();
        break;
    }
    if (g_MultiplayerFlag != 0 && !silent)
        g_RedAlert3->GetOpponent()->WriteUnitAction(NetPacker_EncapsulateActionPacket(slot, to, id, x, y, z, to_layer));
}

static inline bool IsInFOW(const CEntity *entity) { return (entity->flags & FLAG_FOGGED) != 0; }

bool CUnit::RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit)
{
    if (!(mask & 2))
        return false;
    if (flags & FLAG_INSIDE_CONTAINER)
        return false;
    if (mask & 1 && (flags & FLAG_HIDDEN || (IsInFOW(this) && g_SelectionManager->fog)))
        return false;
    if (!(status != STATUS_DYING && status != STATUS_CORPSE))
        return false;
    PVector3 at;
    PVector3 start = from - position;
    PVector3 way;
    PMatrix3D turned = body->matrix;
    turned.Transpose3x3();
    turned.TransformPoint(&start);
    turned.TransformPointAffine(&way, direction);
    PAABB3 box;
    if (mask & 16) {
        box = *CMeshKeyFrameAnimation_GetCollisionBox(body);
        box.min.x -= pick_box[1];
        box.min.y -= pick_box[3];
        box.min.z -= pick_box[1];
        box.max.x += pick_box[0];
        box.max.y += pick_box[2];
        box.max.z += pick_box[0];
        if (!RayAABB(start, way + start, box, &at))
            return false;
    } else {
        box = *(body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0);
        if (!RayAABB(start, way + start, box, &at))
            return false;
    }
    PVector3 reach = at - start;
    PMatrix3D back = body->matrix;
    PVector3 world;
    back.TransformPointAffine(&world, at);
    hit->at = world + position;
    hit->layer = layer;
    hit->distance = reach.LengthSafe();
    hit->entity = this;
    hit->hit = 1;
    return true;
}

void CUnit::Unit_AI_Garrisson()
{
    if (g_RedAlert3->online == 1 && owner != 0)
        return;
    if (target == -1) {
        if (status != STATUS_IDLE)
            return;
        if (GetFaction() != g_PlayerFaction) {
            if (SolveOverlapping())
                return;
        }
        DoAction(0, -1, -1, -1, -1, -1, 0);
        return;
    }
    CGarrison *garrison = (CGarrison *)Level_GetEntity(target);
    if (!garrison || (garrison->GetLife() <= 0 && garrison->kind != 11)) {
        target = -1;
        SetState(STATUS_IDLE);
        return;
    }
    const PAABB3 *box = garrison->body ? CMeshKeyFrameAnimation_GetCollisionBox(garrison->body) : 0;
    PVector3 at = garrison->position;
    fixed min_z = box->min.z, min_x = box->min.x, max_z = box->max.z, max_x = box->max.x, at_z = at.z;
    s32 x = FixToInt(position.x), z = FixToInt(position.z);
    if (InRange(x, FixToInt(at.x + min_x) - 1, FixToInt(at.x + max_x) + 1) &&
        InRange(z, FixToInt(at_z + min_z) - 1, FixToInt(at_z + max_z) + 1)) {
        if (garrison->Garrison(slot)) {
            if (g_RedAlert3->online == 1)
                g_RedAlert3->GetOpponent()->WriteGarrisonBuildingAddUnit(NetPacker_EncapsulatePacketGarrisonBuildingAddUnit(garrison->slot, slot));
        } else {
            DoAction(0, -1, -1, -1, -1, -1, 0);
        }
    }
}

void CUnit::DoLaunchBullets()
{
    if (target == -1)
        return;
    if (shot_moving) {
        fixed x = position.x, y = position.y, z = position.z;
        fixed at_speed = v_max;
        if (suppressed > 0)
            at_speed = at_speed * 30 / 100;
        s32 result = MoveOnWaypoints(at_speed);
        if (result) {
            if (result == 2)
                EndSideStep();
            shot_moving = false;
        }
        UtilEntity_CheckTriggers(this, x, y, z);
    }
    PVector3 muzzle = ZERO;
    if (type == 3) {
        u64 since = g_GameClock - last_shot;
        if (since < 100) {
            last_shot -= 100;
            ComputeBulletPosition(&muzzle, 1);
            CEntity_FireBullet(this, GetAllegiance(), bullet, damage, target, muzzle, 0);
            PlayFireSound(0);
            return;
        }
        if (since < 600)
            return;
        ComputeBulletPosition(&muzzle, 0);
        CEntity_FireBullet(this, GetAllegiance(), bullet, damage, target, muzzle, 0);
        PlayFireSound(0);
    } else if (type == 11) {
        ComputeBulletPosition(&muzzle, 0);
        s32 at = target;
        if (alt_target >= 0)
            at = alt_target;
        PlayFireSound(0);
        CEntity_FireBullet(this, GetAllegiance(), bullet, damage + bonus_damage, at, muzzle, 0);
        bonus_damage = 0;
        alt_target = -1;
    } else {
        s32 from_window = 0;
        if (container >= 0) {
            CGarrison *garrison = (CGarrison *)Level_GetEntity(container);
            PVector3 at = garrison->position;
            s32 count = garrison->window_count;
            s32 near = count > 4 ? 5 : count;
            if (near == 0) {
                muzzle = at;
                muzzle.y += FIXED(1.5);
            } else if (near == 1) {
                muzzle = garrison->windows[0];
            } else if (near > 1) {
                CEntity *enemy = g_EntityPool[target];
                if (!enemy)
                    return;
                PVector3 to = enemy->position;
                fixed *distance = new fixed[count];
                for (s32 i = 0; i < count; i++) {
                    PVector3 window = garrison->windows[i];
                    fixed dx = window.x - to.x, dz = window.z - to.z;
                    distance[i] = FixMul(dx, dx) + FixMul(dz, dz);
                }
                PVector3 nearest[5];
                s32 best = -1;
                for (s32 n = 0; n < near; n++) {
                    fixed least = 0x7fffffff;
                    for (s32 i = 0; i < count; i++)
                        if (distance[i] < least) {
                            least = distance[i];
                            best = i;
                        }
                    nearest[n] = garrison->windows[best];
                    distance[best] = 0x7fffffff;
                }
                muzzle = nearest[Utils_Random(0, near - 1)];
                delete[] distance;
            }
            from_window = 1;
        } else {
            ComputeBulletPosition(&muzzle, 0);
        }
        PlayFireSound(CEntity_FireBullet(this, GetAllegiance(), bullet, damage + bonus_damage, target, muzzle, from_window));
    }
    goto done;
move:
    SetState(STATUS_MOVE);
    return;
aim:
    SetState(STATUS_AIM);
    return;
done:
    if (shot_moving)
        goto move;
    goto aim;
}

void CUnit::SetState(s32 to)
{
    if (status == to)
        return;
    if (status == STATUS_DYING && to != STATUS_CORPSE)
        return;
    if (status == STATUS_CORPSE)
        return;
    switch (status) {
    case STATUS_MOVE:
        if (to == STATUS_IDLE && attack_move == 1)
            to = STATUS_VANISH;
        break;
    }
    switch (to) {
    case STATUS_IDLE:
    case STATUS_PATH_WAIT: {
        SetAnim(2);
        PRand random(PGetTime());
        status_timer -= (random() + 100) % 201;
        break;
    }
    case STATUS_MOVE:
        SetAnim(3);
    case STATUS_AIM:
        scan_gate = 0;
        break;
    case STATUS_DYING:
        if (!death_sound) {
            PlayDeathSound();
            if (!IsAirUnit())
                SetAnim(5);
        }
        scan_gate = 0;
        status_timer = 600;
        if (!death_sound)
            Explode();
        break;
    case STATUS_CORPSE:
        if (IsAirUnit()) {
            DoAreaDamage();
            SetAnim(5);
        }
        UtilEntity_CheckTriggers(this, position.x, position.y, position.z);
        status_timer = 5000;
        Level_DecEntityNo(5, type, GetAllegiance(), GetGroup());
        if (GetAllegiance() == 0)
            g_PlayerUnitCount--;
        if (GetAllegiance() == 1)
            g_AiUnitCount--;
        break;
    case STATUS_SPECIAL_ACTION:
        scan_gate = 0;
        if (type == 6)
            SetAnim(9);
        break;
    case STATUS_REMOVED:
        flags |= FLAG_HIDDEN;
        status_timer = 20;
        break;
    case STATUS_VANISH:
        deploy_unit();
        SetAnim(6);
        if (GetAllegiance() == 0)
            g_PlayerUnitCount--;
        if (GetAllegiance() == 1)
            g_AiUnitCount--;
        UtilEntity_CheckTriggers(this, position.x, position.y, position.z);
        status_timer = Level_GetUnitStats(type, 9);
        Level_DecEntityNo(5, type, GetAllegiance(), GetGroup());
        break;
    }
    status = to;
}

void CUnit::Fire(bool moving)
{
    if (g_GameClock - last_shot > reload_ms) {
        last_shot = g_GameClock;
        if (container >= 0)
            last_shot += Utils_Random(0, 100);
        s32 column;
        switch (type) {
        case 4: case 18: case 31: {
            CBuilding *building = (CBuilding *)Level_GetEntity(target);
            if (!building)
                return;
            switch (building->kind) {
            case 6:
                if (GetAllegiance() != building->GetAllegiance()) {
                    if (GetAllegiance() == 0 && building->GetAllegiance() != 0)
                        Event_building_capture(building);
                    building->ChangeAllegiance(GetAllegiance());
                    building->DoStay();
                    if (g_RedAlert3->online == 1)
                        g_RedAlert3->GetOpponent()->SendCapture(BuildMsg_CaptureBuilding(slot, building->slot, GetAllegiance() == 0));
                    Squad_RemoveUnit(this);
                    Level_DeleteEntity(slot);
                    if (GetAllegiance() == 0)
                        g_PlayerUnitCount--;
                    if (GetAllegiance() == 1)
                        g_AiUnitCount--;
                } else {
                    DoAction(0, -1, -1, -1, -1, -1, 0);
                }
                return;
            case 9:
                building->v164();
                Level_DeleteEntity(slot);
                return;
            }
            return;
        }
        case 6:
            if (Level_GetEntity(target)->kind == 6) {
                order = ORDER_SPECIAL_ON_BUILDING;
                DoAction_Demolish(target);
                return;
            }
            moving = false;
            if (flags & FLAG_FIRE_ON_MOVE && suppressed > 0)
                column = 8;
            else
                column = 4;
            break;
        case 0: case 5: case 7: case 9: case 10: case 12: case 24: case 25: case 27: case 28: case 29: case 30:
            if (flags & FLAG_FIRE_ON_MOVE && suppressed > 0)
                column = 8;
            else
                column = 4;
            break;
        default:
            column = 4;
            break;
        }
        idle_ms = 0;
        shot_moving = moving;
        SetAnim(column);
        SetState(STATUS_FIRING);
    } else {
        alt_target = -1;
    }
}

void CUnit::DoFire()
{
    if (Abs(body_yaw_target - body_yaw) > IntToFix(2))
        return;
    if (has_turret) {
        if (Abs(turret_yaw_target - turret_yaw) > IntToFix(2))
            return;
    }
    CEntity *enemy = Level_GetEntity(target);
    if (!enemy || enemy->GetLife() <= 0) {
        target = -1;
        EndSideStep();
        return;
    }
    fixed dx = enemy->position.x - position.x, dz = enemy->position.z - position.z;
    fixed reach = range_sq;
    if (container >= 0)
        reach = FixMul(reach, FIXED(1.25));
    if (((s64)dx * dx + (s64)dz * dz) >> 16 > reach && !(type == 4 || type == 18) && !(type == 31) && !(type == 6 && enemy->kind == 6)) {
        SetState(STATUS_IDLE);
        return;
    }
    if (IsAirUnit() && !enemy->IsAirUnit()) {
    } else {
        if (!has_turret || Abs(turret_yaw_target - turret_yaw) <= IntToFix(2)) {
            if (Abs(body_yaw_target - body_yaw) > IntToFix(2))
                return;
        } else
            return;
        engaged_target = target;
        TurnTowards3D(dx, 0, dz, true, has_turret, !has_turret);
        if (has_turret) {
            if (turret_yaw != turret_yaw_target && Abs(turret_yaw - turret_yaw_target) > IntToFix(2)) {
                SetAnim(2);
                return;
            }
        } else if (Abs(body_yaw_target - body_yaw) > IntToFix(2)) {
            SetAnim(2);
            return;
        }
    }
    Fire(false);
}

void CUnit::DoMove()
{
    if (container >= 0)
        return;
    fixed x = position.x, y = position.y, z = position.z;
    if (Abs(body_yaw_target - body_yaw) <= IntToFix(2)) {
        fixed dx = waypoint->x - x, dz = waypoint->z - z;
        fixed step = FixMul(FixMul(v_max, g_FrameDtSeconds), 0x16a09);
        fixed away = Abs(dx) + Abs(dz);
        if (away > step && faced_index != path_index) {
            TurnTowards3D(dx, 0, dz, true, false, true);
            if (has_turret && target == -1)
                TurnTowards3D(path[0] - position.x, 0, path[1] - position.z, true, true, false);
            SetAnim(3);
            faced_index = path_index;
        }
        s32 result = MoveOnWaypoints(v_max);
        if (result) {
            if (result == 2) {
                EndSideStep();
                UtilEntity_CheckTriggers(this, x, y, z);
                return;
            }
            EndSideStep();
            faced_index = -1;
            UtilEntity_CheckTriggers(this, x, y, z);
            if (g_RedAlert3->online != 1)
                return;
            if (g_MultiplayerFlag == 1) {
                if (!move_requested)
                    SetAnim(1);
                return;
            }
            g_RedAlert3->GetOpponent()->SendMoveStep(NetPacker_EncapsulatePacketUnitReady(slot));
            return;
        }
    }
    if ((flags & FLAG_FIRE_ON_MOVE || IsAirUnit()) && target != -1) {
        CEntity *enemy = Level_GetEntity(target);
        if (enemy && enemy->GetLife() > 0) {
            fixed dx = enemy->position.x - position.x, dz = enemy->position.z - position.z;
            if (((s64)dx * dx + (s64)dz * dz) >> 16 <= range_sq) {
                if (!has_turret) {
                    if (IsAirUnit() && !enemy->IsAirUnit()) {
                        Fire(true);
                    } else {
if (body_yaw_target != body_yaw) {
 if (Abs(body_yaw_target - body_yaw) > IntToFix(2))
 return;
}
TurnTowards3D(dx, 0, dz, true, false, false);
if (Abs(body_yaw_target - body_yaw) <= IntToFix(2))
 Fire(true);
                    }
                } else {
                    engaged_target = target;
                    if (Abs(turret_yaw_target - turret_yaw) > IntToFix(2)) {
                        UtilEntity_CheckTriggers(this, x, y, z);
                        return;
                    }
                    TurnTowards3D(dx, 0, dz, true, true, false);
                    if (turret_yaw != turret_yaw_target && Abs(turret_yaw - turret_yaw_target) > IntToFix(2))
                        SetAnim(3);
                    else
                        Fire(true);
                }
            }
        }
    }
    UtilEntity_CheckTriggers(this, x, y, z);
}

void CUnit::Update(s32 ms)
{
    drawn = true;
    if (flags & FLAG_SKIP_UPDATE)
        return;
    if (stun_ms > 0 && hp > 0) {
        stun_ms -= ms;
        return;
    }
    if (GetAllegiance() == 0)
        g_PlayerUnitCount++;
    if (GetAllegiance() == 1)
        g_AiUnitCount++;
    if (flags & FLAG_SIDE_STEP && saved_target >= 0 && !Level_GetEntity(saved_target))
        flags &= ~FLAG_SIDE_STEP;
    if (status != STATUS_DYING && status != STATUS_CORPSE) {
        CSelectionManager *selection = g_SelectionManager;
        if (!selection->fog || !(flags & (FLAG_INSIDE_CONTAINER | FLAG_FOGGED | FLAG_HIDDEN)))
        {
            selection->pickable[selection->pickable_count].entity = this;
            selection->pickable_count++;
        }
    }
    UpdateFOW(ms);
    if (status == STATUS_IDLE || status == STATUS_PATH_WAIT) {
        idle_ms += ms;
        if (idle_ms > self_heal_idle_s * 1000)
            UpdateSelfHeal(ms);
        else
            self_heal_ms = 0;
        if (suppressed > 0 && !no_flinch) {
            if (--suppressed == 0)
                RefreshCrawlingAnim();
        }
    }
    switch (status) {
    case STATUS_IDLE:
        if (resume_order == ORDER_SCRIPT_PATH && resume_flag == 1 && order != ORDER_DIE) {
            path_wait = 0;
            order = ORDER_SCRIPT_PATH;
            path_index = -1;
            SetState(STATUS_MOVE);
            resume_order = -1;
            resume_flag = -1;
            resume_target = -1;
            break;
        }
        if (g_RedAlert3->online != 1) {
            if (resume_order == ORDER_MOVE && resume_flag == 1 && GetAllegiance() == 1 && order != ORDER_DIE) {
                order = ORDER_MOVE;
                target = resume_target;
                resume_order = -1;
                resume_flag = -1;
                resume_target = -1;
                SetState(STATUS_MOVE);
                scan_counter = 0;
                flags &= ~FLAG_ARRIVED;
                RequestPath(path[0], 0, path[1], path[2]);
                DoAction(ORDER_MOVE, target, path[0], 0, path[1], path[2], 255);
                break;
            }
            if (resume_order == ORDER_ATTACK && GetAllegiance() == 1 && order != ORDER_DIE) {
                order = ORDER_ATTACK;
                target = resume_target;
                CEntity *enemy = Level_GetEntity(target);
                resume_order = -1;
                resume_flag = -1;
                resume_target = -1;
                if (enemy)
                    DoAction(ORDER_ATTACK, target, enemy->position.x, enemy->position.y, enemy->position.z, layer, 255);
                break;
            }
        }
        DoStay();
        break;
    case STATUS_MOVE:
        if (wait_ms >= 0)
            wait_ms -= ms;
        DoMove();
        break;
    case STATUS_AIM:
        DoFire();
        break;
    case STATUS_DYING:
        UpdateDying(ms);
        break;
    case STATUS_CORPSE:
        DoDeath(ms);
        break;
    case STATUS_PATH_WAIT:
        DoWaitForPath();
        break;
    case STATUS_SPECIAL_ACTION:
        DoDemolish();
        break;
    case STATUS_FIRING:
        DoLaunchBullets();
        break;
    case STATUS_REMOVED:
        DoClearGarrison();
        break;
    case STATUS_VANISH:
        DoDeploy();
        break;
    }
    if (target != -1) {
        CEntity *enemy = g_EntityPool[target];
        if (enemy->status == STATUS_DYING)
            target = -1;
        if (enemy->kind == 6 && enemy->owner == GetAllegiance())
            target = -1;
    }
    switch (order) {
    case ORDER_GUARD:
        Unit_AI_Guard();
        break;
    case ORDER_MOVE:
        UpdateOrderMove();
        break;
    case ORDER_ATTACK:
        UpdateOrderAttack();
        break;
    case ORDER_ENTER_GARRISON:
        Unit_AI_Garrisson();
        break;
    case ORDER_SPECIAL_ON_BUILDING:
        Unit_AI_Demolish();
        break;
    case ORDER_SCRIPT_PATH:
        UpdateOrderScriptedPath();
        break;
    }
    CEntity::Update(ms);
    if (g_MultiplayerFlag == 1 && g_GameClock - last_sent > 999) {
        g_RedAlert3->GetOpponent()->WriteUnitUpdate(NetPacker_EncapsulatePacketUnitUpdate(slot, target, position.x, position.y, position.z, status, order, hp));
        last_sent = g_GameClock;
    }
    if (flags & (FLAG_INSIDE_CONTAINER | FLAG_HIDDEN))
        drawn = false;
    if (g_SelectionManager->fog && flags & FLAG_FOGGED) {
        drawn = false;
        return;
    }
    if (!drawn)
        return;
    CCamera *camera = CSceneManager::GetInstance()->camera;
    PAABB3 box = *CMeshKeyFrameAnimation_GetCollisionBox(body);
    box.Translate(position);
    if (IsAirUnit())
        {
            fixed z = position.z, x = position.x;
            PAABB3_Add(&box, x, position.y - IntToFix(Level_GetUnitStats(type, 41)), z);
        }
    if (!camera->TestAabb(box))
        SetVisible(false);
    if (drawn && status != STATUS_CORPSE && status != STATUS_DYING)
        g_SelectionManager->on_screen[g_SelectionManager->on_screen_count++] = this;
}

void CUnit::TakeDamage(s32 amount, s32 bullet_kind, s32 attacker, u8 remote)
{
    if (g_RedAlert3->online == 1) {
        if (g_MultiplayerFlag == 1)
            g_RedAlert3->GetOpponent()->WriteTakeDamage(NetPacker_EncapsulatePacketTakeDamage(slot, amount, bullet_kind, attacker));
        else if (!remote)
            return;
    }
    idle_ms = 0;
    scan_gate = 0;
    if (GetAllegiance() != 0)
        was_attacked = true;
    if (invulnerable)
        return;
    amount = FixToInt(g_DamageTable[bullet_kind][armour] * amount);
    s32 flinch = Level_GetUnitStats(type, 23);
    if (flinch != -1 && amount >= flinch && !no_flinch) {
        if (suppressed <= 0) {
            suppressed = 64;
            RefreshCrawlingAnim();
        }
        suppressed = 64;
    }
    if (bullet_kind == 4) {
        switch (type) {
        case 0: case 2: case 4: case 5: case 6: case 7: case 9: case 10: case 12: case 18: case 24: case 25:
        case 27: case 28: case 29: case 30: case 31: case 32:
            amount = hp;
            break;
        }
    }
    if (hp >= 0) {
        s32 taken = amount;
        if (bullet_kind == 2) {
            s32 share = max_hp * amount;
            taken = share / 100;
            if (share % 100)
                taken++;
        }
        if (GetAllegiance() != 0 || !(g_CheatBits & 2)) {
            hp -= taken;
            if (bullet_kind == 2)
                stun_ms = 5000;
        }
        CEntity *by = Level_GetEntity(attacker);
        if (by && by->kind == CLASS_UNIT)
            CUnit_ReceiveExperience((CUnit *)by, hp, taken, 0, 5, type, GetVeterancy());
        Event_unit_under_atack(this);
        if (hp > 0)
            return;
    }
    hp = 0;
    CEntity *by = Level_GetEntity(attacker);
    switch (type) {
    case 0: case 2: case 4: case 5: case 6: case 9: case 10: case 18: case 24: case 25: case 28: case 29: case 30: case 31: case 32:
        if (by) {
            if (by->kind == CLASS_UNIT) {
                if (by->type == 2 || by->type == 11)
                    death_style = 1;
            } else if (by->kind == CLASS_BUILDING && by->type == 5) {
                death_style = 1;
            }
        }
        break;
    }
    DoAction(ORDER_DIE, -1, -1, -1, -1, -1, 0);
    Squad_RemoveUnit(this);
}
