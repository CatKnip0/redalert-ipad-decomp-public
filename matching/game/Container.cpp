#include "menu.h"

void Container::SetupLayout(InStream *in)
{
}

void Container::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible())
        DrawChildren(gl, dx + x, dy + y);
}

s32 Container::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled() || menu_manager->IsDelayed())
        return 0;
    return CBaseMenu::Update(state, x, y);
}

void Container::PrepareComponent()
{
    CBaseMenu::PrepareComponent();
    CBaseMenu *child = first_child;
    if (child) {
        rect.y1 = 0xc0000000;
        rect.y0 = 0x40000000;
        rect.x1 = 0xc0000000;
        rect.x0 = 0x40000000;
        for (CBaseMenu *at = first_child; at; at = at->next)
            Rect_UnionInPlace(&rect, &at->rect);
        rect.Offset(x, y);
    }
}

Container::Container(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x83;
}

CBaseMenu *Container::Clone()
{
    Container *copy = new Container(menu_manager);
    copy->CopyBaseFields(this);
    return copy;
}

Container *Container::Create(MenuManager *menus)
{
    return new Container(menus);
}

