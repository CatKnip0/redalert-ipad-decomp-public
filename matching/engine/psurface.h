// Pictures in memory, and the kind that can be drawn to.
#ifndef ENGINE_PSURFACE_H
#define ENGINE_PSURFACE_H
#include "ppalette.h"
#include "pstream.h"
#include <stddef.h>

void operator delete(void *);

struct PRect { s32 x, y, w, h; };

enum PSurfaceFormat { SURFACE_565, SURFACE_PAL8, SURFACE_888, SURFACE_8888 };
// The formats a file can have.
// 888 and 8888 have blue in the first byte, 9 and 10 are the same with red there. 13 is PAL4 with the high half first.
enum PGraphicsFormat { GFX_PAL1, GFX_PAL2, GFX_PAL4, GFX_PAL8, GFX_4444, GFX_5551, GFX_565, GFX_888, GFX_8888, GFX_9, GFX_10, GFX_11, GFX_12, GFX_13 };
enum PImageFormat { IMAGE_UNKNOWN, IMAGE_PNG, IMAGE_POL };
struct PBlitFX {
    u8 unknown0[8];
    u16 color;              // 0x08: for a blit in one colour
};

extern const u8 _PSurfaceFormatBPP[];
u32 PRGB2Native(u32 argb);

class PSurface {
public:
    enum { KEYED = 1, OWN_PALETTE = 2, OWN_ALPHA = 4, FOREIGN_BITS = 8, DRAWABLE = 0x10, GREY = 0x20, KEEP = 0x80 };
    PSurface(s32 width, s32 height, s32 pitch, s32 format, u8 *bits, s32 flags);
    virtual ~PSurface();
    void SetColorKey(u32 argb);
    static s32 GetPitch(s32 width, PSurfaceFormat format);
    static s32 GetPitch(s32 width, PGraphicsFormat format);
    void Free();
    u32 GetColorKeyNative() const;
    PPalette *SetPalette(PPalette *to);
    u8 *SetAlpha(u8 *to);
    static PSurface *AllocSurfaceSystemMem(s32 width, s32 height, PSurfaceFormat &format, s32 flags);
    static PSurface *AllocSurface(s32 width, s32 height, PSurfaceFormat &format, s32 &flags);
    static PSurface *CreateFromPNG(PStream &from, s32 flags);
    static PSurface *CreateFromPOL(PStream &from, s32 flags);
    static PImageFormat DetectFormat(PStream &from);
    static PSurface *CreateFromImage(PStream &from, s32 flags, PImageFormat format);
    static PSurface *CreateFromFile(const char *name, s32 flags, PImageFormat format);
    static s32 ConvertLine(u8 *to, PSurfaceFormat toFormat, const u8 *from, PGraphicsFormat fromFormat, PPalette *palette, s32 count, u32 key);
    s32 LoadPOL(PStream &from, s32 x, s32 y, s32 w, s32 h, PGraphicsFormat format, s32 how, s32 colors, u32 key, s32 flags);
    u8 *Row(s32 y) const { return bits + y * pitch; }
    u8 format;              // 0x04: PSurfaceFormat
    u8 flags;               // 0x05
    s32 width, height;      // 0x08
    s32 pitch;              // 0x10
    u32 key;                // 0x14: ARGB
    u8 *bits;               // 0x18
    PPalette *palette;      // 0x1c
    u8 *alpha;              // 0x20
};

class PDrawableSurface : public PSurface {
public:
    PDrawableSurface(s32 width, s32 height, s32 pitch);
    virtual ~PDrawableSurface();
    virtual s32 Lock();                                                                                         // vt+0x08
    virtual void Unlock();
    virtual void Blit(s32 x, s32 y, const PSurface *from, const PRect *part, s32 flags, const PBlitFX &fx);     // vt+0x10
    virtual void Blit(s32 x, s32 y, const PSurface *from, const PRect *part, s32 flags);
    virtual void FillRect(s32 x, s32 y, s32 w, s32 h, u32 argb);                                                // vt+0x18
    virtual void Clear(u32 argb);
    s32 left, top, right, bottom;                       // 0x24: nothing is drawn outside
};
#endif
