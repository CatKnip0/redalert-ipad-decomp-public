#include "menu.h"

bool RadioButton::CanBeSelected()
{
    return true;
}

s32 RadioButton::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled() || menu_manager->IsDelayed())
        return 0;
    if (state == 2 && TouchInRect(rect, x, y)) {
        Menu_FrontEndEvent(menu_manager, this);
        Select();
        return 1;
    }
    return 0;
}

void RadioButton::PrepareComponent()
{
    CTextManager_GetText(label_id, &label);
    CTextManager_GetText(chosen_label_id, &chosen_label);
}

void RadioButton::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    frame = SDKInputStream_read(in);
    label_id = SDKInputStream_readShort(in);
    chosen_frame = SDKInputStream_read(in);
    chosen_label_id = SDKInputStream_readShort(in);
    parent->focused = parent->first_child;
    XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
    s32 top = g_FrameBounds.y0, bottom = g_FrameBounds.y1, right = g_FrameBounds.x1, left = g_FrameBounds.x0;
    rect.y0 = top;
    rect.x0 = left;
    rect.x1 = right;
    rect.y1 = bottom;
    rect.Offset(x, y);
}

RadioButton::RadioButton(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x80;
    frame = 0;
    label_id = -1;
    chosen_frame = 0;
    chosen_label_id = -1;
}

RadioButton *RadioButton::Create(MenuManager *menus)
{
    return new RadioButton(menus);
}

// The focused child of the parent is the chosen one. The frames of the two difficulty buttons follow the difficulty.
void RadioButton::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (!IsVisible())
        return;
    s32 shown = chosen_frame;
    TextStr *caption = &chosen_label;
    if (this == parent->focused) {
        shown = frame;
        caption = &label;
    }
    switch ((u32)g_Difficulty) {
    case 0:
        if (menu_id == 325) {
            frame = 98;
            chosen_frame = 99;
        }
        if (menu_id == 326) {
            frame = 98;
            chosen_frame = 99;
        }
        break;
    case 1:
        if (menu_id == 325)
            chosen_frame = 98;
        if (menu_id == 326) {
            frame = 98;
            chosen_frame = 99;
        }
        break;
    case 2:
        if (menu_id == 325)
            chosen_frame = 98;
        if (menu_id == 326)
            chosen_frame = 98;
        break;
    }
    if (!IsEnabled()) {
        *(s32 *)((u8 *)gl + 0x5038) = 0xf;
        SDKGraphics_color(gl, 128, 128, 128, 255);
    }
    XSprite_DrawFrame(g_SpriteTable[sprite], shown, x, y, 0);
    if (!IsEnabled())
        *(s32 *)((u8 *)gl + 0x5038) = 0;
    s32 mode = *(s32 *)((u8 *)gl + 0x5038);
    CTextManager_SetCurrentFont(g_TextManager, 8);
    SDKUtils_drawString(caption, (rect.x0 + rect.x1) >> 1, y, 10);
    *(s32 *)((u8 *)gl + 0x5038) = mode;
}

