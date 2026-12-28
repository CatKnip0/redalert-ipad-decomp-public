#include "ppng.h"

#define TAG(at) (buffer[at] | buffer[(at) + 1] << 8 | buffer[(at) + 2] << 16 | buffer[(at) + 3] << 24)
#define TAG4(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

static const u8 Signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };

static void sub_filter(u8 *row, const u8 *above, s32 size, s32 pixel)
{
    const u8 *from = row;
    for (s32 i = pixel; i < size; i++)
        row[i] += *from++;
}

static void up_filter(u8 *row, const u8 *above, s32 size, s32 pixel)
{
    for (s32 i = 0; i != size; i++)
        *row++ += *above++;
}

static void avg_filter(u8 *row, const u8 *above, s32 size, s32 pixel)
{
    u8 *to = row;
    s32 i = 0;
    const u8 *over = above;
    for (; i < pixel; i++)
        *to++ += *over++ >> 1;
    size -= pixel;
    const u8 *left = row;
    while (size--)
        *to++ += (*over++ + *left++) >> 1;
}

typedef void (*Filter)(u8 *row, const u8 *above, s32 size, s32 pixel);
static const Filter Filters[4] = { sub_filter, up_filter, avg_filter, pol_filter_decode_paeth };

s32 PPNGLoader::CheckSignature(const u8 *data)
{
    for (s32 i = 0; i < 8; i++)
        if (data[i] != Signature[i])
            return 1;
    return 0;
}

PPNGLoader::PPNGLoader(PStream &from) : stream(&from), surface(0), palette(0), alpha(0), rows(0), flags(0)
{
}

PPNGLoader::~PPNGLoader()
{
    if (surface)
        delete surface;
    if (palette)
        delete palette;
    PFree(rows);
    PFree(alpha);
    if (flags & INFLATING)
        inflateEnd(&z);
}

PSurface *PPNGLoader::ObtainSurface()
{
    PSurface *done = surface;
    surface = 0;
    return done;
}

s32 PPNGLoader::ReadIDAT(void *to, s32 size)
{
    z.next_out = (Bytef *)to;
    z.avail_out = size;
    while (z.avail_out) {
        if (z.avail_in == 0) {
            if (waiting == 0) {
                if (left == 0) {
                    if (stream->Read(buffer, 12) != 12)
                        return -1;
                    left = PSwap32(*(u32 *)(buffer + 4));
                    if (left < 0 || TAG(8) != TAG4('I', 'D', 'A', 'T'))
                        return -1;
                }
                waiting = BUFFER;
                if (left < BUFFER)
                    waiting = left;
                if (stream->Read(buffer, waiting) != waiting)
                    return -1;
                next = buffer;
                left -= waiting;
            }
            z.avail_in = waiting;
            z.next_in = next;
        }
        s32 status = inflate(&z, Z_SYNC_FLUSH);
        next += waiting - z.avail_in;
        waiting = z.avail_in;
        if (status == Z_OK)
            continue;
        if (status != Z_STREAM_END)
            return -1;
        break;
    }
    return size - z.avail_out == size ? 0 : -1;
}

s32 PPNGLoader::SetColorKeyFromBuf(PSurface *surface)
{
    if (colorType == INDEXED) {
        if (!palette)
            return 0;
        if ((u8)palette->count > buffer[0])
            surface->SetColorKey(palette->Get(buffer[0]));
    } else if (colorType == GREY_ONLY || colorType == GREY_ALPHA) {
        u32 grey = buffer[1];
        surface->SetColorKey(grey << 16 | grey << 8 | grey);
        if (palette && grey < palette->count) {
            u32 color = palette->Get(grey);
            palette->Set(grey, color & 0xffffff);
        }
    } else
        surface->SetColorKey(buffer[1] << 16 | buffer[3] << 8 | buffer[5]);
    return 1;
}

s32 PPNGLoader::LoadChunks(PSurface *surface)
{
    for (;;) {
        if (stream->Read(buffer, 12) != 12)
            return -1;
        s32 size = PSwap32(*(u32 *)(buffer + 4));
        if (size < 0)
            return -1;
        s32 tag = TAG(8);
        if (tag == TAG4('I', 'H', 'D', 'R') || tag == TAG4('I', 'E', 'N', 'D'))
            return -1;
        if (tag == TAG4('P', 'L', 'T', 'E')) {
            if (palette)
                return -1;
            if (size % 3 || size > 768)
                return -1;
            palette = new PPalette(size / 3, false);
            bool ok;
            if (!palette || !palette->colors)
                ok = false;
            else
                ok = true;
            if (ok) {
                if (stream->Read(buffer, size) != size)
                    ok = false;
                else
                    ok = true;
                if (ok) {
                    struct Color { u8 r, g, b; };
                    const Color *from = (const Color *)buffer;
                    for (s32 i = 0; i < size / 3; i++)
                        palette->Set(i, from[i].r, from[i].g, from[i].b);
                } else
                    return -1;
            } else
                return -1;
        } else if (tag == TAG4('t', 'R', 'N', 'S')) {
            if (size > 256)
                return -1;
            if (stream->Read(buffer, size) != size)
                return -1;
            if (colorType == INDEXED) {
                if (!palette)
                    return -1;
                s32 count = palette->count;
                if (size > count)
                    size = count;
                if (size > 1) {
                    u8 *alphas = (u8 *)PAlloc(palette->count);
                    palette->alphas = alphas;
                }
                for (s32 i = 0; i < size; i++) {
                    u32 color = palette->Get(i);
                    if (buffer[i] == 0 && !(flags & KEYED))
                        surface->SetColorKey(color);
                    color &= 0xffffff;
                    color |= buffer[i] << 24;
                    palette->Set(i, color);
                }
            } else
                SetColorKeyFromBuf(surface);
            flags &= ~KEYED;
            flags |= KEYED;
        } else if (tag == TAG4('b', 'K', 'G', 'D') && !(flags & KEYED)) {
            if (stream->Read(buffer, size) != size)
                return -1;
            if (SetColorKeyFromBuf(surface))
                flags |= KEYED;
        } else if (tag == TAG4('I', 'D', 'A', 'T')) {
            PMemSet(&z, 0, sizeof z);
            if (inflateInit(&z) != Z_OK)
                return -1;
            waiting = 0;
            left = size;
            next = buffer;
            flags |= INFLATING;
            break;
        } else
            stream->Seek(size, 1);
    }
    if ((colorType == GREY_ONLY || colorType == GREY_ALPHA) && !palette) {
        palette = new PPalette(1 << depth, false);
        if (!palette || !palette->colors)
            return -1;
        s32 step = 256 / ((1 << depth) - 1);
        s32 grey = 0;
        for (s32 i = 0; i < 1 << depth; i++, grey += step)
            palette->Set(i, grey, grey, grey);
    }
    if (to == SURFACE_565 && (u32)format <= GFX_PAL8 && !palette)
        return -1;
    return 0;
}

s32 PPNGLoader::LoadHeader(s32 flags)
{
    if (stream->Read(buffer, 29) != 29)
        return -1;
    const u8 *head = buffer;
    if (CheckSignature(head))
        return -1;
    if (PSwap32(*(u32 *)(head + 8)) != 13)
        return -1;
    if (TAG(12) != TAG4('I', 'H', 'D', 'R'))
        return -1;
    if (head[26] || head[27] || head[28])
        return -1;
    width = PSwap32(*(u32 *)(head + 16));
    height = PSwap32(*(u32 *)(head + 20));
    depth = head[24];
    colorType = head[25];
    switch (depth) {
    case 1:
    case 2:
    case 4:
    case 8:
        break;
    default:
        return -1;
    }
    switch (colorType) {
    case GREY_ONLY:
    case INDEXED:
        if (depth == 1)
            format = GFX_PAL1;
        else if (depth == 2)
            format = GFX_PAL2;
        else if (depth == 4)
            format = GFX_PAL4;
        else
            format = GFX_PAL8;
        to = SURFACE_PAL8;
        break;
    case RGB:
        format = GFX_888;
        TRUE_COLOR_FORMAT(to, flags);
        break;
    case RGB_ALPHA:
        format = GFX_8888;
        TRUE_COLOR_FORMAT(to, flags);
        break;
    default:
        return -1;
    }
    return 0;
}

s32 PPNGLoader::Load(s32 flags, s32 x, s32 y, PSurface *into)
{
    s32 status = LoadHeader(flags);
    if (status)
        return status;
    if (into)
        to = (PSurfaceFormat)into->format;
    else {
        if (flags & 0x100)
            to = SURFACE_565;
        surface = into = PSurface::AllocSurface(width, height, to, flags);
        if (!into)
            return -1;
    }
    into->SetColorKey(0xff00ff);
    status = LoadChunks(into);
    if (status)
        return status;
    s32 size, pixel;
    if ((u32)format <= GFX_PAL8) {
        size = (s32)(depth * width + 7) >> 3;
        if ((u32)format <= GFX_PAL4)
            format = (PGraphicsFormat)(format + GFX_11);
        pixel = 1;
    } else if (format == GFX_888) {
        format = GFX_9;
        size = width * 3;
        pixel = 3;
    } else {
        format = GFX_10;
        if (to == SURFACE_888)
            flags |= 0x200;
        size = width * 4;
        pixel = 4;
    }
    u8 *row = (u8 *)PAlloc(size * 2 + 2);
    rows = row;
    if (!row)
        return -1;
    u8 *above = row + size + 1;
    PMemSet(above, 0, size + 1);
    s32 w = width, h = height;
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (w + x > into->width)
        w = into->width - x;
    if (h + y > into->height)
        h = into->height - y;
    u8 *alphaTo = 0;
    if ((colorType == GREY_ALPHA || colorType == RGB_ALPHA) && !(flags & 0x200) && to != SURFACE_8888) {
        alphaTo = into->alpha;
        if (!alphaTo) {
            alphaTo = alpha = (u8 *)PAlloc(into->width * into->height);
            if (!alphaTo)
                return -1;
        }
    }
    if (into->flags & PSurface::DRAWABLE)
        ((PDrawableSurface *)into)->Lock();
    u8 *bits = into->bits + y * into->pitch + (x * _PSurfaceFormatBPP[into->format] >> 3);
    u8 *alphas = alphaTo + y * into->width + x;
    if (flags & 0x80) {
        bits += into->pitch * (h - 1);
        if (alphaTo)
            alphas += into->width * (h - 1);
    }
    for (u32 i = 0; i < height; i++) {
        if (i == (u32)h)
            break;
        if (ReadIDAT(row, size + 1))
            goto failed;
        if (row[0]) {
            if (row[0] > 4)
                goto failed;
            Filters[row[0] - 1](row + 1, above + 1, size, pixel);
        }
        PSurface::ConvertLine(bits, to, row + 1, format, palette, w, 0xff00ff);
        if (alphaTo) {
            const u8 *a = row + 4;
            for (s32 k = 0; k < w; k++) {
                alphas[k] = *a;
                if (*a == 0 && !(this->flags & KEYED)) {
                    this->flags |= KEYED;
                    into->SetColorKey(a[-3] << 16 | a[-2] << 8 | a[-1]);
                }
                a += 4;
            }
        }
        if (flags & 0x80) {
            bits -= into->pitch;
            alphas -= into->width;
        } else {
            bits += into->pitch;
            alphas += into->width;
        }
        u8 *swap = row;
        row = above;
        above = swap;
    }
    if (into->flags & PSurface::DRAWABLE)
        ((PDrawableSurface *)into)->Unlock();
    if (palette && to != SURFACE_565) {
        PPalette *old = into->SetPalette(palette);
        if (into->flags & PSurface::OWN_PALETTE)
            delete old;
        into->flags |= PSurface::OWN_PALETTE;
        palette = 0;
    }
    if (alpha) {
        u8 *old = into->SetAlpha(alpha);
        if (into->flags & PSurface::OWN_ALPHA)
            PFree(old);
        into->flags |= PSurface::OWN_ALPHA;
        alpha = 0;
    }
    return 0;
failed:
    return -1;
}
