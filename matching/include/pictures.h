// The pictures of the text: the font manager.
#ifndef MATCHING_PICTURES_H
#define MATCHING_PICTURES_H
#include "text.h"
#include "sprites.h"
#include "sdk.h"

#define FONT_SLOTS 20

struct CTextManager {
    CTextManager();
    virtual ~CTextManager();
    void Init(u32 mask, s32 language);
    void SetLanguage(s32 language);
    void LoadLanguage(s32 language);
    void LoadFont(const char *name, s32 slot);
    void LoadFonts(u32 mask);
    void LoadTexts(s32 language);
    void LoadLanguageFolder(s32 language);
    static TextStr *getString(s32 id, TextStr *to);

    Image *images[FONT_SLOTS];          // 0x04
    Image *pictures[FONT_SLOTS];        // 0x54: the one each font is drawn from
    Font *styles[FONT_SLOTS];           // 0xa4
    Font *fonts[FONT_SLOTS];            // 0xf4
};
#endif
