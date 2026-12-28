// The part of the sprite batch that stands apart from the rest of it.
#include "sprites.h"

s32 *SDKGraphics::p_triagle(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2)
{
    to[0] = x0;
    to[1] = y0;
    to[2] = 0x10000;
    to[3] = x1;
    to[4] = y1;
    to[5] = 0x10000;
    to[6] = x2;
    to[7] = y2;
    to[8] = 0x10000;
    return to + 9;
}

s32 *SDKGraphics::p_quad_list(s32 *to, s32 x0, s32 y0, s32 x1, s32 y1)
{
    to = p_triagle(to, x0, y0, x0, y1, x1, y0);
    return p_triagle(to, x1, y0, x0, y1, x1, y1);
}

void SDKGraphics::DisableScreenOffset()
{
    if (!screen_mode)
        return;
    s32 x = origin.x;
    origin.saved_y = origin.y;
    origin.saved_x = x;
    saved_scale_x = scale_x;
    scale_x = scale_y;
    origin.x = 0;
    origin.y = 0;
    screen_mode = false;
}

void SDKGraphics::AddRect(s32 x0, s32 y0, s32 x1, s32 y1)
{
    vertex_end = p_quad_list(vertex_end, ClipX(x0), ClipY(y0), ClipX(x1), ClipY(y1));
}

void SDKGraphics::flush()
{
    if (vertex_end != vertices) {
        setup_next_blend();
        s32 count = (vertex_end - vertices) / 3;
        gl->glDrawArrays(4, 0, count);
        uv_end = uvs;
        vertex_end = vertices;
        triangles += count;
    }
}

void SDKGraphics::color(s32 r, s32 g, s32 b, s32 a)
{
    u32 wanted = (u8)b | (u8)g << 8 | (u8)r << 16 | (u8)a << 24;
    if (colour != wanted) {
        flush();
        colour = wanted;
    }

}
