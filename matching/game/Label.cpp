#include "menu.h"

void SDKUtils_drawString(const TextStr *text, s32 x, s32 y, s32 align);
void SDKGraphics_drawRect(GLES *gl, s32 x, s32 y, s32 w, s32 h);
void CTextManager_SetCurrentFont(struct CTextManager *manager, s32 font);
s32 SDKUtils_getStringSize(const TextStr *text);
s32 SDKUtils_getLineSize();
extern CTextManager *g_TextManager;

s32 Label::Update(u32 state, s32 x, s32 y)
{
    if (IsVisible() && IsEnabled())
        menu_manager->IsDelayed();
    return 0;
}

void Label::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        SDKUtils_drawString(&text, dx + x, dy + y, (s8)align);
        SDKGraphics_color(gl, 0, 255, 0, 255);
        SDKGraphics_drawRect(gl, dx + rect.x0, dy + rect.y0, rect.x1 - rect.x0, rect.y1 - rect.y0);
    }
}

void Label::SetupLayout(InStream *in)
{
    label_id = SDKInputStream_readShort(in);
    font = SDKInputStream_readShort(in);
    align = SDKInputStream_read(in);
}

Label::Label(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x85;
    label_id = -1;
    font = 0;
    align = 0;
}

Label *Label::Create(MenuManager *menus)
{
    return new Label(menus);
}

CBaseMenu *Label::Clone()
{
    Label *copy = new Label(menu_manager);
    copy->CopyBaseFields(this);
    copy->label_id = label_id;
    copy->font = font;
    copy->align = align;
    return copy;
}

void Label::PrepareComponent()
{
    if (label_id != -1)
        CTextManager_GetText(label_id, &text);
    CTextManager_SetCurrentFont(g_TextManager, font);
    s32 width = SDKUtils_getStringSize(&text);
    s32 height = SDKUtils_getLineSize();
    rect = MenuRect(0, width, 0, height);
    if (align & 2) {
        rect.x0 -= rect.x1 >> 1;
        rect.x1 += rect.x0;
    } else if (align & 4) {
        rect.x0 -= rect.x1;
        rect.x1 += rect.x0;
    }
    if (align & 0x10) {
        rect.y0 -= rect.y1 >> 1;
        rect.y1 -= rect.y1 >> 1;
    } else if (align & 0x20) {
        rect.Offset(0, -rect.y1);
    }
    rect.Offset(x, y);
}

