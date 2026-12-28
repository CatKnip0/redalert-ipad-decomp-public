#include "menu_items.h"

void GameButton::Draw(GLES *gl, s32 dx, s32 dy)
{
    IsSelected();
    MenuButton::Draw(gl, dx, dy);
}

void GameButton::PrepareComponent()
{
    ListButton::PrepareComponent();
}

void GameButton::SetupLayout(InStream *in)
{
    ListButton::SetupLayout(in);
    game_id = SDKInputStream_readShort(in);
    game_flags = SDKInputStream_readShort(in);
    credits = SDKInputStream_readShort(in);
}

GameButton::~GameButton()
{
}

GameButton::GameButton(MenuManager *menus) : ListButton(menus)
{
    template_id = 0x35;
}

CBaseMenu *GameButton::Clone()
{
    GameButton *copy = new GameButton(menu_manager);
    copy->child_count = child_count;
    copy->x = x;
    copy->y = y;
    copy->menu_id = menu_id;
    copy->flags = flags;
    copy->sprite = sprite;
    copy->frame = frame;
    copy->text_id = text_id;
    copy->font = font;
    copy->click_anim = click_anim;
    XSprite_RectFrame(g_SpriteTable[copy->sprite], copy->frame, 0, 0, 0);
    copy->rect.y1 = g_FrameBounds.y1;
    s32 right = copy->rect.x1 = g_FrameBounds.x1, left = copy->rect.x0 = g_FrameBounds.x0;
    copy->rect.y0 = g_FrameBounds.y0;
    copy->rect.Offset(copy->x, copy->y);
    PMemSet(&copy->wrap, 0, sizeof copy->wrap);
    if (copy->text) {
        delete copy->text;
        copy->text = 0;
    }
    if (copy->text_id >= 0)
        copy->text = CTextManager_FetchText(copy->text_id, copy->text);
    else
        copy->text = new TextStr("");
    SDKUtils_wrapString(copy->text, (s16 *)copy->wrap, right - left, '|');
    copy->game_id = game_id;
    copy->game_flags = game_flags;
    copy->credits = credits;
    return copy;
}

GameButton *GameButton::Create(MenuManager *menus)
{
    return new GameButton(menus);
}

s32 GameButton::SelectComponent(CBaseMenu *item)
{
    GameButton *button = (GameButton *)item;
    bool changed = button->menu_id == 0x100c && menu_manager->GetVar(PARAM_LEVEL) != button->game_id;
    menu_manager->SetParam(PARAM_LEVEL, button->game_id);
    if (menu_manager->GetVar(PARAM_LEVEL) != 24)
        menu_manager->SetParam(PARAM_DOWNLOADED_MAP, 0);
    delete[] menu_manager->level_name;
    menu_manager->level_name = 0;
    if (g_LevelIndex == 24 && g_DownloadedMapId >= 3000) {
        menu_manager->SetParam(PARAM_LEVEL, g_LevelIndex);
        menu_manager->SetParam(PARAM_DOWNLOADED_MAP, g_DownloadedMapId);
        if (!MapIndex_Contains(g_MapIndex, g_DownloadedMapId))
            return -1;
    } else if (text->length() > 0) {
        menu_manager->level_name = new char[text->length() + 1];
        text->toString((char *)menu_manager->level_name, text->length() + 1);
    }
    CLevelInfo *info = g_CurrentLevelInfo;
    if (menu_manager->GetVar(PARAM_LEVEL) != 24) {
        info->LoadInfo(g_LevelInfoPathTable[menu_manager->GetVar(PARAM_LEVEL)]);
    } else if (menu_manager->GetVar(PARAM_DOWNLOADED_MAP) >= 3000) {
        info->LoadInfo(g_DownloadedMapPaths[MapIndex_FindById(g_DownloadedMapId)]);
    } else {
        char path[256];
        memset(path, 0, sizeof(path));
        _PStrCpy(path, menu_manager->level_name);
        _PStrCat(path, "_level_info.xml");
        info->LoadInfo(path);
    }
    if (isIPad() && changed) {
        s32 side = menu_manager->GetVar(PARAM_PLAYER_FACTION);
        s32 level = menu_manager->GetVar(PARAM_LEVEL);
        LoadBriefingMapPair(g_RedAlert3, level - 9);
        s32 id;
        if (side == 1)
            id = 11;
        else if (side == 2)
            id = 25;
        else
            id = 12;
        CBaseMenu *screen = menu_manager->FindById(id);
        if (screen) {
            CBaseMenu *marker = screen->FindComponent(1510);
            if (marker)
                marker->PrepareComponent();
            CBaseMenu *briefing = screen->FindComponent(4102);
            if (briefing) {
                screen->BuildMissionObjectives(side, level);
                briefing->PrepareComponent();
            }
        }
    }
    if (menu_manager->GetVar(PARAM_LEVEL) > 8) {
        menu_manager->SetParam(PARAM_PLAYER_FACTION, info->player_faction);
        menu_manager->SetParam(PARAM_AI_FACTION, info->ai_faction);
        menu_manager->SetParam(PARAM_PLAYER_MONEY, info->player_money);
    }
    if (g_CurrentLevelInfo->radar_texture > 0) {
        XSprite_RemImage(g_SpriteTable[29], 0);
        XSprite_loadSpriteGraphics(g_SpriteTable[29], g_CurrentLevelInfo->radar_texture, 0);
    }
    return Menu_FrontEndEvent(menu_manager, this);
}
