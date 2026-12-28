#include "../p3d.h"

// Part of a picture as OpenGL wants it: one function per pixel format. x, y and stride are the place in the texture, step is 1 or -1
// (a picture from the bottom upwards).
#define ROWS for (s32 j = 0; j < h; j++)
#define RED(c) (((c) >> 11) * 255 / 31)
#define GREEN(c) ((((c) & 0x7ff) >> 5) * 255 / 63)
#define BLUE(c) (((c) & 0x1f) * 255 / 31)
#define LUMINANCE(c) (((GREEN(c) << 2) + (RED(c) << 1) + BLUE(c)) / 7)
#define AS_5551(c) ((((c) & 0xf800) >> 1 | ((c) >> 1 & 0x3e0) | ((c) & 0x1f)) << 1)
#define AS_4444(c) ((((c) & 0xf000) >> 4 | ((c) & 0x780) >> 3 | ((c) >> 1 & 0xf)) << 4)
#define ROW(y) (from->bits + (y) * from->pitch)
#define ALPHA_AT(y) (const u8 *)(fromX + (s32)(alpha + (y) * from->width))
#define ALPHA_ROW(y) (alpha + (y) * from->width)

#define COLUMNS for (u32 i = w; i; i--)

void _copytex_luminance_alpha(u8 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    if (from->format == SURFACE_565) {
        for (s32 j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride + x;
            const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
            COLUMNS {
                u32 color = *in++;
                *out++ = LUMINANCE(color);
            }
        }
    } else {
        const PPalette *palette = from->palette;
        const u8 *row = ROW(fromY) + fromX;
        if (!palette) {
            for (s32 j = 0; j < h; j++) {
                u8 *out = to + (j + y) * stride * 2 + x * 2;
                const u8 *in = row;
                COLUMNS {
                    out[0] = *in;
                    out[1] = *in++;
                    out += 2;
                }
                row += step * from->pitch;
            }
        } else {
            const u16 *colors = palette->colors;
            for (s32 j = 0; j < h; j++) {
                u8 *out = to + ((j + y) * stride + x) * 2;
                const u8 *in = row;
                for (s32 i = w; i; i--) {
                    u8 at = *in++;
                    u32 color = colors[at];
                    u8 grey = LUMINANCE(color);
                    *out++ = grey;
                    if (at)
                        *out++ = grey;
                    else
                        *out++ = 0;
                }
                row += step * from->pitch;
            }
        }
    }
}

void _copytex_5551(u16 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    if (from->format == SURFACE_565) {
        u32 key = from->GetColorKeyNative();
        for (s32 j = 0; j < h; j++) {
            u16 *out = to + (j + y) * stride + x;
            const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
            COLUMNS {
                u16 color = *in++;
                *out++ = key == color ? AS_5551(color) : AS_5551(color) | 1;
            }
        }
    } else if (from->palette) {
        const u16 *colors = from->palette->colors;
        u32 key = from->GetColorKeyNative();
        if (key == colors[0]) {
            for (s32 j = 0; j < h; j++) {
                u16 *out = to + (j + y) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u8 at = *in++;
                    *out++ = at ? AS_5551(colors[at]) | 1 : 0;
                }
            }
        } else {
            for (s32 j = 0; j < h; j++) {
                u16 *out = to + (j + y) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u16 color = colors[*in++];
                    *out++ = key == color ? AS_5551(color) : AS_5551(color) | 1;
                }
            }
        }
    } else {
        for (s32 j = 0; j < h; j++) {
            u16 *out = to + (j + y) * stride + x;
            const u8 *in = ROW(fromY + j * step) + fromX;
            COLUMNS {
                s32 grey = *in++;
                u16 color = (grey & 0xf8) << 7 | (grey & 0xf8) << 2 | grey >> 3;
                if (grey)
                    color = color << 1 | 1;
                *out++ = color;
            }
        }
    }
}

void _copytex_565(u16 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    if (from->format == SURFACE_565) {
        for (s32 j = 0; j < h; j++) {
            u16 *out = to + (j + y) * stride + x;
            const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
            COLUMNS
                *out++ = *in++;
        }
    } else if (from->palette) {
        const u16 *colors = from->palette->colors;
        for (s32 j = 0; j < h; j++) {
            u16 *out = to + (j + y) * stride + x;
            const u8 *in = ROW(fromY + j * step) + fromX;
            COLUMNS
                *out++ = colors[*in++];
        }
    } else {
        for (s32 j = 0; j < h; j++) {
            u16 *out = to + (j + y) * stride + x;
            const u8 *in = ROW(fromY + j * step) + fromX;
            COLUMNS {
                s32 grey = *in++;
                *out++ = (grey & 0xf8) << 8 | (grey & 0xfc) << 3 | grey >> 3;
            }
        }
    }
}

void _copytex_888(u8 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    s32 i = 0, j = 0;                   // both set again before use
    s32 format = from->format;
    if (format == SURFACE_565) {
        from->GetColorKeyNative();
        for (j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride * 3 + x * 3;
            const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
            for (i = w; i; i--) {
                u16 color = *in++;
                out[0] = RED(color);
                out[1] = GREEN(color);
                out[2] = BLUE(color);
                out += 3;
            }
        }
    } else if (format == SURFACE_888) {
        for (j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride * 3 + x * 3;
            const u8 *in = ROW(fromY + j * step) + fromX * 3;
            PMemCopy(out, in, w * 3);
        }
    } else if (format == SURFACE_8888) {
        for (j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride * 3 + x * 3;
            const u8 *in = ROW(fromY + j * step) + fromX * 4;
            for (i = w; i; i--) {
                out[0] = in[0];
                out[1] = in[1];
                out[2] = in[2];
                in += 4;
                out += 3;
            }
        }
    } else if (from->palette) {
        const u16 *colors = from->palette->colors;
        for (j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride * 3 + x * 3;
            const u8 *in = ROW(fromY + j * step) + fromX;
            COLUMNS {
                u16 color = colors[*in++];
                out[0] = RED(color);
                out[1] = GREEN(color);
                out[2] = BLUE(color);
                out += 3;
            }
        }
    } else {
        for (j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride * 3 + x * 3;
            const u8 *in = ROW(fromY + j * step) + fromX;
            for (i = w; i; i--) {
                s32 grey = *in++;
                out[0] = grey;
                out[1] = grey;
                out[2] = grey;
                out += 3;
            }
        }
    }
}

void _copytex_luminance(u8 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    if (from->format == SURFACE_565) {
        for (s32 j = 0; j < h; j++) {
            u8 *out = to + (j + y) * stride + x;
            const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
            COLUMNS {
                u32 color = *in++;
                *out++ = LUMINANCE(color);
            }
        }
    } else {
        const PPalette *palette = from->palette;
        const u8 *row = ROW(fromY) + fromX;
        if (!palette) {
            for (s32 j = 0; j < h; j++) {
                u8 *out = to + (j + y) * stride + x;
                const u8 *in = row;
                COLUMNS
                    *out++ = *in++;
                row += step * from->pitch;
            }
        } else {
            const u16 *colors = palette->colors;
            for (s32 j = 0; j < h; j++) {
                u8 *out = to + (j + y) * stride + x;
                const u8 *in = row;
                for (s32 i = w; i; i--) {
                    u32 color = colors[*in++];
                    *out++ = LUMINANCE(color);
                }
                row += step * from->pitch;
            }
        }
    }
}

void _copytex_4444(u16 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    const u8 *alpha = from->alpha;
    if (alpha) {
        if (from->format == SURFACE_565) {
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u16 color = *in++;
                    s32 a = *inAlpha++ * 15 / 255;
                    a |= AS_4444(color);
                    *out++ = a;
                }
            }
        } else if (from->palette) {
            const u16 *colors = from->palette->colors;
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_AT(fromY + j * step);
                COLUMNS {
                    u8 at = *in++;
                    s32 a = *inAlpha++ * 15 / 255;
                    a |= colors[at];
                    *out++ = a;
                }
            }
        } else {
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_AT(fromY + j * step);
                COLUMNS {
                    s32 grey = *in++;
                    s32 a = *inAlpha++ * 15 / 255;
                    a |= ((grey & 0xf0) << 4 | (grey & 0xf0) | grey >> 4);
                    *out++ = a;
                }
            }
        }
    } else {
        if (from->format == SURFACE_565) {
            u32 key = from->GetColorKeyNative();
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u16 color = *in++;
                    *out++ = key == color ? AS_4444(color) : AS_4444(color) | 0xf;
                }
            }
        } else if (from->palette) {
            const u16 *colors = from->palette->colors;
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u8 at = *in++;
                    *out++ = at ? AS_4444(colors[at]) | 0xf : 0;
                }
            }
        } else {
            ROWS {
                u16 *out = to + (y + j) * stride + x;
                const u8 *in = ROW(fromY + j * step) + fromX;
                COLUMNS {
                    s32 grey = *in++;
                    u16 color = (grey & 0xf0) << 4 | (grey & 0xf0) | grey >> 4;
                    if (grey)
                        color = color << 4 | 8;
                    *out++ = color;
                }
            }
        }
    }
}

void _copytex_8888(u8 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 step)
{
    const u8 *alpha = from->alpha;
    if (alpha) {
        if (from->format == SURFACE_565) {
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u16 color = *in++;
                    u8 a = *inAlpha++;
                    out[0] = RED(color);
                    out[1] = GREEN(color);
                    out[2] = BLUE(color);
                    out[3] = a;
                    out += 4;
                }
            }
        } else if (from->palette) {
            const u16 *colors = from->palette->colors;
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u8 *in = ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_AT(fromY + j * step);
                COLUMNS {
                    u8 at = *in++;
                    u16 color = colors[at];
                    u8 a = *inAlpha++;
                    out[0] = RED(color);
                    out[1] = GREEN(color);
                    out[2] = BLUE(color);
                    out[3] = a;
                    out += 4;
                }
            }
        } else {
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u8 *in = ROW(fromY + j * step) + fromX;
                const u8 *inAlpha = ALPHA_AT(fromY + j * step);
                COLUMNS {
                    u8 grey = *in++;
                    u8 a = *inAlpha++;
                    out[0] = grey;
                    out[1] = grey;
                    out[2] = grey;
                    out[3] = a;
                    out += 4;
                }
            }
        }
    } else {
        if (from->format == SURFACE_565) {
            u32 key = from->GetColorKeyNative();
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u16 *in = (const u16 *)ROW(fromY + j * step) + fromX;
                COLUMNS {
                    u16 color = *in++;
                    s32 r = RED(color);
                    s32 g = GREEN(color);
                    s32 b = BLUE(color);
                    u8 a = key == color ? 255 : 0;
                    out[0] = r;
                    out[1] = g;
                    out[2] = b;
                    out[3] = a;
                    out += 4;
                }
            }
        } else if (from->format == SURFACE_8888) {
            ROWS
                PMemCopy(to + (j + y) * stride * 4 + x * 4, ROW(fromY + j * step) + fromX * 4, w * 4);
        } else if (from->format == SURFACE_888) {
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u32 *in = (const u32 *)(ROW(fromY + j * step) + fromX * 3);
                COLUMNS {
                    out[0] = in[0];
                    out[1] = in[1];
                    out[2] = in[2];
                    out[3] = 255;
                    in += 3;
                    out += 4;
                }
            }
        } else if (from->palette) {
            const u16 *colors = from->palette->colors;
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u8 *in = ROW(fromY + j * step) + fromX;
                for (s32 i = w; i; i--) {
                    u8 at = *in++;
                    u16 color = colors[at];
                    s32 r = RED(color);
                    s32 g = GREEN(color);
                    s32 b = BLUE(color);
                    u8 a = at ? 255 : 0;
                    out[0] = r;
                    out[1] = g;
                    out[2] = b;
                    out[3] = a;
                    out += 4;
                }
            }
        } else {
            ROWS {
                u8 *out = to + (y + j) * stride * 4 + x * 4;
                const u8 *in = ROW(fromY + j * step) + fromX;
                for (s32 i = w; i; i--) {
                    u8 grey = *in++;
                    u8 a = grey ? 255 : 0;
                    out[0] = grey;
                    out[1] = grey;
                    out[2] = grey;
                    out[3] = a;
                    out += 4;
                }
            }
        }
    }
}

// The palette stands before the picture; pictures of 16 colours have two pixels a byte.
static inline bool FourBits(s32 type)
{
    switch (type) {
    case GL_PALETTE4_RGB8:
    case GL_PALETTE4_RGBA8:
    case GL_PALETTE4_R5_G6_B5:
    case GL_PALETTE4_RGBA4:
    case GL_PALETTE4_RGB5_A1:
        return true;
    }
    return false;
}

void _copytex_pal(u8 *to, u32 x, u32 y, u32 stride, const PSurface *from, s32 fromX, s32 fromY, s32 w, s32 h, s32 type, s32 step)
{
    enum { PAL_888, PAL_8888, PAL_565, PAL_4444, PAL_5551 };
    const PPalette *palette = from->palette;
    s32 size;
    s32 room;
    if (FourBits(type)) {
        type -= GL_PALETTE4_RGB8;
        room = 16;
    } else {
        type -= GL_PALETTE8_RGB8;
        room = 256;
    }
    if (palette) {
        s32 count = palette->count;
        if (count > room)
            count = room;
        const u16 *colors = palette->colors;
        if (type == PAL_565) {
            u16 *out = (u16 *)to;
            for (s32 i = 0; i < count; i++)
                *out++ = *colors++;
            size = 2;
        } else if (type == PAL_5551) {
            const u8 *alphas = palette->alphas;
            u16 *out = (u16 *)to;
            if (alphas) {
                for (s32 i = 0; i < count; i++, out++, colors++) {
                    u16 color = AS_5551(*colors);
                    if (*alphas++ < 16)
                        color |= 1;
                    *out = color;
                }
            } else if (*colors == from->GetColorKeyNative()) {
                *out++ = 0;
                colors++;
                for (s32 i = 1; i < count; i++, out++, colors++) {
                    *out = AS_5551(*colors) | 1;
                }
            } else {
                u32 key = from->GetColorKeyNative();
                for (s32 i = 0; i < count; i++, colors++, out++) {
                    *out = key == *colors ? AS_5551(*colors) : AS_5551(*colors) | 1;
                }
            }
            size = 2;
        } else if (type == PAL_4444) {
            const u8 *alphas = palette->alphas;
            u16 *out = (u16 *)to;
            if (alphas) {
                for (s32 i = 0; i < count; i++, out++, colors++) {
                    *out = AS_4444(*colors) | *alphas++ >> 1;
                }
            } else if (*colors == from->GetColorKeyNative()) {
                *out++ = 0;
                colors++;
                for (s32 i = 1; i < count; i++, out++, colors++) {
                    *out = AS_4444(*colors) | 0xf;
                }
            } else {
                u32 key = from->GetColorKeyNative();
                for (s32 i = 0; i < count; i++, colors++, out++) {
                    *out = key == *colors ? AS_4444(*colors) : AS_4444(*colors) | 0xf;
                }
            }
            size = 2;
        } else if (type == PAL_888) {
            u8 *out = to;
            for (s32 i = 0; i < count; i++, out += 3, colors++) {
                out[0] = RED(*colors);
                out[1] = GREEN(*colors);
                out[2] = BLUE(*colors);
            }
            size = 3;
        } else {
            const u8 *alphas = palette->alphas;
            if (alphas) {
                u8 *out = to;
                for (s32 i = 0; i < count; i++, out += 4, colors++) {
                    out[0] = RED(*colors);
                    out[1] = GREEN(*colors);
                    out[2] = BLUE(*colors);
                    out[3] = *alphas++ * 255 / 31;
                }
            } else if (*colors == from->GetColorKeyNative()) {
                u8 *out = to;
                out[0] = out[1] = out[2] = out[3] = 0;
                out += 4;
                colors++;
                for (s32 i = 1; i < count; i++, out += 4, colors++) {
                    out[0] = RED(*colors);
                    out[1] = GREEN(*colors);
                    out[2] = BLUE(*colors);
                    out[3] = 255;
                }
            } else {
                u32 key = from->GetColorKeyNative();
                u8 *out = to;
                for (s32 i = 0; i < count; i++, out += 4, colors++) {
                    out[0] = RED(*colors);
                    out[1] = GREEN(*colors);
                    out[2] = BLUE(*colors);
                    out[3] = key == *colors ? 0 : 255;
                }
            }
            size = 4;
        }
    } else {
        s32 rise = 256 / (room - 1);
        if (type == PAL_565) {
            u16 *out = (u16 *)to;
            s32 i, grey;
            for (i = 0, grey = 0; i < room; i++, out++, grey += rise) {
                *out = (grey & 0xf8) << 8 | (grey & 0xfc) << 3 | grey >> 3;
            }
            size = 2;
        } else if (type == PAL_5551) {
            u16 *out = (u16 *)to;
            *out++ = 0;
            s32 grey = rise;
            for (s32 i = 1; i < room; i++, out++, grey += rise) {
                *out = ((grey & 0xf8) << 7 | (grey & 0xf8) << 2 | grey >> 3) << 1 | 1;
            }
            size = 2;
        } else if (type == PAL_4444) {
            u16 *out = (u16 *)to;
            *out++ = 0;
            s32 grey = rise;
            for (s32 i = 1; i < room; i++, out++, grey += rise) {
                *out = ((grey & 0xf0) << 4 | (grey & 0xf0) | grey >> 4) << 4 | 1;
            }
            size = 2;
        } else if (type == PAL_888) {
            u8 *out = to;
            s32 i, grey;
            for (i = 0, grey = 0; i < room; i++, out += 3, grey += rise) {
                out[0] = grey;
                out[1] = grey;
                out[2] = grey;
            }
            size = 3;
        } else {
            u8 *out = to;
            out[0] = out[1] = out[2] = out[3] = 0;
            out += 4;
            s32 grey = rise;
            for (s32 i = 1; i < room; i++, out += 4, grey += rise) {
                out[0] = grey;
                out[1] = grey;
                out[2] = grey;
                out[3] = 255;
            }
            size = 4;
        }
    }
    to += size * room;
    const u8 *row = ROW(fromY) + fromX;
    if (room <= 16) {
        ROWS {
            u8 *out = to + (y + j) * (stride >> 1) + (x >> 1);
            const u8 *in = row;
            s32 left = w;
            if (x & 1) {
                *out = (*out & 0xf0) | *in++;
                out++;
                left--;
            }
            s32 pairs = left >> 1;
            left -= pairs * 2;
            for (; pairs; pairs--) {
                *out++ = in[0] << 4 | in[1];
                in += 2;
            }
            if (left)
                *out = (*out & 0xf) | *in << 4;
            row += step * from->pitch;
        }
    } else {
        ROWS {
            u8 *out = to + (y + j) * stride + x;
            const u8 *in = row;
            COLUMNS
                *out++ = *in++;
            row += step * from->pitch;
        }
    }
}

// flags: 1 = the picture's lines the other way round
void P3D::CopyTexData(void *to, u32 x, u32 y, u32 stride, u32 type, const PSurface *from, const PRect *part, u32 flags, u32 format)
{
    s32 fromX, fromY, w, h;
    if (part) {
        fromX = part->x;
        fromY = part->y;
        w = part->w;
        h = part->h;
    } else {
        fromX = 0;
        fromY = 0;
        w = from->width;
        h = from->height;
    }
    s32 step;
    if (flags & 1) {
        fromY = fromY + h - 1;
        step = -1;
    } else
        step = 1;
    switch ((s32)type) {
    case GL_UNSIGNED_SHORT_4_4_4_4:
        _copytex_4444((u16 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        break;
    case GL_UNSIGNED_SHORT_5_5_5_1:
        _copytex_5551((u16 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        break;
    case GL_UNSIGNED_SHORT_5_6_5:
        _copytex_565((u16 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        break;
    case GL_UNSIGNED_BYTE:
        if (format == GL_LUMINANCE)
            _copytex_luminance((u8 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        else if (format == GL_LUMINANCE_ALPHA)
            _copytex_luminance_alpha((u8 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        else if (format == GL_RGB)
            _copytex_888((u8 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        else if (format == GL_RGBA)
            _copytex_8888((u8 *)to, x, y, stride, from, fromX, fromY, w, h, step);
        break;
    case GL_PALETTE4_RGB8:
    case GL_PALETTE4_RGBA8:
    case GL_PALETTE4_R5_G6_B5:
    case GL_PALETTE4_RGBA4:
    case GL_PALETTE4_RGB5_A1:
    case GL_PALETTE8_RGB8:
    case GL_PALETTE8_RGBA8:
    case GL_PALETTE8_R5_G6_B5:
    case GL_PALETTE8_RGBA4:
    case GL_PALETTE8_RGB5_A1:
        _copytex_pal((u8 *)to, x, y, stride, from, fromX, fromY, w, h, type, step);
        break;
    }
}
