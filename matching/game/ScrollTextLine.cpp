// A paragraph of a scrolling text. A picture beside it, if it has one, pushes the first lines to the right.
#include "scroll.h"

extern "C" void *PMemCopy(void *to, const void *from, u32 size);
extern s32 g_LevelIndex;
#define MAX(a, b) ((a) > (b) ? (a) : (b))

MenuRect ScrollTextLine::GetBBox()
{
    return rect;
}

void ScrollTextLine::ChangePosition(s32 to_x, s32 to_y)
{
    x = to_x;
    y = to_y;
    if (decorator) {
        decorator->x = to_x - decorator->rect.x0;
        decorator->y = to_y - decorator->rect.y0;
    }
}

void ScrollTextLine::LoadMenu(InStream *in)
{
    CBaseMenu::LoadMenu(in);
    CBaseMenu *child = first_child;
    decorator = 0;
    for (s32 i = 0; i != child_count; i++) {
        if (child->template_id == 12) {
            decorator = (ScrollTextDecorator *)child;
            break;
        }
        child = child->next;
    }
    x = 0;
    y = 0;
}

void ScrollTextLine::SetupLayout(InStream *in)
{
    text_id = SDKInputStream_readShort(in);
    font = isIPad() ? SDKInputStream_readInt(in) : SDKInputStream_readShort(in);
    align = SDKInputStream_read(in);
    line_spacing = SDKInputStream_read(in);
}

void ScrollTextLine::SetupCommonLayout(InStream *in)
{
    child_count = (s8)SDKInputStream_read(in);
    menu_id = SDKInputStream_readShort(in);
    flags = SDKInputStream_read(in);
}

s32 ScrollTextLine::Update(u32 state, s32 x, s32 y)
{
    return CBaseMenu::Update(state, x, y);
}

ScrollTextLine::~ScrollTextLine()
{
    if (text) {
        delete text;
        text = 0;
    }
    if (beside_text) {
        delete beside_text;
        beside_text = 0;
    }
}

ScrollTextLine::ScrollTextLine(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 11;
    ve8 = 0;
    text = 0;
    line_spacing = -1;
    beside_text = 0;
    decorator = 0;
    align = 0;
}

CBaseMenu *ScrollTextLine::Clone()
{
    ScrollTextLine *copy = new ScrollTextLine(menu_manager);
    copy->text_id = text_id;
    copy->font = font;
    copy->align = align;
    copy->line_spacing = line_spacing;
    return copy;
}

CBaseMenu *ScrollTextLine::Create(MenuManager *menus)
{
    return new ScrollTextLine(menus);
}

void ScrollTextLine::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        s32 left = x - dx, top = y - dy, anchor;
        if (align == 0) {
            anchor = 1;
        } else if (align == 1) {
            anchor = 4;
            left += parent->w - 20;
        } else if (align == 2) {
            anchor = 2;
            left += parent->w - 20 >> 1;
        } else {
            anchor = 0;
        }
        s32 mode = gl->forced_mode;
        CTextManager_SetCurrentFont(g_TextManager, font);
        s32 spacing = SDKUtils_getLeadingSpacing();
        if (line_spacing > 0)
            SDKUtils_setLeadingSpacing(line_spacing);
        s32 height = SDKUtils_getLineSize();
        if (decorator) {
            DrawText(beside_text, beside, 1, beside[0], left + (decorator->GetBBox().Width() + 10), top, anchor);
            DrawText(text, lines, 1, lines[0], left + (decorator->GetBBox().Width() + 10), top + beside[0] * height, anchor);
        } else {
            DrawText(text, lines, 1, lines[0], left, top, anchor);
        }
        gl->forced_mode = mode;
        SDKUtils_setLeadingSpacing(spacing);
        DrawChildren(gl, dx, dy);
    }
}

void ScrollTextLine::PrepareComponent()
{
    switch (menu_id) {
    case 1502:
        text_id = menu_manager->GetVar(16);
        break;
    case 1903:
        if (g_LevelIndex == 13)
            text_id = 334;
        else if (g_LevelIndex == 18)
            text_id = 333;
        break;
    }
    s32 spacing = SDKUtils_getLeadingSpacing();
    CTextManager_SetCurrentFont(g_TextManager, font);
    if (text_id > 0) {
        if (text) {
            delete text;
            text = 0;
        }
        if (beside_text) {
            delete beside_text;
            beside_text = 0;
        }
        text = CTextManager_FetchText(text_id, 0);
        spacing = SDKUtils_getLeadingSpacing();
        if (line_spacing > 0)
            SDKUtils_setLeadingSpacing(line_spacing);
    }
    switch (menu_id) {
    case 1402:
        TextStr *version = text->replaceFirst("1.8.20");
        delete text;
        text = version;
        break;
    }
    if (text) {
        s32 height = SDKUtils_getLineSize();
        if (decorator) {
            MenuRect r;
            r = decorator->GetBBox();
            beside_text = text;
            SDKUtils_wrapString(text, lines, parent->w - r.Width() - 30, '|');
            s32 count = r.Height() / height;
            if (count > lines[0])
                count = lines[0];
            if (r.Height() != height * count && count < lines[0])
                count++;
            PMemCopy(beside, lines, count * 2 + 4);
            beside[0] = count;
            text = beside_text->substring(lines[count + 1], beside_text->length());
            SDKUtils_wrapString(text, lines, parent->w - r.Width() - 30, '|');
            if (text->length() <= 0)
                lines[0] = 0;
            rect.Set(MenuRect(0, parent->w - 20, 0, MAX(decorator->GetBBox().Height(), (lines[0] + beside[0]) * height)));
        } else {
            SDKUtils_wrapString(text, lines, parent->w - 20, '|');
            rect.Set(MenuRect(0, parent->w - 20, 0, lines[0] * height));
        }
        w = rect.x1;
        h = rect.y1 - rect.y0;
        if (decorator) {
            decorator->x = x - decorator->rect.x0;
            decorator->y = y - decorator->rect.y0;
        }
        if (text_id > 0)
            SDKUtils_setLeadingSpacing(spacing);
        CBaseMenu::PrepareComponent();
    }
}
