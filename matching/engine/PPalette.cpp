#include "ppalette.h"

#define RGB565(r, g, b) (((r) & 0xf8) << 8 | ((g) & 0xfc) << 3 | (b) >> 3)

PPalette::PPalette(u32 count, bool alpha) : colors(0), alphas(0), count(count)
{
    if (count) {
        colors = (u16 *)PAllocZ(count * 2);
        if (alpha)
            alphas = (u8 *)PAlloc(this->count);
    }
}

void PPalette::Set(u32 first, const u8 *from, u32 count, bool bgr, bool alpha)
{
    u32 end = count + first;
    s32 step;
    if (!alpha)
        goto plain;
    else {
        if (alphas) {
            if (bgr) {
                for (u32 i = first; i < end; i++, from += 4) {
                    colors[i] = RGB565(from[2], from[1], from[0]);
                    alphas[i] = from[3] >> 3;
                }
            } else {
                for (u32 i = first; i < end; i++, from += 4) {
                    colors[i] = RGB565(from[0], from[1], from[2]);
                    alphas[i] = from[3] >> 3;
                }
            }
            return;
        }
        step = 4;
    }
    if (!alpha) {
plain:
        step = 3;
    }
    if (bgr) {
        for (u32 i = first; i < end; i++, from += step)
            colors[i] = RGB565(from[2], from[1], from[0]);
    } else {
        for (u32 i = first; i < end; i++, from += step)
            colors[i] = RGB565(from[0], from[1], from[2]);
    }
}

PPalette::~PPalette()
{
    PFree(colors);
    PFree(alphas);
}

u32 PPalette::Get(u32 at) const
{
    u16 color = colors[at];
    s32 r = (color >> 11) * 255 / 31;
    s32 g = (color >> 5 & 63) * 255 / 63;
    s32 b = (color & 31) * 255 / 31;
    s32 a = alphas ? alphas[at] * 255 / 31 : 255;
    return a << 24 | r << 16 | g << 8 | b;
}

void PPalette::Set(u32 at, s32 r, s32 g, s32 b)
{
    colors[at] = RGB565(r, g, b);
}

void PPalette::Set(u32 at, u32 argb)
{
    s32 r = argb >> 16 & 255, g = argb >> 8 & 255, b = argb & 255;
    colors[at] = RGB565(r, g, b);
    if (alphas)
        alphas[at] = argb >> 27;
}
