// The player's numbered groups of units.
#include "player.h"
#include "game.h"

// this file owns the groups and the entity pool
s32 g_ActiveSquad;
s32 g_SquadCounters[4];                    // 4 aircraft, 2 and 1 the others, by their armour column
s32 g_SquadAircraft[4], g_SquadArmour0[4], g_SquadArmourOther[4];
s8 g_EntitySlotInUse[128];
CEntity *g_EntityPool[128];

static inline bool IsNumberedGroup(s32 group)
{
    return group != 0 && group != -1 && group < 4;
}

void Selection_GetGroupCounts(s32 group)
{
    if (group >= 4)
        return;
    g_SquadCounters[group] = 0;
    g_SquadAircraft[group] = 0;
    g_SquadArmour0[group] = 0;
    g_SquadArmourOther[group] = 0;
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *unit = (CUnit *)g_EntityPool[i];
            if (!(unit->flags & 0x490) && unit->GetGroup() == group && unit->GetAllegiance() == 0 && unit->hp > 0) {
                s32 kind;
                if (unit->IsAirUnit()) {
                    kind = 4;
                    g_SquadAircraft[group]++;
                } else if (unit->GetArmour()) {
                    kind = 2;
                    g_SquadArmourOther[group]++;
                } else {
                    kind = 1;
                    g_SquadArmour0[group]++;
                }
                g_SquadCounters[group] |= kind;
            }
        }
    }
    if (!g_SquadCounters[group] && g_ActiveSquad == group)
        g_ActiveSquad = 0;
}

void Level_Group_Add(CUnit *unit, s32 group)
{
    if ((u32)group > 127)
        return;
    if (unit->GetAllegiance() != 0) {
        unit->group = group;
        ((Player *)g_RedAlert3->GetOpponent())->groups[group].members++;
        return;
    }
    if (unit->flags & 0x490) {
        unit->group = 0;
        return;
    }
    unit->group = group;
    if (IsNumberedGroup(group)) {
        Selection_GetGroupCounts(group);
        if (g_ActiveSquad == group)
            unit->SetSelected(true);
    }
}
