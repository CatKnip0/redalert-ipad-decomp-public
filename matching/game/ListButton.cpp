// A button that hands its touches to the list it is in, and the buttons built on it.
#include "menu.h"

s32 ListButton::SelectComponent(CBaseMenu *item)
{
    return Menu_FrontEndEvent(menu_manager, this);
}

void ListButton::PrepareComponent()
{
    MenuButton::PrepareComponent();
}

void ListButton::SetupLayout(InStream *in)
{
    MenuButton::SetupLayout(in);
}

ListButton::~ListButton()
{
}

ListButton::ListButton(MenuManager *menus) : MenuButton(menus)
{
    template_id = 0x33;
}

CBaseMenu *ListButton::Clone()
{
    ListButton *copy = new ListButton(menu_manager);
    copy->child_count = child_count;
    copy->x = x;
    copy->y = y;
    copy->menu_id = menu_id;
    copy->flags = flags;
    copy->sprite = sprite;
    copy->frame = frame;
    copy->text_id = text_id;
    copy->font = font;
    XSprite_RectFrame(g_SpriteTable[copy->sprite], copy->frame, 0, 0, 0);
    copy->rect.y1 = g_FrameBounds.y1;
    copy->rect.x1 = g_FrameBounds.x1;
    copy->rect.x0 = g_FrameBounds.x0;
    copy->rect.y0 = g_FrameBounds.y0;
    copy->rect.Offset(copy->x, copy->y);
    return copy;
}

ListButton *ListButton::Create(MenuManager *menus)
{
    return new ListButton(menus);
}
