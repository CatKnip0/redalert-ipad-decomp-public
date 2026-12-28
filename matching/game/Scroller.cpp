#include "menu.h"

void Scroller::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        SDKGraphics_setClip(gl, (const MenuClip *)&rect);
        DrawChildren(gl, x - scroll_x + dx, y - scroll_y + dy);
        SpriteBatch_SetClipRect(gl, 0, 0, g_ScreenWidth, g_ScreenHeight);
    }
}

Scroller::Scroller(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x82;
    content.x0 = 0;
    content.x1 = 0;
    content.y0 = 0;
    content.y1 = 0;
    last_x = 0;
    last_y = 0;
    scroll_y = 0;
    scroll_x = 0;
    dragging = 0;
}

Scroller *Scroller::Create(MenuManager *menus)
{
    return new Scroller(menus);
}

void Scroller::SetupLayout(InStream *in)
{
    s16 width = SDKInputStream_readShort(in);
    s16 height = SDKInputStream_readShort(in);
    rect.x0 = x;
    rect.y0 = y;
    rect.y1 = y + height;
    rect.x1 = x + width;
}

void Scroller::PrepareComponent()
{
    CBaseMenu::PrepareComponent();
    content.y1 = 0;
    content.y0 = 0;
    content.x1 = 0;
    content.x0 = 0;
    for (CBaseMenu *child = first_child; child; child = child->next)
        Rect_UnionInPlace(&content, &child->rect);
    s32 left = content.x0, top = content.y0;
    scroll_y = top;
    scroll_x = left;
}

static inline bool IsRelease(u32 state)
{
    return state == 2;
}

s32 Scroller::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled() || menu_manager->IsDelayed())
        return 0;
    bool held = false;
    if (dragging)
        held = true;
    if (!held) {
        if ((state == 1 || state == 4) && TouchInRect(rect, x, y)) {
            last_y = y;
            last_x = x;
            dragging = 1;
            return 1;
        }
    } else if (IsRelease(state)) {
        dragging = 0;
        return 1;
    } else if (state == 4) {
        s32 moved_y = y - last_y, moved_x = x - last_x;
        last_x = x;
        last_y = y;
        scroll_x -= moved_x;
        scroll_y -= moved_y;
        if (scroll_x > content.x1 - (rect.x1 - rect.x0))
            scroll_x = content.x1 - (rect.x1 - rect.x0);
        if (scroll_y > content.y1 - (rect.y1 - rect.y0))
            scroll_y = content.y1 - (rect.y1 - rect.y0);
        if (scroll_x < content.x0)
            scroll_x = content.x0;
        if (scroll_y < content.y0)
            scroll_y = content.y0;
        return 1;
    }
    return 0;
}


void Rect_UnionInPlace(MenuRect *rect, const MenuRect *other)
{
    rect->x0 = rect->x0 <= other->x0 ? rect->x0 : other->x0;
    rect->x1 = rect->x1 >= other->x1 ? rect->x1 : other->x1;
    rect->y0 = rect->y0 <= other->y0 ? rect->y0 : other->y0;
    rect->y1 = rect->y1 >= other->y1 ? rect->y1 : other->y1;
}

