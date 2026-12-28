#include "psurface.h"

PSurface *PSurface::AllocSurface(s32 width, s32 height, PSurfaceFormat &format, s32 &flags)
{
    return AllocSurfaceSystemMem(width, height, format, flags);
}
