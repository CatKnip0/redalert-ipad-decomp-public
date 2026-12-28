// The ring of on-screen messages (common/stl/cFastCQueue.h).
#include "types.h"
#include "economy.h"

extern "C" void free(void *at);
extern "C" void *malloc(__SIZE_TYPE__ size);
extern "C" void _PAssert(const char *what, const char *file, s32 line);

struct EventRing {
    HudMessage *data;
    s32 size, count, first, mask;
};

void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message)
{
    EventRing *ring = (EventRing *)list;
    ring->data[(ring->first + ring->count) & ring->mask] = *message;
    if (++ring->count == ring->size) {
        ring->count--;
        ring->first = (ring->first + 1) & ring->mask;
    }
}

void InitMessageRing(EventRing *ring, s32 size)
{
    for (s32 i = 0; i < 33; i++)
        if (size == 1 << i)
            goto power_of_two;
    _PAssert("0", "../../src/common/stl/cFastCQueue.h", 20);
power_of_two:
    ring->mask = size - 1;
    ring->size = size;
    ring->count = 0;
    ring->data = (HudMessage *)malloc(size * sizeof(HudMessage));
    ring->first = 0;
}

void cFastCQueue_tHUDText_Release(EventRing *ring)
{
    if (ring->data) {
        free(ring->data);
        ring->data = 0;
        ring->size = 0;
        ring->count = 0;
        ring->first = 0;
        ring->mask = 0;
    }
}
