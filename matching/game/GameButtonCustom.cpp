// The button of a downloaded map: filled by code, not read from menus.bin.
#include "menu_items.h"

CBaseMenu *GameButtonCustom::Clone()
{
    return Clone();             // calls itself for ever, as the original does
}

void GameButtonCustom::SetupLayout(InStream *in)
{
}

void GameButtonCustom::LoadMenu(InStream *in)
{
}

void GameButtonCustom::Draw(GLES *gl, s32 dx, s32 dy)
{
    IsSelected();
    GameButton::Draw(gl, dx, dy);
}

void GameButtonCustom::InitLayout()
{
    child_count = 0;
    sprite = 18;
    frame = 15;
    click_anim = 2;
    x = 0;
    y = 0;
    menu_id = 227;
    text_id = 1;
    if (text) {
        delete text;
        text = 0;
    }
    font = 4;
    flags = MENU_ENABLED | MENU_VISIBLE;
    XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
    rect.y1 = g_FrameBounds.y1;
    s32 right = rect.x1 = g_FrameBounds.x1, left = rect.x0 = g_FrameBounds.x0;
    rect.y0 = g_FrameBounds.y0;
    rect.Offset(x, y);
    PMemSet(&wrap, 0, sizeof wrap);
    if (text)
        SDKUtils_wrapString(text, (s16 *)wrap, right - left, '|');
    parent = 0;
    game_id = 3000;
}

GameButtonCustom::~GameButtonCustom()
{
    text = 0;
}

GameButtonCustom::GameButtonCustom(MenuManager *menus) : GameButton(menus)
{
    template_id = 0x35;
}

GameButtonCustom *GameButtonCustom::Create(MenuManager *menus, s32 index)
{
    GameButtonCustom *button = new GameButtonCustom(menus);
    button->InitLayout();
    button->index = index;
    return button;
}

s32 GameButtonCustom::SelectComponent(CBaseMenu *item)
{
    GameButton *button = (GameButton *)item;
    CLevelInfo *info = g_CurrentLevelInfo;
    g_CustomMapIndex = MapIndex_FindById(button->game_id);
    info->LoadInfo(g_DownloadedMapPaths[g_CustomMapIndex]);
    menu_manager->SetParam(PARAM_LEVEL, 24);
    menu_manager->SetParam(PARAM_DOWNLOADED_MAP, button->game_id);
    menu_manager->SetParam(PARAM_PLAYER_FACTION, info->player_faction);
    menu_manager->SetParam(PARAM_AI_FACTION, info->ai_faction);
    XSprite_RemImage(g_SpriteTable[29], 0);
    if (info->briefing_paths[0])
        SpriteSheet_ReplaceTextureFile(g_SpriteTable[29], info->briefing_paths[0], 0);
    else
        XSprite_loadSpriteGraphics(g_SpriteTable[29], 88, 0);
    return Menu_FrontEndEvent(menu_manager, this);
}

void GameButtonCustom::PrepareComponent()
{
    if (menu_id == 808) {
        if (APP->sound->cooperative_levels() == 1) {
            Disable();
            text_id = 733;
        } else if (APP->music_forced) {
            text_id = 733;
        } else {
            text_id = 734;
        }
    }
    anim.Restart();
    if (menu_id == 62 || menu_id == 2101)
        sprite = menu_manager->GetVar(PARAM_PLAYER_FACTION) + 26;
    text = g_CustomMapTitles[index][g_Language];
    MenuRect size;
    if (g_SpriteTable[sprite]) {
        size = XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
        bounds.CopyFromParticle(size);
        rect = bounds;
    }
    text_flags = 18;
    label_align = 1;
    if (text_id >= 0) {
        label_x = x;
        label_y = y;
        CTextManager_SetCurrentFont(g_TextManager, font);
        if (label_align == 1) {
            SDKUtils_wrapString(text, (s16 *)wrap, size.x1 - size.x0, '|');
            text_flags |= 2;
        } else if (label_align & 4) {
            SDKUtils_wrapString(text, (s16 *)wrap, 1000, '|');
            label_x = x + bounds.x1 + 2;
            text_flags |= 1;
            rect.x1 += SDKUtils_getStringSize(text);
        } else if (label_align & 16) {
            SDKUtils_wrapString(text, (s16 *)wrap, 1000, '|');
            label_y = y + bounds.y1;
            text_flags = 2;
            rect.y1 += SDKUtils_getLineSize();
        }
    }
    rect.Offset(x, y);
}
