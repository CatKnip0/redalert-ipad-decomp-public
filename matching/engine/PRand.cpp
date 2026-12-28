#include "types.h"
#include <time.h>

class PRand {
public:
    PRand(u32 seed);
    u32 operator()();
    u32 seed;
};

s32 PGetTime()
{
    return time(0);
}

PRand::PRand(u32 seed)
{
    if (!seed)
        seed = 1;
    this->seed = seed;
}

u32 PRand::operator()()
{
    seed = seed * 0x41c64e6d + 0x3039;
    return seed >> 16;
}
