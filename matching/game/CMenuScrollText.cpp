// A text in a frame of its own size, moved line by line.
#include "scroll.h"

bool CMenuScrollText::CanBeSelected()
{
    return true;
}

CMenuScrollText::~CMenuScrollText()
{
    delete text;
}

CMenuScrollText::CMenuScrollText(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 7;
    w = 0;
    h = 0;
    label_id = -1;
    line_spacing = 0;
    flags = 0;
    text = 0;
    first_line = -1;
}

CMenuScrollText *CMenuScrollText::Create(MenuManager *menus)
{
    return new CMenuScrollText(menus);
}

void CMenuScrollText::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible() && text->length()) {
        s16 left = x, top = y;
        s32 mode = gl->forced_mode;
        CTextManager_SetCurrentFont(g_TextManager, font);
        if (!IsEnabled()) {
            gl->forced_mode = 15;
            SDKGraphics_color(gl, 128, 128, 128, 255);
        }
        s32 spacing = SDKUtils_getLeadingSpacing();
        if (line_spacing != -1)
            SDKUtils_setLeadingSpacing(line_spacing);
        if ((lines[0] - first_line) * SDKUtils_getLineSize() < h) {
            first_line--;
            if (first_line < 0)
                first_line = 0;
        }
        s8 count = h / SDKUtils_getLineSize();
        if (count > lines[0] - first_line)
            count = lines[0] - first_line;
        DrawText(text, lines, first_line + 1, count, left - dx, top - dy, 1);
        SDKUtils_getLineSize();
        SDKUtils_getLineSize();
        gl->forced_mode = mode;
        if (!IsEnabled())
            gl->forced_mode = 0;
        SDKUtils_setLeadingSpacing(spacing);
    }
}

void CMenuScrollText::PrepareComponent()
{
    if (text) {
        delete text;
        text = 0;
    }
    if (label_id >= 0)
        text = CTextManager_FetchText(label_id, 0);
    else
        text = new TextStr("");
    GLES *gl = g_App->canvas->gl;
    s32 mode = gl->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, font);
    SDKUtils_wrapString(text, lines, w, '|');
    gl->forced_mode = mode;
    s32 spacing = SDKUtils_getLeadingSpacing();
    if (line_spacing > 0)
        SDKUtils_setLeadingSpacing(line_spacing);
    s32 height = lines[0] * SDKUtils_getLineSize();
    if (height > h)
        height = h;
    rect.x1 = w;
    rect.y1 = height;
    rect.Offset(x, y);
    SDKUtils_setLeadingSpacing(spacing);
}

void CMenuScrollText::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
    label_id = SDKInputStream_readShort(in);
    line_spacing = SDKInputStream_read(in);
    first_line = 0;
    if (isIPad())
        font = SDKInputStream_readInt(in);
    else
        font = SDKInputStream_readShort(in);
    lines[0] = 0;
    if (text) {
        delete text;
        text = 0;
    }
    if (label_id >= 0)
        text = CTextManager_FetchText(label_id, 0);
    else
        text = new TextStr("");
    GLES *gl = g_App->canvas->gl;
    s32 mode = gl->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 1);
    SDKUtils_wrapString(text, lines, w, '|');
    gl->forced_mode = mode;
}

#define POINT_IN_RECT(x, y, r) \
    CRedAlert3_collPointBox(x, y, (s16)(r).x0 - 2, (s16)(r).y0 - 2, (s16)((r).x1 - (r).x0) + 4, (s16)((r).y1 - (r).y0) + 4)

// The up and down areas are both the bounds measured last, of whatever picture that was.
s32 CMenuScrollText::Update(u32 state, s32 x, s32 y)
{
    if (SDKCanvas_isNewKeyPressed(0x8002) && first_line + 1 < lines[0])
        first_line++;
    if (SDKCanvas_isNewKeyPressed(0x201) && first_line > 0)
        first_line--;
    if (first_line > 0 && POINT_IN_RECT(x, y, g_FrameBounds) && first_line > 0)
        first_line--;
    if ((lines[0] - first_line) * SDKUtils_getLineSize() > h + SDKUtils_getLineSize() && POINT_IN_RECT(x, y, g_FrameBounds) &&
            first_line + 1 < lines[0])
        first_line++;
    return 0;
}
