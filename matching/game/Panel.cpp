// A menu panel that slides open.
#include "menu.h"
#include "gles.h"

void Panel::PrepareComponent()
{
    if (g_PanelAnimDisabled)
        flags &= ~MENU_PANEL_SLIDES;
    open_percent = !(flags & MENU_PANEL_SLIDES) ? 100 : 0;
    CBaseMenu::PrepareComponent();
}

void Panel::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
    expand_from = SDKInputStream_read(in);
}

void Panel::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (!IsVisible())
        return;
    if (g_PanelAnimDisabled) {
        flags |= MENU_PANEL_SLIDES;
        open_percent = 0;
    }
    s16 at_x = x, at_y = y;
    u8 percent = open_percent;
    s16 size_x = w, size_y = h;
    MenuClip clip = SDKGraphics_getClip(gl);
    if (flags & MENU_PANEL_SLIDES) {
        s32 left = at_x - dx;
        s32 top = at_y - dy;
        s32 width = percent * size_x / 100;
        u8 opened = open_percent;
        s32 height = size_y * percent / 100;
        s32 px = left;
        s32 py = top;
        if (opened != 100) {
            u8 from = expand_from;
            if (from & 1 && from == 1)
                height = h;
            if (from & 2) {
                px = w - width + left;
                if (from == 2)
                    height = h;
            }
            if (from & 4) {
                if (from == 4)
                    width = w;
            }
            if (from & 8) {
                py = top + h - height;
                if (from == 8)
                    width = w;
            }
            if (from & 0x10) {
                if (!(from & 3))
                    px = left + (w - w * open_percent / 100) / 2;
                if (!(from & 0xc))
                    py = top + (h - h * open_percent / 100) / 2;
                if ((from & 3) == 3) {
                    height = h;
                    py = top;
                    width = w * open_percent / 100;
                    px = left + (w - width) / 2;
                }
            }
        }
        if (g_PanelAnimDisabled) {
            open_percent = 0;
            SpriteBatch_SetClipRect(gl, px, py, width, height);
        } else if (open_percent != 100) {
            SpriteBatch_SetClipRect(gl, px, py, width, height);
        }
    }
    DrawChildren(gl, dx, dy);
    SDKGraphics_setClip(gl, &clip);
}

s32 Panel::Update(u32 state, s32 x, s32 y)
{
    s32 result = 0;
    if (open_percent == 100)
        result = CBaseMenu::Update(state, x, y);
    if (flags & MENU_PANEL_SLIDES) {
        open_percent += 10;
        if (open_percent > 100)
            open_percent = 100;
    } else {
        open_percent = 100;
    }
    return result;
}

Panel::~Panel()
{
}

Panel::Panel(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 9;
}

Panel *Panel::Create(MenuManager *menus)
{
    return new Panel(menus);
}

void Panel::Disable()
{
    CBaseMenu *child = first_child;
    for (s32 i = 0; i < child_count; i++) {
        child->Disable();
        child = child->next;
    }
    CBaseMenu::Disable();
}

void Panel::Enable()
{
    CBaseMenu *child = first_child;
    for (s32 i = 0; i < child_count; i++) {
        child->Enable();
        child = child->next;
    }
    CBaseMenu::Enable();
}
