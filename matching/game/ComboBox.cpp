#include "menu.h"

void ComboBox::PrepareComponent()
{
}

void ComboBox::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        CBaseMenu *child = first_child;
        for (s32 i = 0; i != child_count; i++) {
            if (active_child == i)
                break;
            child = child->next;
        }
        child->Draw(gl, dx, dy);
    }
}

void ComboBox::SelectItem(s32 which)
{
    active_child = which;
}

void ComboBox::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
}

ComboBox::~ComboBox()
{
}

ComboBox::ComboBox(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x36;
    active_child = 0;
}

ComboBox *ComboBox::Create(MenuManager *menus)
{
    return new ComboBox(menus);
}
