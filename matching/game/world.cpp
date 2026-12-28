// The world: from its units to the map's.
#include "game.h"

// the map's grid is 7.5 times as fine as the world's units
PVector3 CTerrainSceneNode_ConvertPositionBackwards(World *world, const PVector3 *position)
{
    PVector3 map;
    map.x = FixMul(position->x, FIXED(7.5));
    map.z = FixMul(position->z, FIXED(7.5));
    map.y = position->y;
    return map;
}

void CTerrainSceneNode_ConvertPositionBackwards(World *world, s32 *x, s32 *z)
{
    PVector3 at;
    at.x = *x;
    at.y = 0;
    at.z = *z;
    at = CTerrainSceneNode_ConvertPositionBackwards(world, &at);
    *x = at.x;
    *z = at.z;
}
