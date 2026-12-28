// Loads the title of every custom map in every language.
#include "pictures.h"

extern CTextManager *g_TextManager;
s32 g_CustomMapIndex;
u32 g_CustomMapCount;

void Text_LoadAllLanguageFolders()
{
    for (u32 i = 0; i < g_CustomMapCount; i++) {
        g_CustomMapIndex = i;
        g_TextManager->LoadLanguageFolder(0);
        g_TextManager->LoadLanguageFolder(1);
        g_TextManager->LoadLanguageFolder(2);
        g_TextManager->LoadLanguageFolder(3);
        g_TextManager->LoadLanguageFolder(4);
        g_TextManager->LoadLanguageFolder(5);
    }
    g_CustomMapIndex = 0;
}
