// A test page: every text of the game with its key, from the texts' own list.
#include "scroll.h"
#include "pfile.h"

extern "C" void *PMemSet(void *to, s32 value, u32 size);
extern "C" void *memset(void *to, s32 value, u32 size);

void MTFScrollText::PrepareComponent()
{
    child_count = 1766;
    ScrollText::PrepareComponent();
}

void GetNextLabel(PFile *file, char *line)
{
    PMemSet(line, 0, 80);
    for (s32 i = 0; i < 80; i++) {
        file->Read(line + i, 1);
        if (line[i] == '\n')
            return;
    }
}

void MTFScrollText::SetupLayout(InStream *in)
{
    ScrollText::SetupLayout(in);
    PFile file;
    file.Open("texts/chunk_config.txt", 1);
    char key[80] = {};
    GetNextLabel(&file, key);
    GetNextLabel(&file, key);
    GetNextLabel(&file, key);
    if (menu_id == 0x8000) {
        for (s32 i = 1; i < 884; i++) {
            ScrollTextLine *title = (ScrollTextLine *)ScrollTextLine::Create(menu_manager);
            title->text_id = -1;
            title->font = 64;
            title->x = 10;
            title->y = 10;
            AddChild(title);
            title->Enable();
            title->Show();
            if (title->text) {
                delete title->text;
                title->text = 0;
            }
            AddChild(title);
            title->Enable();
            title->Show();
            GetNextLabel(&file, key);
            TextStr *text = new TextStr(key);
            title->text = text;
            ScrollTextLine *line = (ScrollTextLine *)ScrollTextLine::Create(menu_manager);
            line->text_id = i;
            line->font = 16;
            line->x = 10;
            line->y = 10;
            AddChild(line);
            line->Enable();
            line->Show();
        }
    }
    file.Close();
}

MTFScrollText::~MTFScrollText()
{
}

MTFScrollText::MTFScrollText(MenuManager *menus) : ScrollText(menus)
{
    template_id = 56;
}

MTFScrollText *MTFScrollText::Create(MenuManager *menus)
{
    return new MTFScrollText(menus);
}
