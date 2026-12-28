#include "plib.h"
#include <stddef.h>

void *operator new(size_t size)
{
    return PAlloc(size);
}

void *operator new[](size_t size)
{
    return PAlloc(size);
}

void operator delete(void *memory)
{
    PFree(memory);
}

void operator delete[](void *memory)
{
    PFree(memory);
}
