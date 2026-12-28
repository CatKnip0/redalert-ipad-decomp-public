#include "combat.h"

#define ABS(a) (((a) + ((a) >> 31)) ^ ((a) >> 31))
// Units higher or lower than three units cannot be attacked from another layer.
static inline __attribute__((always_inline)) bool LevelWith(CEntity *from, CEntity *target)
{
    if (from->layer == target->layer)
        return true;
    fixed height = from->position.y - target->position.y;
    return ABS(height) < 0x30000;
}
static inline __attribute__((always_inline)) bool Better(s32 priority, s32 best)
{
    return best < 0 || priority < best;
}

#define UNIT_TYPES 43

// The nearer the better, divided by what the table says this attacker gives for that kind of target.
s32 CEntity_GetTargetScore(CEntity *from, CEntity *target, fixed range_sq, s32 distance_sq, s32 a)
{
    s32 row;
    if (from->kind == CLASS_UNIT)
        row = from->type * UNIT_TYPES;
    else if (from->kind == CLASS_BUILDING && from->type == 5)
        row = 40 * UNIT_TYPES;
    else
        row = 0;
    s32 weight;
    switch (target->kind) {
    case CLASS_UNIT:
        weight = g_AnimTable[target->type + row];
        break;
    case CLASS_BUILDING:
        if (target->type != 5)
            goto plain;
        weight = g_AnimTable[row + 40];
        break;
    case 11:
        weight = g_AnimTable[row + 41];
        break;
    case 13:
        weight = g_AnimTable[row + 42];
        break;
    default:
        goto plain;
    }
    weight = weight == 0 ? weight + 1 : weight;
    goto done;
plain:
    weight = 1;
done:
    return FixDiv(distance_sq + range_sq, IntToFix(weight));
}

CEntity *CEntity_FindTarget(CEntity *from, s32 owner, fixed sight_sq, fixed range_sq, s32 type, s32 a)
{
    if (owner == 2)
        return 0;

    s32 best = -1, found = -1;
    s32 i;
    for (i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *unit = (CUnit *)Level_GetEntity(i);
            if (unit->container == -1 && unit->GetAllegiance() != owner && unit->GetAllegiance() != 2 && unit->hp > 0 &&
                !(unit->flags & FLAG_UNTARGETABLE)) {
                s64 distance = DistanceSq(from->position, unit->position);
                if (distance < sight_sq && CEntity_CanAttack(from, unit, from)) {
                    if (unit->scan_gate >= 0)
                        return unit;
                    if (from->IsAirUnit() || unit->IsAirUnit() || LevelWith(from, unit)) {
                        s32 priority = CEntity_GetTargetScore(from, unit, range_sq, distance, a);
                        if (Better(priority, best)) {
                            best = priority;
                            found = i;
                        }
                    }
                }
            }
        }
    }

    // some weapons have no use against buildings
    bool skip = false;
    if (from->kind == CLASS_UNIT) {
        if (!Level_GetUnitStats(from->type, 26))
            return 0;
        switch (from->type) {
        case 4: case 5: case 6: case 7: case 12: case 17: case 18: case 19: case 27: case 31: case 37:
            skip = true;
            break;
        }
    } else if (from->type == 10) {
        skip = true;
    }
    if (!skip) {
        s32 k;
        for (k = 128; k != 256; k++) {
            if (g_EntitySlotInUse[k] == 1) {
                CBuilding *building = (CBuilding *)Level_GetEntity(k);
                if (building->owner != owner && building->owner != 2 && building->hp > 0 &&
                    !(building->flags & FLAG_UNTARGETABLE)) {
                    s64 distance = DistanceSq(from->position, building->position);
                    if (distance < sight_sq && CEntity_CanAttack(from, building, from) && LevelWith(from, building)) {
                        s32 priority = CEntity_GetTargetScore(from, building, range_sq, distance, a);
                        if (Better(priority, best)) {
                            best = priority;
                            found = k;
                        }
                    }
                }
            }
        }
        for (s32 j = k; j < 1658; j++) {

            if (g_EntitySlotInUse[j] == 1) {
                CEntity *e = Level_GetEntity(j);
                if (e->kind == 11) {
                    if (!e->GarrisonBld_IsFriendly(owner)) {
                        s64 distance = DistanceSq(from->position, e->position);
                        if (distance < sight_sq && (from->IsAirUnit() || e->IsAirUnit() || LevelWith(from, e))) {
                            s32 priority = CEntity_GetTargetScore(from, e, range_sq, distance, a);
                            if (Better(priority, best)) {
                                best = priority;
                                found = j;
                            }
                        }
                    }
                } else if (e->kind == 13) {
                    OwnedData *data = (OwnedData *)e->waypoint;
                    s32 side = data->owner;
                    if (!(side == 2 || side == owner)) {
                        s64 distance = DistanceSq(from->position, e->position);
                        if (distance < sight_sq && LevelWith(from, e)) {
                            s32 priority = CEntity_GetTargetScore(from, e, range_sq, distance, a);
                            if (Better(priority, best)) {
                                best = priority;
                                found = j;
                            }
                        }
                    }
                }
            }
        }
    }

chosen:
    if (from->kind == CLASS_UNIT) {
        if (!Level_GetUnitStats(from->type, 26))
            return 0;
        if (found == -1)
            return 0;
        CEntity *target = Level_GetEntity(found);
        switch (from->type) {
        case 7: case 12: case 27:
            if (target->type == 15 || target->type == 23 || target->type == 35)
                return 0;
            break;
        case 0: case 1: case 3: case 10: case 11: case 13: case 29: case 33: case 34:
            if (target->IsAirUnit())
                return 0;
            break;
        case 17: case 19: case 37:
            if (target->kind == 11 || IsInfantryLikeTarget(target))
                return 0;
            break;
        }
    } else {
        if (found == -1)
            return 0;
    }

    CEntity *target = Level_GetEntity(found);
    if (target->GetAllegiance() == owner)
        return 0;
    return target;
}
