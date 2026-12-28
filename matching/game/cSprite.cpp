#include "sprites.h"
#include "level.h"

extern PTextureManager *g_TextureManager;
extern "C" s32 isIPad();
extern "C" __attribute__((const)) fixed PSind(fixed degrees);
#define FixMul(a, b) ((fixed)((s64)(a) * (s64)(b) >> 16))

s32 g_SpriteMode;                       // 0 draw, 2 measure
HudRect g_SpriteBounds;
SDKGraphics *g_SpriteGraphics;
s32 *g_SpriteTransforms;
s32 g_SpriteClipX0, g_SpriteClipY0, g_SpriteClipX1, g_SpriteClipY1;
s32 g_SpriteGlobal45c, g_SpriteGlobal460;
u32 *g_SpriteAddColours;
s32 g_SpriteGlobal468;
void *g_SpriteGlobal46c;

void cSprite::dynamic_ctor()
{
    flags = 0;
    module_count = 0;
    module_x = 0;
    module_y = 0;
    module_w = 0;
    module_h = 0;
    frame_count = 0;
    frame_start = 0;
    fmodule_count = 0;
    fmodule_x = 0;
    fmodule_y = 0;
    fmodule_module = 0;
    fmodule_flags = 0;
    anim_count = 0;
    anim_start = 0;
    step_count = 0;
    step_x = 0;
    step_y = 0;
    step_frame = 0;
    step_time = 0;
    step_flags = 0;
    palette = 0;
    textures = 0;
    v5c = 0;
    v60 = 0;
    cache = 0;
    format = 0;
    bits = 0;
    module_offset = 0;
    module_data = 0;
    palettes = 0;
    v7c = 0;
    map_index = -1;
    maps = 0;
}

void XSprite_SetGraphics(SDKGraphics *graphics)
{
    g_SpriteGraphics = graphics;
}

u32 XSprite_CombineFlags(u32 flip, u32 by)
{
    if (!(flip & 4))
        return flip ^ by;
    if (by & 1)
        flip ^= 2;
    if (by & 2)
        flip ^= 1;
    if (by & 4)
        flip ^= 7;
    return flip;
}

s32 cSprite::GetAnimFrameXOff(s32 anim, s32 step)
{
    return step_x[anim_start[anim] + step];
}

s32 cSprite::GetAnimFrameYOff(s32 anim, s32 step)
{
    return step_y[anim_start[anim] + step];
}

u8 cSprite::GetFrameModule(s32 frame, s32 n)
{
    return fmodule_module[frame_start[frame] + n];
}

void cSprite::DecoderClip(s32 x, s32 y, s32 w, s32 h)
{
    g_SpriteClipX0 = x;
    g_SpriteClipY0 = y;
    g_SpriteClipX1 = x + w;
    g_SpriteClipY1 = y + h;
}

s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation)
{
    return sprite->anim_start[animation + 1] - sprite->anim_start[animation];
}

u8 cSprite::GetAnimFrameTime(s32 anim, s32 step)
{
    return step_time[anim_start[anim] + step];
}

s32 cSprite::GetAnimTime(s32 anim)
{
    s32 steps = XSprite_GetAnimLength(this, anim);
    s32 total = 0;
    for (s32 i = 0; i < steps; i++)
        total += GetAnimFrameTime(anim, i);
    return total;
}

u8 cSprite::GetAnimFrameId(s32 anim, s32 step)
{
    return step_frame[anim_start[anim] + step];
}

// Adds a colour to a pixel; the channels lie ten bits apart, each stops at its highest value.
#define ADD_SATURATED(pixel, add) do {                                              \
        u32 sum = (add) + (pixel);                                                  \
        u32 over = sum & 0x4020100;                                                 \
        (pixel) = ((over - (over >> 6)) | sum) & 0x3fdfeff;                         \
    } while (0)

#define DRAW_RUN do {                                                               \
        s32 colour = palette[index];                                                \
        s32 n;                                                                      \
        if (colour > 0)                                                             \
            at += step * count;                                                     \
        else if ((n = (colour & 0xff) - g_SpriteGlobal468) <= 0)                    \
            at += step * count;                                                     \
        else {                                                                      \
            u32 add = g_SpriteAddColours[n];                                        \
            while (count > 0) {                                                     \
                ADD_SATURATED(out[at], add);                                        \
                count--;                                                            \
                at += step;                                                         \
            }                                                                       \
        }                                                                           \
    } while (0)

// Packed pixels: a byte below 0x80 is one pixel, any other the length of a run less one and then its colour.
void cSprite::DecodeP128RLEDrawLight(u32 *palette, u8 *data, s32 offset, s32 width, u32 *out, s32 at, s32 line_step, s32 step,
    s32 rows, s32 skip, s32 line_skip)
{
    s32 index = 0;
    s32 run = -1;                       // pixels left of the last run, less one
    while (skip > 0) {
        s32 code = (s8)data[offset++];
        if (code & 0x80) {
            index = data[offset++];
            run = code & 0x7f;
            s32 count = run + 1;
            if (skip < count) {
                run -= skip;
                skip = 0;
            } else {
                skip -= count;
                run = -1;
            }
        } else {
            skip--;
            run = -1;
        }
    }
    bool first = true;
    for (s32 row = 0;;) {
        if (first)
            first = false;
        else
            at += line_step;
        s32 left = width;
        if (run >= 0) {
            s32 count = run + 1;
            if (left < count) {
                run -= left;
                count = left;
                left = 0;
            } else {
                left -= count;
                run = -1;
            }
            DRAW_RUN;
        }
        while (left > 0) {
            s32 code = (s8)data[offset++];
            s32 value = code & 0xff;
            if (value & 0x80) {
                index = data[offset++];
                run = value & 0x7f;
                s32 count = run + 1;
                if (left < count) {
                    run -= left;
                    count = left;
                    left = 0;
                } else {
                    left -= count;
                    run = -1;
                }
                DRAW_RUN;
            } else {
                s32 colour = palette[value];
                if (colour < 0) {
                    s32 n = (colour & 0xff) - g_SpriteGlobal468;
                    if (n > 0)
                        ADD_SATURATED(out[at], g_SpriteAddColours[n]);
                }
                at += step;
                left--;
                run = -1;
            }
        }
        if (++row >= rows)
            return;
        skip = line_skip - 1 - run;
        if (skip <= 0)
            run -= line_skip;
        else {
            run = -1;
            while (skip > 0) {
                s32 code = (s8)data[offset++];
                if (code & 0x80) {
                    index = data[offset++];
                    s32 more = code & 0x7f;
                    if (skip < more + 1) {
                        run = more - skip;
                        break;
                    } else {
                        skip -= more + 1;
                        run = -1;
                    }
                } else {
                    skip--;
                    run = -1;
                }
            }
        }
    }
}

void cSprite::Decode(s32 format, u32 *palette, u8 *alpha, u8 *data, s32 offset, s32 w, s32 h, u32 *out, s32 stride,
    s32 x, s32 y, s32 transform)
{
    s32 left = x < g_SpriteClipX0 ? g_SpriteClipX0 : x;
    s32 top = y < g_SpriteClipY0 ? g_SpriteClipY0 : y;
    s32 right, bottom;
    if (transform & 4) {
        right = x + h;
        bottom = y + w;
    } else {
        right = x + w;
        bottom = y + h;
    }
    s32 across = (right > g_SpriteClipX1 ? g_SpriteClipX1 : right) - left;
    s32 down = (bottom > g_SpriteClipY1 ? g_SpriteClipY1 : bottom) - top;
    if (across <= 0 || down <= 0)
        return;
    s32 line_skip = 0, skip = 0, rows = 0, at = 0, line_step = 0, step = 0;
    switch (transform) {
    case 0:
        at = stride * top + left;
        line_step = stride - across;
        skip = w * (top - y) + (left - x);
        line_skip = w - across;
        step = 1;
        rows = down;
        break;
    case 1:
        at = stride * top + left - 1 + across;
        line_step = across + stride;
        skip = w * (top - y) + w - (left - x) - across;
        line_skip = w - across;
        step = -1;
        rows = down;
        break;
    case 2:
        at = stride * (top - 1 + down) + left;
        line_step = -stride - across;
        skip = w * (h - (top - y) - down) + (left - x);
        line_skip = w - across;
        step = 1;
        rows = down;
        break;
    case 3:
        at = stride * (top - 1 + down) + left - 1 + across;
        line_step = across - stride;
        skip = w * (h + 1 - (top - y) - down) - (left - x) - across;
        line_skip = w - across;
        step = -1;
        rows = down;
        break;
    case 4:
        at = stride * top + left - 1 + across;
        line_step = -down * stride - 1;
        step = stride;
        skip = w * (h - (left - x) - across) + (top - y);
        line_skip = w - down;
        rows = across;
        break;
    case 5:
        at = stride * (top - 1 + down) + left - 1 + across;
        line_step = stride * down - 1;
        step = -stride;
        skip = w * (h + 1 - (left - x) - across) - (top - y) - down;
        line_skip = w - down;
        rows = across;
        break;
    case 6:
        at = stride * top + left;
        line_step = -down * stride + 1;
        step = stride;
        skip = w * (left - x) + (top - y);
        line_skip = w - down;
        rows = across;
        break;
    case 7:
        at = stride * (top - 1 + down) + left;
        line_step = stride * down + 1;
        step = -stride;
        skip = w * (left - x) + w - (top - y) - down;
        line_skip = w - down;
        rows = across;
        break;
    }
    if (format == 0x32)
        DecodeP128RLEDrawLight(palette, data, offset, w - line_skip, out, at, line_step, step, rows, skip, line_skip);
}

u32 *cSprite::DecodeModule(s32 module, s32 transform)
{
    s32 w = module_w[module], h = module_h[module];
    u32 *colours = palettes[palette];
    u32 *out = (u32 *)newArrFunc(4, w * h);
    u8 *alpha = v7c ? v7c[palette] : 0;
    s32 out_w, out_h;
    if (transform & 4) {
        out_w = h;
        out_h = w;
    } else {
        out_w = w;
        out_h = h;
    }
    DecoderClip(0, 0, out_w, out_h);
    Decode(format, colours, alpha, module_data, module_offset[module], w, h, out, out_w, 0, 0, transform);
    return out;
}

void XSprite_static_ctor()
{
    g_SpriteMode = 0;
    g_SpriteGraphics = 0;
    g_SpriteTransforms = (s32 *)newArrFunc(4, 8);
    g_SpriteTransforms[0] = 0;
    g_SpriteTransforms[1] = 1;
    g_SpriteTransforms[2] = 2;
    g_SpriteTransforms[3] = 3;
    g_SpriteTransforms[4] = 4;
    g_SpriteTransforms[5] = 5;
    g_SpriteTransforms[6] = 6;
    g_SpriteTransforms[7] = 7;
    g_SpriteClipX0 = 0;
    g_SpriteClipY0 = 0;
    g_SpriteClipX1 = 0;
    g_SpriteClipY1 = 0;
    g_SpriteGlobal45c = 0;
    g_SpriteGlobal460 = 0;
    g_SpriteAddColours = 0;
    g_SpriteGlobal468 = 0;
    g_SpriteGlobal46c = newArrFunc(4, 8);
}

Image **loadImageObjectWithPalette(s32 resource)
{
    InStream *in = new InStream(resource);
    u8 *data = (u8 *)newArrFunc(1, in->getLength());
    in->read(data, 0, in->getLength());
    Image **list = (Image **)newArrFunc(4, 1);
    list[0] = SDKUtils_createImage(data, 0, ((s32 *)data)[-1]);
    deleteArrFunc(data);
    in->close();
    delete in;
    return list;
}

Image **Image_LoadListFromFile(const char *path)
{
    InStream *in = new InStream(path);
    u8 *data = (u8 *)newArrFunc(1, in->getLength());
    in->read(data, 0, in->getLength());
    Image **list = (Image **)newArrFunc(4, 1);
    list[0] = SDKUtils_createImage(data, 0, ((s32 *)data)[-1]);
    deleteArrFunc(data);
    in->close();
    delete in;
    return list;
}

void cSprite::SetTexture(Image *image, s32 index)
{
    s32 slot = index;
    if (!textures || slot < 0 || slot >= ARRAY_LENGTH(textures)) {
        if (textures)
            slot = ARRAY_LENGTH(textures);
        Image **bigger = (Image **)newArrFunc(4, slot + 1);
        if (textures) {
            for (s32 i = 0; i < slot; i++)
                bigger[i] = textures[i];
            deleteArrFunc(textures);
        }
        textures = bigger;
    }
    textures[slot] = image;
}

void XSprite_static_dtor()
{
    g_SpriteGraphics = 0;
    deleteArrFunc(g_SpriteTransforms);
    g_SpriteGlobal45c = 0;
    g_SpriteAddColours = 0;
    deleteArrFunc(g_SpriteGlobal46c);
}

void cSprite::dynamic_dtor()
{
    SAFE_FREE(module_x);
    SAFE_FREE(module_y);
    SAFE_FREE(module_w);
    SAFE_FREE(module_h);
    SAFE_FREE(frame_start);
    SAFE_FREE(fmodule_x);
    SAFE_FREE(fmodule_y);
    SAFE_FREE(fmodule_module);
    SAFE_FREE(fmodule_flags);
    SAFE_FREE(anim_start);
    SAFE_FREE(step_x);
    SAFE_FREE(step_y);
    SAFE_FREE(step_frame);
    SAFE_FREE(step_time);
    SAFE_FREE(step_flags);
    SAFE_FREE(v5c);
    SAFE_FREE(v60);
    SAFE_FREE(module_offset);
    SAFE_FREE(module_data);
    SAFE_FREE(palettes);
    SAFE_FREE(v7c);
    SAFE_FREE(maps);
}

Image *cSprite::CacheModule(s32 module)
{
    if (!cache)
        cache = (Image ***)newArrFunc(4, ARRAY_LENGTH(palettes));
    if (!cache[palette])
        cache[palette] = (Image **)newArrFunc(4, module_count);
    u32 *pixels = DecodeModule(module, 0);
    SDKUtils_createRGBImage(pixels, module_w[module], module_h[module], true);
    throw 0;
}

s16 *InStream_ReadBytesAsU16(InStream *in, s32 count, s16 *to, s32)
{
    if (!to)
        to = (s16 *)newArrFunc(2, count);
    for (s32 i = 0; i < count; i++)
        to[i] = in->read();
    return to;
}

u8 *ReadByteArray(InStream *in, s32 count, u8 *to, s32)
{
    if (!to)
        to = (u8 *)newArrFunc(1, count);
    for (s32 i = 0; i < count; i++)
        to[i] = in->read();
    return to;
}

s16 *ReadShortArray(InStream *in, s32 count, s16 *to, s32)
{
    if (!to)
        to = (s16 *)newArrFunc(2, count);
    for (s32 i = 0; i < count; i++)
        to[i] = SDKInputStream_readShort(in);
    return to;
}

void cSprite::LoadGraphics(InStream *in)
{
    format = in->read() & 0xff;
    s32 palette_type = in->read() & 0xff;
    s32 palette_count = in->read() & 0xff;
    s32 colour_count = in->read() & 0xff;
    s32 count = 0;
    bits = 0;
    if (format == 0x31) {
        for (s32 n = colour_count - 1; n != 0; n >>= 1)
            count++;
        bits = count;
    }
    if (palettes) {
        for (s32 i = 0; i < ARRAY_LENGTH(palettes); i++)
            deleteArrFunc(palettes[i]);
        deleteArrFunc(palettes);
        palettes = 0;
    }
    palettes = (u32 **)newArrFunc(4, palette_count);
    for (s32 p = 0; p < palette_count; p++) {
        palettes[p] = (u32 *)newArrFunc(4, colour_count);
        switch (palette_type) {
        case 0x81:
            for (s32 i = 0; i < colour_count; i++)
                palettes[p][i] = SDKInputStream_readInt(in);
            break;
        case 5: {
            s16 *colours = ReadShortArray(in, colour_count, 0, 0);
            for (s32 i = 0; i < colour_count; i++) {
                s32 c = colours[i];
                u32 colour;
                if ((c & 0xffff) != 0xf81f)
                    colour = 0xff000000 | (c & 0xf800) << 8 | (c & 0x7e0) << 5 | (c & 0x1f) << 3;
                else
                    colour = 0xff00ff;
                palettes[p][i] = colour;
            }
            break;
        }
        }
    }
    module_offset = (s32 *)newArrFunc(4, module_count + 1);
    s32 total = 0;
    for (s32 i = 0; i < module_count; i++) {
        module_offset[i] = total;
        total += (u16)SDKInputStream_readShort(in);
    }
    module_offset[module_count] = total;
    module_data = ReadByteArray(in, total, 0, 0);
}

void cSprite::Load(InStream *in)
{
    in->read();
    module_count = SDKInputStream_readShort(in) & 0xffff;
    if (!(flags & SPRITE_PIXEL_DATA)) {
        module_x = ReadShortArray(in, module_count, 0, 0);
        module_y = ReadShortArray(in, module_count, 0, 0);
    }
    module_w = ReadShortArray(in, module_count, 0, 0);
    module_h = ReadShortArray(in, module_count, 0, 0);
    frame_count = SDKInputStream_readShort(in) & 0xffff;
    frame_start = (s16 *)newArrFunc(2, frame_count + 1);
    s32 total = 0;
    frame_start[0] = 0;
    for (s32 i = 1; i <= frame_count; i++) {
        total += in->read() & 0xff;
        frame_start[i] = total;
    }
    fmodule_count = SDKInputStream_readShort(in) & 0xffff;
    fmodule_x = ReadShortArray(in, fmodule_count, 0, 0);
    fmodule_y = ReadShortArray(in, fmodule_count, 0, 0);
    fmodule_module = ReadByteArray(in, fmodule_count, 0, 0);
    fmodule_flags = ReadByteArray(in, fmodule_count, 0, 0);
    anim_count = SDKInputStream_readShort(in) & 0xffff;
    anim_start = (s16 *)newArrFunc(2, anim_count + 1);
    total = 0;
    anim_start[0] = 0;
    for (s32 i = 1; i <= anim_count; i++) {
        total += in->read() & 0xff;
        anim_start[i] = total;
    }
    step_count = SDKInputStream_readShort(in) & 0xffff;
    if (isIPad()) {
        step_x = ReadShortArray(in, step_count, 0, 0);
        step_y = ReadShortArray(in, step_count, 0, 0);
    } else {
        step_x = InStream_ReadBytesAsU16(in, step_count, 0, 0);
        step_y = InStream_ReadBytesAsU16(in, step_count, 0, 0);
    }
    step_frame = ReadByteArray(in, step_count, 0, 0);
    step_time = ReadByteArray(in, step_count, 0, 0);
    step_flags = ReadByteArray(in, step_count, 0, 0);
    flags |= SPRITE_LOADED;
}

void cSprite::DrawFrameModule(s32 frame, s32 n, s32 x, s32 y, const s32 *scale)
{
    s32 fm = frame_start[frame] + n;
    s32 ox = fmodule_x[fm] - g_SpriteBounds.x0;
    s32 scale_x = scale[0];
    s32 px = scale_x * ox >> 16;
    s32 oy = fmodule_y[fm] - g_SpriteBounds.y0;
    s32 scale_y = scale[1];
    s32 py = scale_y * oy >> 16;
    s32 module = fmodule_module[fm];
    s32 raw = (s8)fmodule_flags[fm];
    s32 transform = raw & 0xff;
    if (textures) {
        Image *image = textures[palette];
        s32 w = (u16)module_w[module], h = (u16)module_h[module];
        s32 sx = (u16)module_x[module], sy = (u16)module_y[module];
        s32 dh, dw;
        if (transform & 4) {
            dw = h;
            dh = w;
        } else {
            dw = w;
            dh = h;
        }
        HudRect from, to;
        to.x0 = px + x;
        to.x1 = x + (scale_x * (ox + dw) >> 16);
        to.y0 = py + y;
        to.y1 = y + (scale_y * (oy + dh) >> 16);
        SDKGraphics *graphics = g_SpriteGraphics;
        s32 t = g_SpriteTransforms[transform];
        from.y1 = sy + h;
        from.y0 = sy;
        from.x1 = sx + w;
        from.x0 = sx;
        graphics->DrawImageInRect(image, from, to, t);
    }
}

void cSprite::DrawFrameModuleScaledFlipped(s32 frame, s32 n, s32 x, s32 y, s32 flip, const s32 *scale)
{
    s32 fm = frame_start[frame] + n;
    s32 ox = fmodule_x[fm] - g_SpriteBounds.x0;
    s32 scale_x = scale[0];
    s32 px = scale_x * ox >> 16;
    s32 oy = fmodule_y[fm] - g_SpriteBounds.y0;
    s32 scale_y = scale[1];
    s32 py = scale_y * oy >> 16;
    s32 module = fmodule_module[fm];
    s32 raw = (s8)fmodule_flags[fm];
    s32 transform = raw & 0xff;
    if (flip & 7) {
        s32 w, h;
        if (!(transform & 4)) {
            w = (u16)module_w[module];
            h = (u16)module_h[module];
        } else {
            w = (u16)module_h[module];
            h = (u16)module_w[module];
        }
        if (flip & 1)
            px = -px - w;
        if (flip & 2)
            py = -py - h;
        if (flip & 4) {
            s32 t = px;
            px = -py - h;
            py = t;
        }
        transform = XSprite_CombineFlags(transform, flip);
    }
    if (textures) {
        Image *image = textures[palette];
        s32 w = (u16)module_w[module], h = (u16)module_h[module];
        s32 sx = (u16)module_x[module], sy = (u16)module_y[module];
        s32 dh, dw;
        if (flip & 4) {
            dw = h;
            dh = w;
        } else {
            dw = w;
            dh = h;
        }
        HudRect from, to;
        to.x0 = px + x;
        to.x1 = x + (scale_x * (ox + dw) >> 16);
        to.y0 = py + y;
        to.y1 = y + (scale_y * (oy + dh) >> 16);
        SDKGraphics *graphics = g_SpriteGraphics;
        // the flip is combined a second time, which takes it off again
        s32 t = g_SpriteTransforms[XSprite_CombineFlags(transform, flip)];
        from.y1 = sy + h;
        from.y0 = sy;
        from.x1 = sx + w;
        from.x0 = sx;
        graphics->DrawImageInRect(image, from, to, t);
    }
}

void cSprite::DrawFrameScaledFlipped(s32 frame, s32 x, s32 y, s32 flip, const s32 *scale)
{
    if (frame_start[frame + 1] == 0)
        return;
    s32 count = frame_start[frame + 1] - frame_start[frame];
    for (s32 i = 0; i < count; i++)
        DrawFrameModuleScaledFlipped(frame, i, x + (g_SpriteBounds.x0 * scale[0] >> 16),
            y + (g_SpriteBounds.y0 * scale[1] >> 16), flip, scale);
}

void cSprite::DrawAnimStepScaled(s32 anim, s32 step, s32 x, s32 y, s32 flip, const s32 *scale)
{
    s32 s = anim_start[anim] + step;
    DrawFrameScaledFlipped(step_frame[s], step_x[s] + x, step_y[s] + y, XSprite_CombineFlags((s8)step_flags[s], flip),
        scale);
}

void cSprite::DrawModule(s32 module, s32 x, s32 y, s32 transform)
{
    if (map_index >= 0)
        module = maps[map_index][module];
    if (g_SpriteMode == 0) {
        if (!textures)
            return;
        if (!(flags & SPRITE_PIXEL_DATA)) {
            g_SpriteGraphics->drawRegion(textures[palette], (u16)module_x[module], (u16)module_y[module],
                (u16)module_w[module], (u16)module_h[module], g_SpriteTransforms[transform], x, y, 9);
        } else {
            Image *image = 0;
            if (cache && cache[palette])
                image = cache[palette][module];
            if (!image) {
                s32 w = module_w[module], h = module_h[module];
                if (flags & SPRITE_CACHE) {
                    image = CacheModule(module);
                } else {
                    u32 *pixels = DecodeModule(module, transform);
                    if (!(transform & 4))
                        g_SpriteGraphics->drawRGB(pixels, 0, w, x, y, w, h, true);
                    else
                        g_SpriteGraphics->drawRGB(pixels, 0, h, x, y, h, w, true);
                    return;
                }
            }
            g_SpriteGraphics->drawRegion(image, 0, 0, module_w[module], module_h[module],
                g_SpriteTransforms[transform], x, y, 9);
        }
    } else if (g_SpriteMode == 2) {
        s32 w = (u16)module_w[module], h = (u16)module_h[module];
        if (transform & 4) {
            s32 t = w;
            w = h;
            h = t;
        }
        HudRect r;
        r.Set(x, y, w, h);
        g_SpriteBounds = UnionRects(g_SpriteBounds, r);
    }
}

void cSprite::DrawFrameModule(s32 frame, s32 n, s32 x, s32 y, s32 flip)
{
    s32 fm = frame_start[frame] + n;
    s32 module = fmodule_module[fm];
    s32 ox = fmodule_x[fm];
    s32 oy = fmodule_y[fm];
    s32 raw = (s8)fmodule_flags[fm];
    s32 transform = raw & 0xff;
    if (flip & 7) {
        s32 w, h;
        if (!(raw & 4)) {
            w = (u16)module_w[module];
            h = (u16)module_h[module];
        } else {
            w = (u16)module_h[module];
            h = (u16)module_w[module];
        }
        if (flip & 1)
            ox = -ox - w;
        if (flip & 2)
            oy = -oy - h;
        if (flip & 4) {
            s32 t = ox;
            ox = -oy - h;
            oy = t;
        }
        transform = XSprite_CombineFlags(transform, flip);
    }
    DrawModule(module, ox + x, oy + y, transform);
}

void cSprite::DrawFrame(s32 frame, s32 x, s32 y, s32 flip)
{
    if (frame_start[frame + 1] == 0)
        return;
    s32 count = frame_start[frame + 1] - frame_start[frame];
    for (s32 i = 0; i < count; i++)
        DrawFrameModule(frame, i, x, y, flip);
}

HudRect cSprite::RectFrame(s32 frame, s32 x, s32 y, s32 flip)
{
    g_SpriteBounds.x0 = g_SpriteBounds.y0 = 0x20000000;
    s32 mode = g_SpriteMode;
    g_SpriteBounds.y1 = 0xc0000000;
    g_SpriteMode = 2;
    g_SpriteBounds.x1 = 0xc0000000;
    DrawFrame(frame, x, y, flip);
    g_SpriteMode = mode;
    return g_SpriteBounds;
}

void cSprite::DrawFrame(s32 frame, s32 x, s32 y, const s32 *scale)
{
    RectFrame(frame, 0, 0, 0);
    s32 count = frame_start[frame + 1] - frame_start[frame];
    for (s32 i = 0; i < count; i++)
        DrawFrameModule(frame, i, x + (g_SpriteBounds.x0 * scale[0] >> 16),
            y + (g_SpriteBounds.y0 * scale[1] >> 16), scale);
}

void cSprite::DrawFrameAnchored(s32 frame, s32 x, s32 y, s32 flip, u32 anchor)
{
    if (!anchor) {
        DrawFrame(frame, x, y, flip);
        return;
    }
    RectFrame(frame, 0, 0, flip);
    s32 left = (anchor & 2) ? g_SpriteBounds.x1 : (anchor & 1) ? (g_SpriteBounds.x0 + g_SpriteBounds.x1) >> 1 : g_SpriteBounds.x0;
    s32 top = (anchor & 0x20) ? g_SpriteBounds.y1 : (anchor & 0x10) ? (g_SpriteBounds.y0 + g_SpriteBounds.y1) >> 1 : g_SpriteBounds.y0;
    DrawFrame(frame, x - left, y - top, flip);
}

void cSprite::DrawAnimFrame(s32 anim, s32 step, s32 x, s32 y, s32 flip)
{
    s32 s = anim_start[anim] + step;
    DrawFrame(step_frame[s], step_x[s] + x, step_y[s] + y, XSprite_CombineFlags((s8)step_flags[s], flip));
}

void cSprite::DrawRotModule(s32 module, s32 x, s32 y, s32 pivot_x, s32 pivot_y, s32, s32 angle)
{
    if (map_index >= 0)
        module = maps[map_index][module];
    if (g_SpriteMode == 0 && !(flags & SPRITE_PIXEL_DATA)) {
        Image *image = textures[palette];
        s32 u0 = (u16)module_x[module], v0 = (u16)module_y[module];
        s32 w = (u16)module_w[module], h = (u16)module_h[module];
        g_SpriteGraphics->drawTRegionRot(image, -pivot_x, -pivot_y, w - pivot_x, -pivot_y, w - pivot_x, h - pivot_y,
            u0, v0, u0 + w, v0, u0 + w, v0 + h, x, y, angle << 16);
        g_SpriteGraphics->drawTRegionRot(image, -pivot_x, -pivot_y, w - pivot_x, h - pivot_y, -pivot_x, h - pivot_y,
            u0, v0, u0 + w, v0 + h, u0, v0 + h, x, y, angle << 16);
    }
}

// How far the edge has moved from a corner or a middle, at most 45 degrees: sin(degrees) * sqrt(2) of half the size.
#define WIPE_STEP(half, degrees, less) (FixMul(FixMul((half) << 16, PSind(((degrees) << 16) - (less << 16))), 0x16a09) / 65536)

// Draws what a clock hand has not passed yet, from the given angle on to the full circle.
void cSprite::DrawArcModule(s32 module, s32 x, s32 y, s32 transform, s32 degrees)
{
    if (map_index >= 0)
        module = maps[map_index][module];
    if (g_SpriteMode != 0 || flags & SPRITE_PIXEL_DATA)
        return;
    Image *image = textures[palette];
    s32 u = (u16)module_x[module], v = (u16)module_y[module];
    s32 w = (u16)module_w[module], h = (u16)module_h[module];
    s32 hw = w / 2, hh = h / 2;
    s32 dx = x - u, dy = y - v;
    if (degrees < 180) {
        g_SpriteGraphics->drawRegion(image, u, v, hw, h, g_SpriteTransforms[transform], x, y, 9);
        if (degrees < 90) {
            g_SpriteGraphics->drawRegion(image, u + hw, v + hh, hw, hh + 1, g_SpriteTransforms[transform], x + hw,
                y + hh, 9);
            if (degrees < 45) {
                g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + w, v + hh, u + w, v, dx, dy);
                g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + w, v,
                    u + hw + WIPE_STEP(hw, degrees, 0), v, dx, dy);
            } else
                g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + w, v + hh, u + w,
                    v + WIPE_STEP(hh, degrees, 45), dx, dy);
        } else if (degrees < 135) {
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + w, v + h, u + w,
                v + hh + WIPE_STEP(hh, degrees, 90), dx, dy);
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + hw, v + h, u + w, v + h, dx, dy);
        } else
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + hw, v + h,
                u + w - WIPE_STEP(hw, degrees, 135), v + h, dx, dy);
    } else if (degrees < 270) {
        g_SpriteGraphics->drawRegion(image, u, v, hw, hh, g_SpriteTransforms[transform], x, y, 9);
        if (degrees < 225) {
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u, v + hh, u, v + h, dx, dy);
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u, v + h,
                u + hw - WIPE_STEP(hw, degrees, 180), v + h, dx, dy);
        } else
            g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u, v + hh, u,
                v + h - WIPE_STEP(hh, degrees, 225), dx, dy);
    } else if (degrees < 315) {
        g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + hw, v, u, v, dx, dy);
        g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u, v, u,
            v + hh - WIPE_STEP(hh, degrees, 270), dx, dy);
    } else
        g_SpriteGraphics->DrawTexturedTriangle(image, u + hw, v + hh, u + hw, v, u + WIPE_STEP(hw, degrees, 315), v,
            dx, dy);
}

void cSprite::RemImage(s32 index)
{
    if (!textures || index >= ARRAY_LENGTH(textures))
        return;
    if (!textures[index])
        return;
    if (!textures[index]->keep)
        SDKImage_release(textures[index], g_SpriteGraphics->gl);
    delete textures[index];
    textures[index] = 0;
}

void cSprite::CleanImages()
{
    if (textures) {
        for (s32 i = 0; i < ARRAY_LENGTH(textures); i++)
            RemImage(i);
        deleteArrFunc(textures);
        textures = 0;
    }
}

void cSprite::loadSpriteGraphics(s32 resource, s32)
{
    if (!(flags & SPRITE_PIXEL_DATA)) {
        CleanImages();
        textures = loadImageObjectWithPalette(resource);
    } else {
        InStream *in = new InStream(resource);
        LoadGraphics(in);
        in->close();
        delete in;
    }
}

void cSprite::ReplaceTextureFile(const char *path)
{
    if (!(flags & SPRITE_PIXEL_DATA)) {
        CleanImages();
        textures = Image_LoadListFromFile(path);
    } else {
        InStream *in = new InStream(path);
        LoadGraphics(in);
        in->close();
        delete in;
    }
}

#define SAFE_FREE_ALL(a) do { if (a) { for (s32 i = 0; i < ARRAY_LENGTH(a); i++) SAFE_FREE(a[i]); \
    deleteArrFunc(a); a = 0; } } while (0)

void cSprite::Release()
{
    SAFE_FREE(module_x);
    SAFE_FREE(module_y);
    SAFE_FREE(module_w);
    SAFE_FREE(module_h);
    SAFE_FREE(frame_start);
    SAFE_FREE(fmodule_x);
    SAFE_FREE(fmodule_y);
    SAFE_FREE(fmodule_module);
    SAFE_FREE(fmodule_flags);
    SAFE_FREE(anim_start);
    SAFE_FREE(step_x);
    SAFE_FREE(step_y);
    SAFE_FREE(step_frame);
    SAFE_FREE(step_time);
    SAFE_FREE(step_flags);
    SAFE_FREE(v5c);
    SAFE_FREE_ALL(v60);
    SAFE_FREE_ALL(cache);
    SAFE_FREE(module_offset);
    SAFE_FREE(module_data);
    if (palettes) {
        for (s32 i = 0; i < ARRAY_LENGTH(palettes); i++)
            deleteArrFunc(palettes[i]);
        deleteArrFunc(palettes);
        palettes = 0;
    }
    SAFE_FREE_ALL(maps);
    SAFE_FREE_ALL(v7c);
    if (textures) {
        for (s32 i = 0; i < ARRAY_LENGTH(textures); i++) {
            if (textures[i]) {
                if (!textures[i]->keep)
                    SDKImage_release(textures[i], g_SpriteGraphics->gl);
                if (textures[i]) {
                    delete textures[i];
                    textures[i] = 0;
                }
            }
        }
        deleteArrFunc(textures);
        textures = 0;
    }
    flags &= ~SPRITE_LOADED;
}

cSprite::~cSprite()
{
    dynamic_dtor();
    if (flags & SPRITE_LOADED)
        Release();
}

cSprite *XSprite_loadSprite(s32 sprite_resource, s32 texture_resource)
{
    cSprite *sprite = new cSprite;
    InStream *in = new InStream(sprite_resource);
    sprite->Load(in);
    in->close();
    delete in;
    if (texture_resource != -1)
        sprite->loadSpriteGraphics(texture_resource, 0);
    return sprite;
}


HudRect UnionRects(const HudRect &a, const HudRect &b)
{
    s32 x0 = a.x0 < b.x0 ? a.x0 : b.x0;
    s32 y0 = a.y0 < b.y0 ? a.y0 : b.y0;
    s32 x1 = a.x1 > b.x1 ? a.x1 : b.x1;
    s32 y1 = a.y1 > b.y1 ? a.y1 : b.y1;
    HudRect r;
    r.x0 = x0;
    r.x1 = x1;
    r.y0 = y0;
    r.y1 = y1;
    return r;
}

void SDKImage_release(Image *image, GLES *gl)
{
    if (image->managed)
        g_TextureManager->FreeTexture(image->texture);
    else
        gl->glDeleteTextures(1, &image->texture);
}
