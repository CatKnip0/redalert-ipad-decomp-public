// Blocks with their size in front.
#include "types.h"

void operator delete[](void *) throw();
void *operator new[](__SIZE_TYPE__);

void SDK_Shutdown()                     // the last thing the application object's destructor calls
{
}

void deleteArrFunc(void *block)
{
    s32 *all = (s32 *)block - 1;
    delete[] all;
}

void *newArrFunc(u32 size, u32 count)
{
    u32 bytes = size * count;
    u8 *block = new u8[bytes + 4];
    if (!block)
        return 0;
    u8 *data = block + 4;
    ((u32 *)data)[-1] = bytes;
    for (u32 i = 0; i != bytes; i++)
        data[i] = 0;
    return data;
}
