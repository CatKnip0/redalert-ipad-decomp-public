// The rectangles a level marks on the map: which units count for one, and the ones aircraft may not enter.
#include "game.h"

// An area is 18 words: the rectangle, its number, its state, then whose units count. -1 means any.
enum { AREA_X0, AREA_Z0, AREA_X1, AREA_Z1, AREA_NUMBER, AREA_STATE, AREA_TYPE = 8, AREA_OWNER, AREA_UNIT, AREA_WORDS = 18 };
s32 g_Areas[32 * AREA_WORDS];

bool UtilEntity_IsUnitInTrigger(s32 area, CUnit *unit, fixed x, fixed y, fixed z);

bool UtilEntity_IsTriggerUnit(s32 area, CEntity *unit)
{
    if (g_Areas[area + AREA_UNIT] != -1 && g_Areas[area + AREA_UNIT] != unit->id)
        return false;
    if (g_Areas[area + AREA_TYPE] != -1 && g_Areas[area + AREA_TYPE] != unit->type)
        return false;
    if (g_Areas[area + AREA_OWNER] == -1)
        return true;
    return unit->GetAllegiance() == g_Areas[area + AREA_OWNER];
}

bool UtilEntity_IsUnitInTrigger(s32 area, CUnit *unit, fixed x, fixed y, fixed z)
{
    return g_Areas[area + AREA_X0] <= x && g_Areas[area + AREA_Z0] <= z && x <= g_Areas[area + AREA_X1] &&
        z <= g_Areas[area + AREA_Z1];
}
