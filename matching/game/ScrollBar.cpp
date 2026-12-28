// The bar beside a scrolling text or list.
#include "scroll.h"

void ScrollBar::Draw(GLES *gl, s32 dx, s32 dy)
{
    s32 left = track.x1 - dx, top = track.y0 - dy;
    XSprite_DrawFrame(g_SpriteTable[18], 0, left, top, 0);
    for (s32 i = 0; i < pieces; i++)
        XSprite_DrawFrame(g_SpriteTable[18], 79, left, top + (cap.y1 - cap.y0) + i * piece_h, 0);
    XSprite_DrawFrame(g_SpriteTable[18], 0, left, top + h, 2);
    XSprite_DrawFrame(g_SpriteTable[18], 1, left, top - knob_y, 0);
}

s32 ScrollBar::Touch(u32 state, s32 x, s32 y)
{
    bool took = false;
    if (state) {
        s32 top = track.y0;
        if ((state & 1) && !dragging) {
            x -= cap.x1;
            if (x >= track.x0 && track.x1 >= x) {
                if (top <= y && y <= track.y1) {
                    s32 to = (content_height - h) * ((knob.y0 + knob.y1 >> 1) - (y - track.y0)) /
                        ((track.y1 - track.y0) - (knob.y1 - knob.y0));
                    dragging = true;
                    took = true;
                    last_y = y;
                    offset = to;
                    if (offset > 0)
                        offset = 0;
                    if (offset < h - content_height)
                        offset = h - content_height;
                    drag_start = offset;
                    drag = 0;
                }
            }
        }
        if (state & 2) {
            dragging = false;
            drag = 0;
            last_y = 0;
        }
        if (dragging) {
            drag = last_y + drag - y;
            last_y = y;
            offset = drag_start + drag * (content_height - h) / ((track.y1 - track.y0) - (knob.y1 - knob.y0));
            if (offset > 0)
                offset = 0;
            if (offset < h - content_height)
                offset = h - content_height;
        }
    }
    if (content_height != h)
        knob_y = offset * ((track.y1 - track.y0) - (knob.y1 - knob.y0)) / (content_height - h);
    else
        knob_y = 0;
    if (knob_y < (knob.y1 - knob.y0) - (track.y1 - track.y0))
        knob_y = (knob.y1 - knob.y0) - (track.y1 - track.y0);
    if (knob_y > 0)
        knob_y = 0;
    if (dragging)
        took = true;
    return took;
}

void ScrollBar::PrepareComponent(s32 height)
{
    content_height = height;
    MenuRect bounds = XSprite_RectFrame(g_SpriteTable[18], 0, 0, 0, 0);
    cap.Set(bounds);
    bounds = XSprite_RectFrame(g_SpriteTable[18], 1, 0, 0, 0);
    s32 left = cap.x0, top = cap.y0, right = cap.x1;
    knob.Set(bounds);
    track.x1 = right;
    track.x0 = left;
    track.y0 = top;
    track.y1 = h;
    bounds = XSprite_RectFrame(g_SpriteTable[18], 79, 0, 0, 0);
    s32 rest = h - (cap.y1 - cap.y0) * 2;
    if (rest <= 0) {
        pieces = 0;
    } else {
        piece_h = bounds.y1 - bounds.y0;
        pieces = rest / piece_h;
        if (rest % piece_h)
            pieces++;
    }
    track.Offset(x + w - bounds.x1, y);
    offset = 0;
    dragging = false;
}

ScrollBar::ScrollBar(s32 x, s32 y, s32 w, s32 h)
{
    this->x = x;
    this->y = y;
    this->w = w;
    this->h = h;
    piece_h = 0;
    offset = 0;
    dragging = false;
}
