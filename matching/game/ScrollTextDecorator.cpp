#include "menu.h"

MenuRect ScrollTextDecorator::GetBBox()
{
    return rect;
}

void ScrollTextDecorator::PrepareComponent()
{
    XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
    rect.x0 = g_FrameBounds.x0;
    rect.y0 = g_FrameBounds.y0;
    rect.x1 = g_FrameBounds.x1;
    rect.y1 = g_FrameBounds.y1;
}

void ScrollTextDecorator::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    frame = SDKInputStream_read(in);
    v44 = SDKInputStream_read(in);
}

void ScrollTextDecorator::SetupCommonLayout(InStream *in)
{
    child_count = (s8)SDKInputStream_read(in);
    menu_id = SDKInputStream_readShort(in);
    flags = SDKInputStream_read(in);
}

void ScrollTextDecorator::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        XSprite_DrawFrame(g_SpriteTable[sprite], frame, x - dx, y - dy, 0);
        DrawChildren(gl, dx, dy);
    }
}

s32 ScrollTextDecorator::Update(u32 state, s32 x, s32 y)
{
    return CBaseMenu::Update(state, x, y);
}

ScrollTextDecorator::~ScrollTextDecorator()
{
}

ScrollTextDecorator::ScrollTextDecorator(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0xc;
}

ScrollTextDecorator *ScrollTextDecorator::Create(MenuManager *menus)
{
    return new ScrollTextDecorator(menus);
}
