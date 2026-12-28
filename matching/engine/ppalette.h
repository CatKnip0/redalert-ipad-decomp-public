#ifndef ENGINE_PPALETTE_H
#define ENGINE_PPALETTE_H
#include "plib.h"

class PPalette {
public:
    PPalette(u32 count, bool alpha);
    ~PPalette();
    void Set(u32 first, const u8 *from, u32 count, bool bgr, bool alpha);
    void Set(u32 at, s32 r, s32 g, s32 b);
    void Set(u32 at, u32 argb);
    u32 Get(u32 at) const;                      // ARGB
    u16 *colors;            // 0x00: 5-6-5
    u8 *alphas;             // 0x04: 5 bits, or none
    u32 count;              // 0x08
};
#endif
