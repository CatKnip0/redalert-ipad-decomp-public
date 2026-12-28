// The list of games found on the local network, and the lists of maps.
#include "scroll.h"

extern GameClient *g_GameClient;

void ListBox::SetupLayout(InStream *in)
{
    ScrollText::SetupLayout(in);
}

s32 ListBox::Update(u32 state, s32 x, s32 y)
{
    if (menu_id == 2903 && (g_GameClient->list_changed || g_GameClient->server_count != child_count)) {
        RemoveChilds();
        for (s32 i = 0; i < g_GameClient->server_count; i++) {
            GameButton *item = new GameButton(menu_manager);
            item->child_count = 0;
            item->x = this->x;
            item->y = this->y;
            item->menu_id = 2904;
            item->flags = 3;
            item->sprite = 18;
            item->frame = 15;
            item->text_id = g_GameClient->servers[i].level + 717;
            item->font = 4;
            item->click_anim = 2;
            item->label_align = 1;
            item->game_id = g_GameClient->servers[i].level;
            item->game_flags = 0;
            item->credits = 0;
            AddChild(item);
            child_count++;
        }
        if (child_count == 0)
            menu_manager->SetParam(PARAM_LEVEL, -1);
        PrepareComponent();
        if (focused)
            focused->SelectComponent(focused);
    }
    return ScrollText::Update(state, x, y);
}

ListBox::~ListBox()
{
}

ListBox::ListBox(MenuManager *menus) : ScrollText(menus)
{
    template_id = 52;
}

ListBox *ListBox::Create(MenuManager *menus)
{
    return new ListBox(menus);
}

void ListBox::PrepareComponent()
{
    CBaseMenu::PrepareComponent();
    if (child_count == 0)
        return;
    bool tight;
    drag = 0;
    offset = 0;
    CBaseMenu *child = first_child;
    bool changing = false;
    if (menu_manager->pending_screen)
        changing = true;
    if (changing)
        changing = isIPad();
    s32 top;
    if (changing && menu_id == 218 && (menu_manager->pending_screen->menu_id == 25 || (menu_manager->pending_screen->menu_id == 11 || menu_manager->pending_screen->menu_id == 12))) {
        top = 0;
        tight = true;
    } else {
        top = 4;
        tight = false;
    }
    s32 to_y = top + y;
    content_height = 0;
    for (s32 i = 0; i < child_count; i++) {
        GameButton *item = (GameButton *)child;
        if (item->game_id >= 2 && item->game_id <= 7) {
            if (g_RedAlert3->online != 1 || menu_manager->GetCurrentScreenId() != 29) {
                child->Enable();
                child->Show();
            }
        }
        if (!child->IsVisible()) {
            child = child->next;
        } else {
            child->ChangePosition(x + rect.Width() / 2, to_y + child->rect.Height() / 2);
            s32 gap = !tight ? 4 : -6;
            s32 height = child->rect.Height() + gap;
            to_y += height;
            content_height += height;
            child = child->next;
        }
    }
    if (bar) {
        delete bar;
        bar = 0;
    }
    bar = new ScrollBar(x, y, w, h);
    bar->PrepareComponent(content_height);
    if (content_height > h) {
        child = first_child;
        for (s32 i = 0; i < child_count; i++) {
            child->ChangePosition(child->x - 11, child->y);
            child = child->next;
        }
    }
    offset = focused->rect.Height() / 2 - focused->y + y;
    s32 over = offset - h;
    if ((over < 0 ? -over : over) > content_height)
        offset = h - content_height;
}
