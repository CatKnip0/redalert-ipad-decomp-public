// What only cCollisionManager.cpp needs.
#ifndef MATCHING_COLLISION_H
#define MATCHING_COLLISION_H
#include "game.h"
#include "orders.h"

extern s32 g_GameTime, g_PrevGameTime;              // 16.16 seconds
u8 CheckInRadius(fixed x, fixed z, fixed radius, fixed centre_x, fixed centre_z);
fixed CTerrainEOS_GetHeight(Terrain *terrain, const PVector3 *position, s32 layer);

PVector3 Vec16_16_Scale(const PVector3 &v, fixed by);
#define CELL(at, cell_size) FixToInt(FixDiv(at, cell_size))

// Small inline functions of the queue. They stand here because one more method in the template changes how other files compile.
static inline s32 CountOf(CPriorityQueue<cColPair *> &queue) { return queue.count; }
static inline cColPair *TopOf(CPriorityQueue<cColPair *> &queue) { return queue.items[1]; }

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
