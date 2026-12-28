#include "psurface.h"

#define RGB565(argb) (((argb) >> 16 & 0xf8) << 8 | ((argb) >> 8 & 0xfc) << 3 | (u8)(argb) >> 3)

extern "C" void PFillRect16(u16 *to, u32 color, s32 w, s32 h, s32 pitch);

// Does "one" for every pixel of a line, eight in a round, and goes to the next line; "each" is what follows a round.
#define NEXT(each) each; } while (--rounds > 0);
#define EIGHT_TIMES(count, rest, one, each) { s32 rounds = ((count) + 7) >> 3; switch (rest) { case 0: do { one(0); case 7: one(1); case 6: one(2); case 5: one(3); \
    case 4: one(4); case 3: one(5); case 2: one(6); case 1: one(7); NEXT(each) to += toSkip; source += sourceSkip; } }
// All lines with a colour that stays out: the line begins so far to the left that every round writes to[0] to to[7].
#define KEYED_LINES(one) { \
    for (s32 i = 0; i < h; i++) { \
        if (rest) \
            to -= 8 - rest; \
        EIGHT_TIMES(w, rest, one, to += 8) \
    } }
#define LINES(one) \
    for (s32 i = 0; i < h; i++) { \
        EIGHT_TIMES(w, w & 7, one, ) \
    }
#define KEYED16(n) color = *source++; if (color != key) to[n] = color
#define KEYED16_MIRROR(n) color = *source--; if (color != key) to[n] = color
#define PLAIN16(n) *to++ = *source++
#define PLAIN16_MIRROR(n) *to++ = *source--
#define KEYED8(n) index = *source++; if (index) to[n] = colors[index]
#define KEYED8_MIRROR(n) index = *source--; if (index) to[n] = colors[index]
#define PLAIN8(n) *to++ = colors[*source++]
#define PLAIN8_MIRROR(n) *to++ = colors[*source--]
#define PAIR(n) *(u32 *)to = *(const u32 *)source; source += 2; to += 2
#define SOLID16(n) if (*source++ != key) to[n] = solid
#define SOLID16_MIRROR(n) if (*source-- != key) to[n] = solid
#define SOLID8(n) if (*source++) to[n] = solid
#define SOLID8_MIRROR(n) if (*source--) to[n] = solid

static inline const u16 *Below(const u16 *from, s32 bytes) { return (const u16 *)((const u8 *)from + bytes); }

#define CLIP \
    if (part) { \
        partW = part->w; \
        partH = part->h; \
        partX = part->x; \
        partY = part->y; \
    } else { \
        partX = 0; \
        partY = 0; \
        partW = from->width; \
        partH = from->height; \
    } \
    if (x >= right || y >= bottom) \
        return; \
    if (x < left) { \
        skipX = left - x; \
        w = partW - skipX; \
        if (w <= 0) \
            return; \
        x = left; \
    } else { \
        w = partW; \
        skipX = 0; \
    } \
    if (x + w > right) \
        w = right - x; \
    if (y < top) { \
        skipY = top - y; \
        h = partH - skipY; \
        if (h <= 0) \
            return; \
        y = top; \
    } else { \
        h = partH; \
        skipY = 0; \
    } \
    if (y + h > bottom) \
        h = bottom - y;

// flags: 1 with a colour key, 2 mirrored, 4 upside down, 0x80 in one colour.
void PDrawableSurface::Blit(s32 x, s32 y, const PSurface *from, const PRect *part, s32 flags)
{
    s32 format = from->format;
    s32 sourceSkip, sourceStep, toSkip;
    s32 w = 0, h = 0, skipX, skipY, partW, partH, partX, partY;
    CLIP
    u16 *to = (u16 *)Row(y) + x;
    s32 sourcePitch = from->pitch;
    if (format == SURFACE_565) {
        const u16 *start = (const u16 *)from->Row(partY) + partX;
        s32 toStep = (u32)pitch >> 1;
        toSkip = toStep - w;
        sourceStep = sourcePitch >> 1;
        if (flags & 4) {
            start = (const u16 *)((const u8 *)start + (partH - 1) * sourcePitch);
            sourceStep -= sourcePitch;
            sourcePitch = -sourcePitch;
        }
        if (flags & 2) {
            s32 last = partW - skipX - 1;
            start = Below(start, skipY * sourcePitch);
            const u16 *source = start + last;
            sourceSkip = sourceStep + w;
            if (flags & 1) {
                s32 key = (u16)from->key;
                u16 color;
                s32 rest = w & 7;
                KEYED_LINES(KEYED16_MIRROR)
            } else
                LINES(PLAIN16_MIRROR)
        } else {
            start = Below(start, skipY * sourcePitch);
            const u16 *source = start + skipX;
            sourceSkip = sourceStep - w;
            if (flags & 1) {
                s32 key = (u16)from->key;
                u16 color;
                s32 rest = w & 7;
                KEYED_LINES(KEYED16)
            } else if ((((u32)to ^ (u32)source) & 3) || (toSkip & 1) || (sourceSkip & 1))
                LINES(PLAIN16)
            else {
                if ((u32)to & 2) {
                    const u16 *a = source;
                    u16 *b = to;
                    for (s32 i = 0; i < h; i++) {
                        *b = *a;
                        a += sourcePitch >> 1;
                        b += toStep;
                    }
                    source++;
                    to++;
                    w--;
                    sourceSkip++;
                    toSkip++;
                }
                if (w & 1) {
                    const u16 *a = source + w - 1;
                    u16 *b = to + w - 1;
                    s32 step = (u32)pitch >> 1;
                    for (s32 i = 0; i < h; i++) {
                        *b = *a;
                        a += sourcePitch >> 1;
                        b += step;
                    }
                    w--;
                    sourceSkip++;
                    toSkip++;
                }
                w >>= 1;
                if (w) {
                    for (s32 i = 0; i < h; i++) {
                        EIGHT_TIMES(w, w & 7, PAIR, )
                    }
                }
            }
        }
    } else {
        const u8 *start = from->Row(partY) + partX;
        const u16 *colors = from->palette->colors;
        toSkip = ((u32)pitch >> 1) - w;
        if (flags & 4) {
            start += (partH - 1) * sourcePitch;
            sourceStep = -sourcePitch;
            sourcePitch = sourceStep;
        } else
            sourceStep = sourcePitch;
        if (flags & 2) {
            s32 last = partW - skipX - 1;
            const u8 *source = start + skipY * sourcePitch + last;
            sourceSkip = w + sourceStep;
            if (flags & 1) {
                u8 index;
                s32 rest = w & 7;
                KEYED_LINES(KEYED8_MIRROR)
            } else
                LINES(PLAIN8_MIRROR)
        } else {
            const u8 *source = start + skipY * sourcePitch + skipX;
            sourceSkip = sourceStep - w;
            if (flags & 1) {
                u8 index;
                s32 rest = w & 7;
                KEYED_LINES(KEYED8)
            } else
                LINES(PLAIN8)
        }
    }
}

void PDrawableSurface::Blit(s32 x, s32 y, const PSurface *from, const PRect *part, s32 flags, const PBlitFX &fx)
{
    if ((flags & 0x81) != 0x81) {
        Blit(x, y, from, part, flags);
        return;
    }
    s32 format = from->format;
    s32 w = 0, h = 0, skipX, skipY, partW, partH, partX, partY;
    u16 solid = fx.color;
    CLIP
    u16 *to = (u16 *)Row(y) + x;
    s32 sourcePitch = from->pitch;
    s32 rest = w & 7;
    if (format == SURFACE_565) {
        s32 key = (u16)from->key;
        const u16 *start = (const u16 *)from->Row(partY) + partX;
        s32 toSkip = ((u32)pitch >> 1) - w;
        s32 sourceStep = sourcePitch >> 1;
        if (flags & 4) {
            start = (const u16 *)((const u8 *)start + (partH - 1) * sourcePitch);
            sourceStep -= sourcePitch;
            sourcePitch = -sourcePitch;
        }
        if (flags & 2) {
            s32 last = partW - skipX - 1;
            start = Below(start, skipY * sourcePitch);
            const u16 *source = start + last;
            s32 sourceSkip = w + sourceStep;
            KEYED_LINES(SOLID16_MIRROR)
        } else {
            start = Below(start, skipY * sourcePitch);
            const u16 *source = start + skipX;
            s32 sourceSkip = sourceStep - w;
            KEYED_LINES(SOLID16)
        }
    } else {
        const u8 *start = from->Row(partY) + partX;
        s32 toSkip = ((u32)pitch >> 1) - w;
        s32 sourceStep;
        if (flags & 4) {
            start += (partH - 1) * sourcePitch;
            sourceStep = -sourcePitch;
            sourcePitch = sourceStep;
        } else
            sourceStep = sourcePitch;
        if (flags & 2) {
            s32 last = partW - skipX - 1;
            const u8 *source = start + skipY * sourcePitch + last;
            s32 sourceSkip = w + sourceStep;
            KEYED_LINES(SOLID8_MIRROR)
        } else {
            const u8 *source = start + skipY * sourcePitch + skipX;
            s32 sourceSkip = sourceStep - w;
            KEYED_LINES(SOLID8)
        }
    }
}

PDrawableSurface::PDrawableSurface(s32 width, s32 height, s32 pitch)
    : PSurface(width, height, pitch, SURFACE_565, 0, 0), left(0), top(0), right(width), bottom(height)
{
    if (pitch > 0)
        bits = (u8 *)PAllocZ(pitch * height);
    flags |= DRAWABLE;
}

PDrawableSurface::~PDrawableSurface()
{
}

s32 PDrawableSurface::Lock()
{
    return 1;
}

void PDrawableSurface::Unlock()
{
}

void PDrawableSurface::FillRect(s32 x, s32 y, s32 w, s32 h, u32 argb)
{
    if (h == 0 || w == 0)
        return;
    if (h < 0) {
        y += h;
        h = -h;
    }
    if (w < 0) {
        x += w;
        w = -w;
    }
    if (x >= right || y >= bottom || x + w <= left || y + h <= top)
        return;
    if (x < left) {
        w -= left - x;
        x = left;
    }
    if (y < top) {
        h -= top - y;
        y = top;
    }
    u16 *to = (u16 *)Row(y) + x;
    if (x + w > right)
        w = right - x;
    if (y + h > bottom)
        h = bottom - y;
    u32 color = RGB565(argb);
    while (h--) {
        PMemSet16(to, color, w);
        to += (u32)pitch >> 1;
    }
}

void PDrawableSurface::Clear(u32 argb)
{
    u16 *to = (u16 *)Row(top) + left;
    PFillRect16(to, RGB565(argb), right - left, bottom - top, pitch);
}
