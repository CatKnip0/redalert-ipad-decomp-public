#include "combat.h"

// 18 words an area; word 6 is the number of units inside.
s32 g_Areas;
s32 g_AreaData[32 * 18];

void Areas_Clear()
{
    g_Areas = 0;
}

void UtilEntity_Triggers_Clean()
{
    for (s32 i = 0; i < g_Areas; i++) {
        g_AreaData[i * 18 + 0] = 0;
        g_AreaData[i * 18 + 1] = 0;
        g_AreaData[i * 18 + 2] = 0;
        g_AreaData[i * 18 + 3] = 0;
        g_AreaData[i * 18 + 4] = 0;
        g_AreaData[i * 18 + 5] = 1;
        g_AreaData[i * 18 + 6] = 0;
        g_AreaData[i * 18 + 7] = 0;
        g_AreaData[i * 18 + 8] = -1;
        g_AreaData[i * 18 + 9] = -1;
        g_AreaData[i * 18 + 10] = -1;
        g_AreaData[i * 18 + 11] = 1;
        g_AreaData[i * 18 + 12] = -1;
        g_AreaData[i * 18 + 13] = -1;
        g_AreaData[i * 18 + 14] = -1;
        g_AreaData[i * 18 + 15] = -1;
        g_AreaData[i * 18 + 16] = -1;
        g_AreaData[i * 18 + 17] = -1;
    }
    g_Areas = 0;
}

void UtilEntity_CheckTrigger(s32 area, CUnit *unit, fixed x, fixed y, fixed z)
{
    if (!UtilEntity_IsTriggerUnit(area, unit))
        return;
    if (UtilEntity_IsUnitInTrigger(area, unit, unit->position.x, unit->position.y, unit->position.z) && unit->hp > 0) {
        if (!UtilEntity_IsUnitInTrigger(area, unit, x, y, z))
            g_AreaData[area + 6]++;
    } else if (UtilEntity_IsUnitInTrigger(area, unit, x, y, z)) {
        if (g_AreaData[area + 6] > 0)
            g_AreaData[area + 6]--;
    }
}

void UtilEntity_CheckTriggers(CUnit *unit, fixed x, fixed y, fixed z)
{
    s32 area = 0;
    for (s32 i = 0; i < g_Areas; i++) {
        UtilEntity_CheckTrigger(area, unit, x, y, z);
        area += 18;
    }
}
