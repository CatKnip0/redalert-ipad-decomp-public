// The fonts and the loading of the texts, and the choice of a text style.
#include "pictures.h"

extern "C" s32 _PStrLen(const char *text) __attribute__((pure));
extern "C" void _PStrCpy(char *to, const char *from);
extern "C" char *_PStrRChr(const char *text, s32 c);
extern "C" s32 _PStrCmp(const char *a, const char *b) __attribute__((pure));
extern "C" void *_PMemCopy(void *to, const void *from, s32 size);
extern "C" void *_PMemSet(void *to, s32 value, s32 size);
extern "C" __SIZE_TYPE__ strlen(const char *text);
extern "C" void *malloc(__SIZE_TYPE__ size);
extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);
extern "C" void free(void *block);

CTextManager *g_TextManager;
const char *g_FontFiles[FONT_SLOTS] = {
    "fonts/font_big.pvr",
    "fonts/font_small.pvr",
    "fonts/font_messages.pvr",
    "fonts/font_screen_title.pvr",
    "fonts/font_hud.pvr",
    "fonts/font_hud_grey.pvr",
    "fonts/font_mainmenu.pvr",
    "fonts/font_mainmenu_white.pvr",
    "fonts/font_mainmenu_grey.pvr",
    "fonts/font_mainmenu_caps.pvr",
    "fonts/font_mainmenu_caps_white.pvr",
    "fonts/japanese/font_hud.pvr",
    "fonts/japanese/font_mainmenu.pvr",
    "fonts/japanese/font_messages.pvr",
    "fonts/font_copyright.pvr",
    "fonts/font_mainmenu_empire.pvr",
    "fonts/font_messages_empire.pvr",
    "fonts/font_screen_title_empire.pvr",
    "fonts/font_messages_briefing.pvr",
    "fonts/font_messages_empire_briefing.pvr",
};
static const u32 g_StyleColours[] = {
    0xffffffff, 0xffd3a09f, 0xffffffff, 0xffffffff, 0xfffed530, 0xff908f8f, 0xfff6be33, 0xffffffff,
    0xff8e8e8e, 0xfff6be33, 0xffffffff,
};
extern s32 g_MenuThemeFlag;
extern s32 g_CustomMapIndex;
extern u32 g_CustomMapCount;
extern const char **g_CustomMapFolders;
extern TextStr ***g_CustomMapTitles;            // of each map, in each language

static const char g_FolderRoot[] = "texts/";
static const char g_FolderHeader[] = "/hdr";

Font *SDKUtils_loadFont(Image *image, const s8 *data);
Image *SDKInputStream_loadImageObject(const char *path);
s32 SDKUtils_loadTextHeader(const s8 *data);
u16 SDKUtils_loadStringsChunk(s32 group);
u16 Text_LoadChunkFile(s32 group, s32 folder);
bool SDKUtils_setCurrentLanguage(s32 language);
void SDKUtils_setGraphics(SDKGraphics *graphics);
void SDKUtils_setFont(Font *font);
s32 SDKUtils_getCurrentLanguage();
s32 Utils_LeastSignifiantOneBitPosition(u32 bits);

void Text_DestroyManager()
{
    if (g_TextManager) {
        delete g_TextManager;
        g_TextManager = 0;
    }
}

void CTextManager::SetLanguage(s32 language)
{
    SDKUtils_setCurrentLanguage(language);
    SDKUtils_loadStringsChunk(1);
}

void CTextManager::LoadLanguage(s32 language)
{
    SDKUtils_setCurrentLanguage(language);
    Text_LoadChunkFile(1, g_CustomMapIndex);
}

void CTextManager::LoadFont(const char *name, s32 slot)
{
    s32 length = _PStrLen(name);
    char *path = new char[length + _PStrLen(".rff") + 1];
    _PStrCpy(path, name);
    char *dot = _PStrRChr(path, '.');
    if (!dot) dot = path + _PStrLen(name);
    _PStrCpy(dot, ".rff");

    InStream in(path);
    s32 size = in.available();
    s8 *data = new s8[size];
    in.read(data, 0, size);

    if (_PStrCmp(name, "fonts/japanese/font_messages.pvr") == 0) {
        pictures[slot] = images[12];
    } else if (_PStrCmp(name, "fonts/font_mainmenu.pvr") == 0) {
        if (!images[slot]) images[slot] = SDKInputStream_loadImageObject("fonts/font_mainmenu.pvr");
        if (!images[15]) images[15] = SDKInputStream_loadImageObject("fonts/font_mainmenu_empire.pvr");
        if (g_MenuThemeFlag) pictures[slot] = images[15];
        else pictures[slot] = images[6];
    } else if (_PStrCmp(name, "fonts/font_messages.pvr") == 0) {
        if (!images[slot]) images[slot] = SDKInputStream_loadImageObject("fonts/font_messages.pvr");
        if (!images[16]) images[16] = SDKInputStream_loadImageObject("fonts/font_messages_empire.pvr");
        if (g_MenuThemeFlag) pictures[slot] = images[16];
        else pictures[slot] = images[2];
    } else if (_PStrCmp(name, "fonts/font_screen_title.pvr") == 0) {
        if (!images[slot]) images[slot] = SDKInputStream_loadImageObject("fonts/font_screen_title.pvr");
        if (!images[17]) images[17] = SDKInputStream_loadImageObject("fonts/font_screen_title_empire.pvr");
        if (g_MenuThemeFlag) pictures[slot] = images[17];
        else pictures[slot] = images[3];
    } else if (_PStrCmp(name, "fonts/font_messages_briefing.pvr") == 0) {
        if (!images[slot]) images[slot] = SDKInputStream_loadImageObject("fonts/font_messages_briefing.pvr");
        if (!images[19]) images[19] = SDKInputStream_loadImageObject("fonts/font_messages_empire_briefing.pvr");
        if (g_MenuThemeFlag) pictures[slot] = images[19];
        else pictures[slot] = images[18];
    } else {
        if (!images[slot]) images[slot] = SDKInputStream_loadImageObject(name);
        pictures[slot] = images[slot];
    }

    if (fonts[slot]) {
        delete fonts[slot];
        fonts[slot] = 0;
    }
    styles[slot] = fonts[slot] = SDKUtils_loadFont(pictures[slot], data);
    if (path) delete[] path;
    if (data) delete[] data;
    in.close();
}

void CTextManager::LoadFonts(u32 mask)
{
    s32 bit = 1;
    for (s32 i = 0; i < FONT_SLOTS; i++, bit <<= 1)
        if (mask & bit)
            LoadFont(g_FontFiles[i], i);
}

void CTextManager::LoadTexts(s32 language)
{
    InStream in("texts/generated/hdr");
    s32 size = in.available();
    s8 *data = new s8[size];
    in.read(data, 0, size);
    SDKUtils_loadTextHeader(data);
    if (data) delete[] data;
    in.close();
    SetLanguage(language);
}

void CTextManager::Init(u32 mask, s32 language)
{
    for (s32 i = 0; i < FONT_SLOTS; i++) {
        images[i] = 0;
        fonts[i] = 0;
    }
    LoadTexts(language);
    LoadFonts(mask);
}

void CTextManager::LoadLanguageFolder(s32 language)
{
    const char *name = g_CustomMapFolders[g_CustomMapIndex];
    s32 length = strlen(name);
    char *path = (char *)malloc(length + 12);
    memset(path, 0, length + 12);
    _PMemCopy(path, g_FolderRoot, 6);
    _PMemCopy(path + 6, name, length);
    _PMemCopy(path + 6 + length, g_FolderHeader, 4);

    InStream in(path);
    s32 size = in.available();
    free(path);
    s8 *data = new s8[size];
    in.read(data, 0, size);
    SDKUtils_loadTextHeader(data);
    if (data) delete[] data;
    in.close();
    LoadLanguage(language);

    TextStr *text = getString(0, 0);
    TextStr **title = &g_CustomMapTitles[g_CustomMapIndex][language];
    *title = new TextStr(text->length(), text->getEncoding());
    (*title)->setLength(0);
    (*title)->Append(text);
    delete text;
    char *buffer = (char *)malloc(0x100);
    g_CustomMapTitles[g_CustomMapIndex][language]->toString(buffer, 0x100);
}

CTextManager::~CTextManager()
{
    for (s32 i = 0; i < FONT_SLOTS; i++) {
        if (images[i]) {
            delete images[i];
            images[i] = 0;
        }
        if (fonts[i]) {
            delete fonts[i];
            fonts[i] = 0;
        }
    }
}

inline CTextManager::CTextManager()
{
    _PMemSet(pictures, 0, sizeof pictures);
    _PMemSet(styles, 0, sizeof styles);
}

static inline void setColor(SDKGraphics *graphics, u32 value)
{
    if (value == graphics->colour) return;
    graphics->flush();
    graphics->colour = value;
}

void CTextManager_SetCurrentFont(CTextManager *manager, u32 style)
{
    if (style & 0x732) {
        SDKGraphics *graphics = g_MIDlet->GetCanvas()->GetGraphics();
        graphics->forced_mode = 15;
        setColor(graphics, g_StyleColours[Utils_LeastSignifiantOneBitPosition(style)]);
    } else {
        g_MIDlet->GetCanvas()->GetGraphics()->forced_mode = 0;
    }
    if (SDKUtils_getCurrentLanguage() == 5) {
        if (style & 0x32) style = 0x800;
        else if (style & 0x7c0) style = 0x1000;
        else if (style & 0x4000c) style = 0x2000;
    }
    if (style & 0x32) style = 0x10;
    else if (style & 0x780) style = 0x80;
    for (s32 i = 0, bit = 1; bit; i++, bit <<= 1)
        if (style & bit) {
            SDKUtils_setFont(manager->styles[i]);
            break;
        }
}

void CTextManager_CreateInstance(u32 mask, s32 language)
{
    g_TextManager = new CTextManager;
    g_TextManager->Init(mask, language);
    SDKUtils_setGraphics(g_MIDlet->GetCanvas()->GetGraphics());
}
