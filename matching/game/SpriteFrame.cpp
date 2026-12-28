#include "menu.h"

s32 SpriteFrame::Update(u32 state, s32 x, s32 y)
{
    if (IsVisible() && IsEnabled())
        menu_manager->IsDelayed();
    return 0;
}

void SpriteFrame::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible())
        XSprite_DrawFrame(g_SpriteTable[sprite], frame, dx + x, dy + y, 0);
}

void SpriteFrame::PrepareComponent()
{
    XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
    s32 top = g_FrameBounds.y0, bottom = g_FrameBounds.y1, right = g_FrameBounds.x1, left = g_FrameBounds.x0;
    rect.y0 = top;
    rect.x0 = left;
    rect.x1 = right;
    rect.y1 = bottom;
    rect.Offset(x, y);
}

void SpriteFrame::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    frame = SDKInputStream_read(in);
}

SpriteFrame::SpriteFrame(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x84;
    sprite = -1;
    frame = -1;
}

CBaseMenu *SpriteFrame::Clone()
{
    SpriteFrame *copy = new SpriteFrame(menu_manager);
    copy->CopyBaseFields(this);
    copy->sprite = sprite;
    copy->frame = frame;
    return copy;
}

SpriteFrame *SpriteFrame::Create(MenuManager *menus)
{
    return new SpriteFrame(menus);
}

