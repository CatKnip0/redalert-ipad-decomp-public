#include "psurface.h"

u32 PRGB2Native(u32 argb)
{
    return (argb >> 16 & 0xf8) << 8 | (argb >> 8 & 0xfc) << 3 | (s32)(argb & 0xff) >> 3;
}
