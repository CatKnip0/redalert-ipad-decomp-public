#include "menu.h"

void Slider::PrepareComponent()
{
    value = menu_manager->SliderFieldForId(this);
}

void Slider::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    back_frame = SDKInputStream_read(in);
    fill_frame = SDKInputStream_read(in);
    knob_frame = SDKInputStream_read(in);
    horizontal = SDKInputStream_read(in);
    margin = SDKInputStream_read(in);
    XSprite_RectFrame(g_SpriteTable[sprite], back_frame, 0, 0, 0);
    s32 top = g_FrameBounds.y0, bottom = g_FrameBounds.y1, right = g_FrameBounds.x1, left = g_FrameBounds.x0;
    rect.y0 = top;
    rect.x0 = left;
    rect.x1 = right;
    rect.y1 = bottom;
    rect.Offset(x, y);
    value = 0x10000;
}

Slider::Slider(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x81;
    back_frame = -1;
    fill_frame = -1;
    knob_frame = -1;
    horizontal = 0;
    margin = 0;
    dragging = 0;
}

Slider *Slider::Create(MenuManager *menus)
{
    return new Slider(menus);
}

// The margin is left out at both ends of the bar.
void Slider::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (!IsVisible())
        return;
    MenuRect bar = rect;
    s32 side, end;
    if (!horizontal) {
        side = 0;
        end = -margin;
    } else {
        side = -margin;
        end = 0;
    }
    bar.x0 -= side;
    bar.x1 += side;
    bar.y0 -= end;
    bar.y1 += end;
    if (!horizontal) {
        XSprite_DrawFrame(g_SpriteTable[sprite], back_frame, x, y, 0);
        s32 at = bar.y0 + (value * (bar.y1 - bar.y0) >> 16);
        SDKGraphics_setClip(gl, (const MenuClip *)&bar);
        XSprite_DrawFrame(g_SpriteTable[sprite], fill_frame, x, at, 0);
        SpriteBatch_SetClipRect(gl, 0, 0, g_ScreenWidth, g_ScreenHeight);
        XSprite_DrawFrame(g_SpriteTable[sprite], knob_frame, x, at, 0);
    } else {
        s32 at = bar.x0 + (value * (bar.x1 - bar.x0) >> 16);
        XSprite_DrawFrame(g_SpriteTable[sprite], back_frame, x, y, 0);
        SDKGraphics_flush(gl);
        SpriteBatch_SetClipRect(gl, 0, bar.y0, at, bar.y1);
        XSprite_DrawFrame(g_SpriteTable[sprite], fill_frame, x, y, 0);
        SDKGraphics_flush(gl);
        SpriteBatch_SetClipRect(gl, 0, 0, g_ScreenWidth, g_ScreenHeight);
        MenuRect knob = XSprite_RectFrame(g_SpriteTable[sprite], knob_frame, 0, 0, 0);
        XSprite_DrawFrame(g_SpriteTable[sprite], knob_frame, at - (knob.x1 - knob.x0) / 2, y, 0);
    }
}

static inline s32 ClampFraction(s32 to)
{
    if (to < 0)
        return 0;
    if (to > 0xffff)
        return 0x10000;
    return to;
}

s32 Slider::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled() || menu_manager->IsDelayed())
        return 0;
    s32 used = 0;
    bool held = false;
    if (dragging)
        held = true;
    if ((held && (state == 4 || state == 2)) || (!held && (state == 1 || state == 4) && TouchInRect(rect, x, y))) {
        MenuRect bar = rect;
        if (!horizontal) {
            s32 end = -margin;
            bar.y0 -= end;
            bar.y1 += end;
            s32 to = ClampFraction(((y - bar.y0) << 16) / (bar.y1 - bar.y0));
            if (value != to) {
                value = to;
                Menu_OptionsEvent(menu_manager, this, to);
            }
            Scroller *list = (Scroller *)parent->FindFirstChild(0x82, 0x8001);
            if (list) {
                s32 length = list->content.y1 - list->content.y0;
                s32 shown = list->rect.y1 - list->rect.y0;
                if (length > shown)
                    list->scroll_y = value * (length - shown) >> 16;
                else {
                    list->scroll_y = 0;
                    value = 0;
                }
            }
        } else {
            s32 side = -margin;
            bar.x0 -= side;
            bar.x1 += side;
            s32 to = ClampFraction(((x - bar.x0) << 16) / (bar.x1 - bar.x0));
            if (value != to) {
                value = to;
                Menu_OptionsEvent(menu_manager, this, to);
            }
        }
        if (state == 1 || (!dragging && state == 4))
            dragging = 1;
        else if (state == 2)
            dragging = 0;
        used = 1;
    }
    return used;
}

