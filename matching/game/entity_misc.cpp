// Free functions of the entity code. In the order of the original addresses.
#include "game.h"
#include "combat.h"

void CEntity_SetCrtAnim()
{
}

// Angles in degrees: the value to turn towards, taken the short way round.
s32 ComputeShortestAngle(s32 from, s32 to)
{
    s32 gap = Abs(to - from);
    if (gap > 180)
        return from + (360 - gap) * (from < 0 ? -1 : 1);
    return to;
}

// The direction of one of the eight facings; the first is +z.
void CEntity_Get3DOrientation(CEntity *entity, PVector3 *out, s32 octant)
{
    switch (octant) {
    case 0: out->x = 0; out->y = 0; out->z = FIXED(1); break;
    case 1: out->x = FIXED(1); out->y = 0; out->z = FIXED(1); break;
    case 2: out->x = FIXED(1); out->y = 0; out->z = 0; break;
    case 3: out->x = FIXED(1); out->y = 0; out->z = FIXED(-1); break;
    case 4: out->x = 0; out->y = 0; out->z = FIXED(-1); break;
    case 5: out->x = FIXED(-1); out->y = 0; out->z = FIXED(-1); break;
    case 6: out->x = FIXED(-1); out->y = 0; out->z = 0; break;
    case 7: out->x = FIXED(-1); out->y = 0; out->z = FIXED(1); break;
    }
}

s32 CEntity_Bullet_Render(CEntity *entity, GLES *gl)
{
    if (entity->object_110)
        return ((CParticleEffect *)entity->object_110)->RenderPEf(gl);
    return 0;
}

// Tilts a gun barrel towards its target by one update's share of the turn.
void CEntity_UpdateTurretPitch(CEntity *entity)
{
    fixed target = entity->barrel_yaw_target;
    s32 gap = target - entity->barrel_yaw, distance = Abs(gap);
    if (distance > 0x28e) {
        fixed step = FixDiv(target - entity->barrel_yaw_start, IntToFix(entity->turret_turn_updates));
        if (distance < Abs(step)) {
            entity->barrel_yaw = target;
            step = gap;
        }
        entity->barrel_yaw += step;
        CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(entity->extra, entity->barrel_yaw, entity->aim_axis.x, entity->aim_axis.y, entity->aim_axis.z);
    } else
        entity->barrel_yaw = target;
    entity->pitch_angle = FixToInt(entity->barrel_yaw);
}

bool CEntity_FreeRotation(CEntity *entity, fixed x, fixed y, fixed z)
{
    entity->aim_direction.x = x;
    entity->aim_direction.y = y;
    entity->aim_direction.z = z;
    entity->aim_direction.Normalize();
    entity->aim_flat = entity->aim_direction;
    entity->aim_flat.y = 0;
    entity->aim_flat.Normalize();
    s32 degrees = FixToInt(PAcos(PVector3_Dot(&entity->aim_flat, &entity->aim_direction)) * 360);
    PVector3 axis;
    Vec3_CrossReturnOut(&axis, &entity->aim_flat, &entity->aim_direction);
    entity->aim_axis = axis;
    entity->aim_axis.Normalize();
    fixed now = IntToFix(entity->pitch_angle);
    degrees -= entity->pitch_angle;
    entity->barrel_yaw_start = now;
    entity->barrel_yaw = now;
    entity->barrel_yaw_target = IntToFix(degrees);
    return true;
}

// Which unit or building may attack what. Bit n of unit stat 26 stands for a kind of target.

bool CEntity_CanAttack(CEntity *ignored, CEntity *target, CEntity *attacker)
{
    if (!attacker || !target)
        return false;
    if (!target->SeenInFOW() && !attacker->GetAllegiance())
        return false;
    if (attacker->GetAllegiance() == target->GetAllegiance())
        return false;
    u32 mask = Level_GetUnitStats(attacker->type, 26);
    if (target->kind == 11) {
        if (attacker->type == 10)
            return false;
    } else if (target->kind == CLASS_UNIT) {
        switch (attacker->type) {
        case 7:
        case 12:
        case 27:
            if (target->type == 15 || target->type == 23 || target->type == 35)
                return false;
            break;
        case 17:
        case 19:
        case 37:
            if (!target->IsAirUnit())
                return false;
            break;
        }
        if (target->flags & FLAG_UNTARGETABLE)
            return false;
    }
    bool can = target->IsAirUnit() ? attacker->CanAttackAir() : attacker->CanAttackSol();
    if (!can)
        return false;
    if (attacker->kind == CLASS_BUILDING) {
        if (target->kind == CLASS_UNIT)
            return true;
        if (target->kind != CLASS_BUILDING)
            return false;
        switch (target->GetSubType()) {
        case 8:
        case 15:
        case 16:
            return false;
        }
        return true;
    }
    if (attacker->kind != CLASS_UNIT)
        return false;
    switch (target->kind) {
    case 9:
        return (mask >> 11) & 1;
    case CLASS_UNIT:
        if (target->type != 23 && target->type != 15) {
            if (((CUnit *)target)->stats_mask & 0x100)
                return (mask >> 1) & 1;
            return mask & 1;
        }
        return (mask >> 5) & 1;
    case CLASS_BUILDING:
        switch (target->GetSubType()) {
        case 8:
        case 15:
        case 16:
            return (mask >> 11) & 1;
        case 5:
        case 10:
            return (mask & 6) != 0;
        }
        return (mask & 0x806) != 0;
    case 7:
        return (mask >> 4) & 1;
    case 11:
        return (mask >> 5) & 1;
    case 0:
    case 2:
        return target->IsExplozible();
    }
    return false;
}

extern s32 g_SabotageFrames[][17];       // by owner and building type

// A saboteur has reached a building.
bool CEntity_Demolish(CEntity *building, CUnit *by)
{
    switch (by->type) {
    case 28:
    case 5:
        g_SabotageFrames[building->owner][building->type] = GetBuildingStat(building->faction, building->type, 20);
        return true;
    case 6:
        building->SetState(4);
        return true;
    }
    return false;
}

// Despite its name: true when the cell of this layer is blocked, or off the map.
bool CEntity_IsCollidingWithTerrain(fixed x, fixed z, s32 layer)
{
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    u8 *blocked = terrain->blocked[layer];
    s32 across = terrain->cells_x;
    u16 cells_x = across;
    s32 row = terrain->width;
    u16 width = row;
    s32 down = terrain->cells_z;
    u16 cells_z = down;
    s32 cx = FixToInt(x), cz = FixToInt(z);
    if ((cz | cx) >= 0 && cells_x > cx && cells_z > cz)
        return blocked[cx + width * cz] > 10;
    return true;
}
