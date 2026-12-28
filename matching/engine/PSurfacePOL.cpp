// PSurface's own loader for the engine's .pol pictures.
#include "psurface.h"
#include <stdlib.h>
void operator delete[](void *p);
void pol_filter_decode_paeth(u8 *row, const u8 *above, s32 size, s32 pixel) throw();

static const u8 _PGraphicsFormatBPP[] = { 1, 2, 4, 8 };

static inline s32 LineBits(PGraphicsFormat format)
{
    switch (format) {
    default:
        return 8;
    case GFX_4444:
    case GFX_5551:
    case GFX_565:
        return 16;
    case GFX_888:
        return 24;
    case GFX_8888:
        return 32;
    }
}

// Like pol_filter_decode_paeth, but adds 16-bit pixels as whole numbers.
static inline void FilterPaeth16(u16 *row, const u16 *above, s32 count)
{
    u16 *to = row;
    const u16 *up = above;
    *to++ += *up++;
    for (s32 i = 1; i < count; i++, to++) {
        s32 a = *row++, b = *up++, c = *above++;
        s32 down = b - c, across = a - c;
        s32 pa = abs(down), pb = abs(across), pc = abs(down + across);
        s32 best = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
        *to += best;
    }
}

static inline s32 PixelBytes(PGraphicsFormat format)
{
    switch (format) {
    case GFX_888:
        return 3;
    case GFX_8888:
        return 4;
    default:
        return 2;
    }
}

// Turns a colour number into its colour.
static inline bool FindColor(PPalette *palette, u32 &key)
{
    if (palette && key < palette->count) {
        key = palette->Get(key);
        return true;
    }
    return false;
}

// how: 1 an alpha plane follows, 2 Paeth filter, 4 the palette holds differences, 8 palette without alpha, 16 with a colour key,
// 32 grey without a palette, 64 lines are not padded to 4 bytes, 128 extra data in front.
// flags: 0x80 upside down, 0x200 no alpha, 0x400 no palette.
s32 PSurface::LoadPOL(PStream &from, s32 x, s32 y, s32 w, s32 h, PGraphicsFormat format, s32 how, s32 colors, u32 key, s32 flags)
{
    if (!bits) {
        width = w;
        height = h;
        if ((u32)format <= GFX_PAL8)
            this->format = SURFACE_PAL8;
        else
            this->format = SURFACE_565;
        pitch = GetPitch(width, (PSurfaceFormat)this->format);
        bits = (u8 *)PAlloc(height * pitch);
        if (!bits)
            return -1;
    }
    if (!pitch)
        pitch = GetPitch(width, (PSurfaceFormat)this->format);
    if (how & 0x80) {
        s32 extra = from.Get32();
        if (how & 2) {
            if (from.GetByte() != 0)
                return -1;
            extra--;
        }
        if (extra > 0)
            from.Seek(extra, 1);
    }
    if (((how & 1) || format == GFX_8888) && this->format != SURFACE_8888 && !alpha && !(flags & 0x200)) {
        alpha = (u8 *)PAlloc(width * height);
        if (!alpha)
            return -1;
        this->flags |= OWN_ALPHA;
    }
    PPalette *palette = 0;
    s32 i;
    s32 bytes, size;
    if ((u32)format <= GFX_PAL8) {
        if (colors > 0) {
            s32 entry = how & 8 ? 3 : 4;
            s32 used = flags & 0x200 ? 3 : entry;
            if (this->format == SURFACE_565 || !(flags & 0x400)) {
                palette = new PPalette(colors, used > 3);
                if (!palette)
                    return -1;
                if (!palette->colors) {
                    delete palette;
                    return -1;
                }
                if (how & 4) {
                    u8 *all = new u8[colors * entry];
                    if (!all) {
                        delete palette;
                        return -1;
                    }
                    if (from.Read(all, colors * entry) != colors * entry) {
                        delete[] all;
                        delete palette;
                        return -1;
                    }
                    for (i = entry; i < colors * entry; i++)
                        all[i] += all[i - entry];
                    palette->Set(0, all, colors, true, used > 3);
                    delete[] all;
                } else {
                    u8 part[128];
                    s32 count;
                    for (s32 i = 0; i < colors; i += count) {
                        count = colors - i;
                        if (count * entry > (s32)sizeof part)
                            count = sizeof part / entry;
                        size = count * entry;
                        if (from.Read(part, size) != size) {
                            delete palette;
                            return -1;
                        }
                        palette->Set(i, part, count, true, used > 3);
                    }
                }
            } else
                from.Skip(colors * entry);
        } else if ((how & 0x20) && (this->format == SURFACE_565 || !(flags & 0x400))) {
            s32 count = 1 << _PGraphicsFormatBPP[format];
            palette = new PPalette(count, false);
            if (!palette)
                return -1;
            if (!palette->colors) {
                delete palette;
                return -1;
            }
            s32 step = 256 / (count - 1);
            s32 grey = 0;
            for (s32 i = 0; i < count; i++, grey += step)
                palette->Set(i, grey, grey, grey);
            this->flags |= GREY;
        }
        if (how & 0x10) {
            if (!FindColor(palette, key))
                FindColor(this->palette, key);
        }
        format = GFX_PAL8;
        bytes = 1;
    } else {
        bytes = PixelBytes(format);
    }
    if (how & 0x10)
        SetColorKey(key);
    else
        SetColorKey(0xff00ff);
    if (how & 0x40)
        size = GetPitch(w, format);
    else
        size = (LineBits(format) * w + 31) / 32 * 4;
    s32 columns = w, lines = h, left;
    if (x < 0) {
        columns = w + x;
        x = 0;
    }
    if (y < 0) {
        lines = h + y;
        y = 0;
    }
    if (x + columns > width)
        columns = width - x;
    if (y + lines > height)
        lines = height - y;
    u8 *line, *above, *to, *toAlpha;
    line = (u8 *)PAlloc(how & 2 ? size * 2 : size);
    u8 *buffer = line;
    if (!buffer) {
        delete palette;
        return -1;
    }
    if (how & 2) {
        above = buffer + size;
        PMemSet(above, 0, size);
    } else
        above = buffer;
    if (this->flags & DRAWABLE)
        ((PDrawableSurface *)this)->Lock();
    to = bits + (u32)y * pitch + (x * _PSurfaceFormatBPP[this->format] >> 3);
    if (flags & 0x80)
        to += (lines - 1) * pitch;
    if (format == GFX_8888 && !(flags & 0x200) && this->format != SURFACE_8888)
        toAlpha = alpha + (u32)y * width + x;
    else
        toAlpha = 0;
    left = lines;
    for (s32 i = h; i-- > 0;) {
        if (from.Read(line, size) != size) {
            PFree(buffer);
            if (this->flags & DRAWABLE)
                ((PDrawableSurface *)this)->Unlock();
            delete palette;
            return -1;
        }
        if (lines > 0) {
            if (how & 2) {
                if (bytes == 2)
                    FilterPaeth16((u16 *)line, (u16 *)above, w);
                else
                    pol_filter_decode_paeth(line, above, size, bytes);
                ConvertLine(to, (PSurfaceFormat)this->format, line, format, palette, columns, 0xff00ff);
            } else
                ConvertLine(to, (PSurfaceFormat)this->format, line, format, palette, columns, 0xff00ff);
            if (toAlpha) {
                for (s32 k = 0; k < w; k++)
                    toAlpha[k] = line[k * 4 + 3];
                toAlpha += width;
            }
            if (flags & 0x80)
                to -= pitch;
            else
                to += pitch;
            lines--;
            u8 *t = above;
            above = line;
            line = t;
        }
    }
    if (this->flags & DRAWABLE)
        ((PDrawableSurface *)this)->Unlock();
    if (palette) {
        if (this->format == SURFACE_565 || (flags & 0x400))
            delete palette;
        else {
            if (this->flags & OWN_PALETTE)
                delete this->palette;
            this->palette = palette;
            this->flags |= OWN_PALETTE;
        }
    }
    if (how & 1) {
        if ((flags & 0x200) || toAlpha)
            from.Skip(w * h);
        else {
            to = alpha + (u32)y * width + x;
            for (s32 i = h; i-- > 0;) {
                if (from.Read(line, w) != w) {
                    PFree(buffer);
                    return -1;
                }
                if (left > 0) {
                    if (how & 2)
                        pol_filter_decode_paeth(line, above, w, 1);
                    PMemCopy(to, line, w);
                    to += width;
                    left--;
                    u8 *t = above;
                    above = line;
                    line = t;
                }
            }
        }
    }
    PFree(buffer);
    return 0;
}
