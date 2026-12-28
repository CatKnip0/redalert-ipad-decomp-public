#include "psurface.h"
#include "ppng.h"
#include "pstreams.h"

const u8 _PSurfaceFormatBPP[] = { 16, 8, 24, 32 };

// Gives 0 for the formats it doesn't know.
#define FROM4(x) ((x) * 17)
#define FROM5(x) ((x) * 255 / 31)

s32 PSurface::ConvertLine(u8 *to, PSurfaceFormat toFormat, const u8 *from, PGraphicsFormat fromFormat, PPalette *palette, s32 count, u32 key)
{
    const u16 *from16 = (const u16 *)from;
    u16 *to16 = (u16 *)to;
    u32 *to32 = (u32 *)to;
    const u16 *colors = 0;
    if (palette)
        colors = palette->colors;
    switch (fromFormat) {
    case GFX_PAL1:
    case GFX_PAL2:
        break;
    case GFX_PAL4:
        if (toFormat == SURFACE_PAL8) {
            for (s32 i = count >> 1; i > 0; i--) {
                to[0] = *from & 15;
                to[1] = *from >> 4;
                from++;
                to += 2;
            }
            if (count & 1)
                *to = *from & 15;
        } else {
            for (s32 i = count >> 1; i > 0; i--) {
                to16[0] = colors[*from & 15];
                to16[1] = colors[*from >> 4];
                from++;
                to16 += 2;
            }
            if (count & 1)
                *to16 = colors[*from & 15];
        }
        break;
    case GFX_13:
        if (toFormat == SURFACE_PAL8) {
            for (s32 i = count >> 1; i > 0; i--) {
                to[0] = *from >> 4;
                to[1] = *from & 15;
                from++;
                to += 2;
            }
            if (count & 1)
                *to = *from >> 4;
        } else {
            for (s32 i = count >> 1; i > 0; i--) {
                to16[0] = colors[*from >> 4];
                to16[1] = colors[*from & 15];
                from++;
                to16 += 2;
            }
            if (count & 1)
                *to16 = colors[*from >> 4];
        }
        break;
    case GFX_PAL8:
        if (toFormat == SURFACE_PAL8)
            PMemCopy(to, from, count);
        else {
            for (s32 i = count; i > 0; i--)
                *to16++ = colors[*from++];
        }
        break;
    case GFX_4444:
        for (s32 i = count; i > 0; i--) {
            u16 c = *from16;
            s32 color = (FROM4((c & 0xf00) >> 8) & 0xf8) << 8;
            color |= (FROM4((c & 0xf0) >> 4) & 0xfc) << 3;
            color |= FROM4(c & 15) >> 3;
            *to16 = color;
            from16++;
            to16++;
        }
        break;
    case GFX_5551:
        for (s32 i = count; i > 0; i--) {
            u16 c = *from16;
            s32 color = (FROM5((c & 0x7c00) >> 10) & 0xf8) << 8;
            color |= (FROM5((c & 0x3e0) >> 5) & 0xfc) << 3;
            color |= FROM5(c & 31) >> 3;
            *to16 = color;
            from16++;
            to16++;
        }
        break;
    case GFX_565:
        PMemCopy(to, from, count * 2);
        break;
    case GFX_888:
        if (toFormat == SURFACE_565) {
            for (s32 i = count; i > 0; i--) {
                s32 r = from[2], g = from[1], b = from[0];
                from += 3;
                *to16++ = (r & 0xf8) << 8 | (g & 0xfc) << 3 | b >> 3;
            }
        } else if (toFormat == SURFACE_888) {
            for (s32 i = count; i > 0; i--) {
                to[0] = from[2];
                to[1] = from[1];
                to[2] = from[0];
                from += 3;
                to += 3;
            }
        } else if (toFormat == SURFACE_8888) {
            for (s32 i = count; i > 0; i--) {
                u32 r = from[0], g = from[1], b = from[2];
                from += 3;
                u32 color = r << 16 | g << 8 | b;
                u32 a = color == key ? 0 : 255;
                *to32++ = a << 24 | r << 16 | g << 8 | b;
            }
        }
        break;
    case GFX_8888:
        if (toFormat == SURFACE_565) {
            for (s32 i = count; i > 0; i--) {
                *to16++ = (from[2] & 0xf8) << 8 | (from[1] & 0xfc) << 3 | from[0] >> 3;
                from += 4;
            }
        } else if (toFormat == SURFACE_888) {
            for (s32 i = count; i > 0; i--) {
                to[0] = from[2];
                to[1] = from[1];
                to[2] = from[0];
                from += 4;
                to += 3;
            }
        } else if (toFormat == SURFACE_8888) {
            for (s32 i = count; i > 0; i--) {
                u32 r = from[0], g = from[1], b = from[2], a = from[3];
                from += 4;
                *to32++ = a << 24 | r << 16 | g << 8 | b;
            }
        }
        break;
    case GFX_9:
        if (toFormat == SURFACE_565) {
            for (s32 i = count; i > 0; i--) {
                *to16++ = (from[0] & 0xf8) << 8 | (from[1] & 0xfc) << 3 | from[2] >> 3;
                from += 3;
            }
        } else if (toFormat == SURFACE_888) {
            for (s32 i = count; i > 0; i--) {
                to[0] = from[0];
                to[1] = from[1];
                to[2] = from[2];
                from += 3;
                to += 3;
            }
        } else if (toFormat == SURFACE_8888) {
            for (s32 i = count; i > 0; i--) {
                u32 r = from[2], g = from[1], b = from[0];
                u32 color = r << 16 | g << 8 | b;
                u32 a = color == key ? 0 : 255;
                *to32++ = a << 24 | r << 16 | g << 8 | b;
                from += 3;
            }
        }
        break;
    case GFX_10:
        if (toFormat == SURFACE_565) {
            for (s32 i = count; i > 0; i--) {
                *to16++ = (from[0] & 0xf8) << 8 | (from[1] & 0xfc) << 3 | from[2] >> 3;
                from += 4;
            }
        } else if (toFormat == SURFACE_888) {
            for (s32 i = count; i > 0; i--) {
                to[0] = from[0];
                to[1] = from[1];
                to[2] = from[2];
                from += 4;
                to += 3;
            }
        } else if (toFormat == SURFACE_8888) {
            for (s32 i = count; i > 0; i--) {
                u32 b = from[0], g = from[1], r = from[2], a = from[3];
                from += 4;
                *to32++ = a << 24 | r << 16 | g << 8 | b;
            }
        }
        break;
    default:
        return 0;
    }
    return 1;
}

void PSurface::SetColorKey(u32 argb)
{
    key = argb;
}

s32 PSurface::GetPitch(s32 width, PSurfaceFormat format)
{
    return (width * _PSurfaceFormatBPP[format] + 31) / 32 * 4;
}

s32 PSurface::GetPitch(s32 width, PGraphicsFormat format)
{
    s32 bits;
    switch (format) {
    case GFX_PAL1:
    case GFX_PAL2:
    case GFX_PAL4:
    case GFX_PAL8:
        bits = 8;
        break;
    case GFX_4444:
    case GFX_5551:
    case GFX_565:
        bits = 16;
        break;
    case GFX_888:
        bits = 24;
        break;
    case GFX_8888:
        bits = 32;
        break;
    default:
        return 0;
    }
    return bits * width >> 3;
}

void PSurface::Free()
{
    if (!(flags & FOREIGN_BITS))
        PFree(bits);
    bits = 0;
    if (flags & OWN_ALPHA)
        PFree(alpha);
    alpha = 0;
}

PSurface::~PSurface()
{
    Free();
    if (flags & OWN_PALETTE)
        delete palette;
    palette = 0;
}

u32 PSurface::GetColorKeyNative() const
{
    return PRGB2Native(key);
}

PPalette *PSurface::SetPalette(PPalette *to)
{
    PPalette *old = palette;
    palette = to;
    return old;
}

u8 *PSurface::SetAlpha(u8 *to)
{
    u8 *old = alpha;
    alpha = to;
    return old;
}

PSurface::PSurface(s32 width, s32 height, s32 pitch, s32 format, u8 *bits, s32 flags)
    : format(0), flags(0), width(0), height(0), pitch(0), key(0), bits(0), palette(0), alpha(0)
{
    Free();
    this->format = format;
    this->flags = flags;
    this->width = width;
    this->height = height;
    this->pitch = pitch;
    key = 0;
    this->bits = bits;
    alpha = 0;
}

PSurface *PSurface::AllocSurfaceSystemMem(s32 width, s32 height, PSurfaceFormat &format, s32 flags)
{
    if (flags & 0x10) {
        format = SURFACE_565;
        flags |= 0x100;
    }
    if (flags & 0x100)
        format = SURFACE_565;
    s32 pitch = GetPitch(width, format);
    PSurface *surface;
    if (flags & 0x10) {
        surface = new PDrawableSurface(width, height, pitch);
        if (!surface)
            return 0;
        if (!surface->bits) {
            delete surface;
            return 0;
        }
    } else {
        u8 *bits = (u8 *)PAllocZ(pitch * height);
        if (!bits)
            return 0;
        surface = new PSurface(width, height, pitch, format, bits, 0);
        if (!surface) {
            PFree(bits);
            return 0;
        }
    }
    surface->flags |= flags & KEYED;
    surface->flags |= flags & KEEP;
    return surface;
}

PSurface *PSurface::CreateFromPNG(PStream &from, s32 flags)
{
    PPNGLoader *loader = new PPNGLoader(from);
    if (!loader)
        return 0;
    PSurface *surface;
    if (loader->Load(flags, 0, 0, 0))
        surface = 0;
    else
        surface = loader->ObtainSurface();
    delete loader;
    return surface;
}

PSurface *PSurface::CreateFromPOL(PStream &from, s32 flags)
{
    s32 format = from.GetByte();
    s32 how = from.GetByte();
    s32 colors = from.Get16();
    s32 width = from.Get16();
    s32 height = from.Get16();
    u32 key = from.Get32();
    PSurfaceFormat to;
    switch (format) {
    case 0: case 1: case 2: case 3: case 11: case 12: case 13:
        to = SURFACE_PAL8;
        break;
    case 4: case 5: case 6:
        to = SURFACE_565;
        break;
    case 7: case 8: case 9: case 10:
        TRUE_COLOR_FORMAT(to, flags);
        break;
    default:
        return 0;
    }
    PSurface *surface = AllocSurface(width, height, to, flags);
    if (surface) {
        if (!surface->LoadPOL(from, 0, 0, width, height, (PGraphicsFormat)format, how, colors, key, flags))
            return surface;
        delete surface;
    }
    return 0;
}

PImageFormat PSurface::DetectFormat(PStream &from)
{
    u8 start[8];
    if (from.Read(start, 8) != 8)
        return IMAGE_UNKNOWN;
    from.Seek(-8, 1);
    if (!PPNGLoader::CheckSignature(start))
        return IMAGE_PNG;
    return IMAGE_POL;
}

PSurface *PSurface::CreateFromImage(PStream &from, s32 flags, PImageFormat format)
{
    if (format == IMAGE_UNKNOWN)
        format = DetectFormat(from);
    switch (format) {
    case IMAGE_PNG:
        return CreateFromPNG(from, flags);
    case IMAGE_POL:
        return CreateFromPOL(from, flags);
    default:
        return 0;
    }
}

PSurface *PSurface::CreateFromFile(const char *name, s32 flags, PImageFormat format)
{
    PStream *stream = PZStream::Open(name, 1);
    if (stream) {
        if (stream->IsOpen()) {
            PSurface *surface = CreateFromImage(*stream, flags, format);
            delete stream;
            return surface;
        }
        delete stream;
    }
    return 0;
}
