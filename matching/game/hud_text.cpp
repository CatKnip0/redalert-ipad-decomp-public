// Drawing a text or a text by its number, and the side the menus show.
#include "types.h"

#include "text.h"
class CTextManager { public: static TextStr *getString(s32 id, TextStr *to); };
void SDKUtils_drawString(TextStr *text, s32 x, s32 y, s32 flags);
s16 *SDKUtils_wrapString(TextStr *text, s16 *lines, s32 width, u16 newline);
s32 SDKUtils_getLineSize();
void DrawText(TextStr *text, const s16 *lines, s32 first, s32 count, s32 x, s32 y, s32 anchor);
s32 g_LevelStoreUnknown103838;

// Returns the height of the text. Anchor 0 sets it in the middle of the box, if it is not too high for it.
s32 CTextManager_DrawWrappedText(CTextManager *manager, s32 id, s32 x, s32 y, s32 width, s32 height, s32 anchor)
{
    s32 tall = 0;
    TextStr *text = CTextManager::getString(id, 0);
    if (text) {
        s16 lines[64];
        SDKUtils_wrapString(text, lines, width, '|');
        tall = lines[0] * SDKUtils_getLineSize();
        if (anchor == 0) {
            s32 spare = (height - tall) / 2;
            if (spare < 0)
                spare = 0;
            y += spare;
        }
        DrawText(text, lines, 1, lines[0], x, y, anchor);
        delete text;
    }
    return tall;
}

void CTextManager_DrawText(CTextManager *manager, TextStr *text, s32 x, s32 y, s32 flags)
{
    if (!text)
        return;
    if (!text->rep->data)
        return;
    SDKUtils_drawString(text, x, y, flags);
}

void CTextManager_DrawText(CTextManager *manager, s32 id, s32 x, s32 y, s32 flags)
{
    TextStr *text = CTextManager::getString(id, 0);
    SDKUtils_drawString(text, x, y, flags);
    delete text;
}

void Level_UpdateLOD(s32 faction)
{
    g_LevelStoreUnknown103838 = faction;
}
