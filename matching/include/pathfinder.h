// The path finder: a ring of requests, one A* search at a time, and its open queue.
#ifndef MATCHING_PATHFINDER_H
#define MATCHING_PATHFINDER_H
#include "game.h"
#include "priority_queue.h"

struct CPathfinderNodeFields {
    CPathfinderNodeFields() : cell(0), layer(0), total(0), estimate(0), parent(0), index(-1) {}
    CPathfinderNodeFields(s32 cell, s32 layer, s32 total, s32 estimate, CPathfinderNodeFields *parent)
        : cell(cell), layer(layer), total(total), estimate(estimate), parent(parent), index(-1) {}
    s32 cell, layer;
    s32 total, estimate;                // cost so far plus estimate to the goal; the estimate alone
    CPathfinderNodeFields *parent;      // 0x10
    s32 index;                          // 0x14, place in the open queue
};

// The open queue also tells each node where it stands.
class CIdxPriorityQueue : public CPriorityQueue<CPathfinderNodeFields *> {
public:
    CIdxPriorityQueue(Compare compare_with, s32 size, s32 more);
    virtual ~CIdxPriorityQueue();
    virtual void MoveLft(s32 to, s32 from)
    {
        items[to] = items[from];
        items[to]->index = to;
    }
    virtual void SetEl(s32 at, CPathfinderNodeFields *const &item)
    {
        items[at] = item;
        items[at]->index = at;
    }
    virtual void ClrEl(s32 at) { items[at]->index = -1; }
};

class PTicker {                         // the engine's millisecond clock
public:
    PTicker();
    s32 operator()();
    u8 pad[12];
};

extern bool g_CinematicSkipFast;
u16 Crc16_Update(const void *data, u32 size, u16 crc);
#endif
