#include "game.h"

bool Level_CanRepairBuilding(s32 slot)
{
    CGarrison *building = (CGarrison *)Level_GetEntity(slot);
    if (!building)
        return false;
    return building->GetLife() < building->GetInitialLife();
}
