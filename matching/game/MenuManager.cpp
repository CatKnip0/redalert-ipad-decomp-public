// The manager of the front-end screens.
#include "gles.h"
#include "menu.h"
#include "frontend.h"

MenuFactory g_MenuFactoryTable2[] = {
    {1, (CBaseMenu *(*)(MenuManager *))CBaseMenu::Create},
    {2, (CBaseMenu *(*)(MenuManager *))MenuButton::Create},
    {4, (CBaseMenu *(*)(MenuManager *))CMenuMarker::Create},
    {0x28, (CBaseMenu *(*)(MenuManager *))CMenuFrame::Create},
    {9, (CBaseMenu *(*)(MenuManager *))Panel::Create},
    {0xa, (CBaseMenu *(*)(MenuManager *))ScrollText::Create},
    {0xb, ScrollTextLine::Create},
    {0xc, (CBaseMenu *(*)(MenuManager *))ScrollTextDecorator::Create},
    {7, (CBaseMenu *(*)(MenuManager *))CMenuScrollText::Create},
    {0x13, (CBaseMenu *(*)(MenuManager *))MenuZepelin::Create},
    {0x14, (CBaseMenu *(*)(MenuManager *))MenuBriefing::Create},
    {0x33, (CBaseMenu *(*)(MenuManager *))ListButton::Create},
    {0x34, (CBaseMenu *(*)(MenuManager *))ListBox::Create},
    {0x35, (CBaseMenu *(*)(MenuManager *))GameButton::Create},
    {0x80, (CBaseMenu *(*)(MenuManager *))RadioButton::Create},
    {0x81, (CBaseMenu *(*)(MenuManager *))Slider::Create},
    {0x82, (CBaseMenu *(*)(MenuManager *))Scroller::Create},
    {0x83, (CBaseMenu *(*)(MenuManager *))Container::Create},
    {0x36, (CBaseMenu *(*)(MenuManager *))ComboBox::Create},
    {0x37, (CBaseMenu *(*)(MenuManager *))Counter::Create},
    {0x84, (CBaseMenu *(*)(MenuManager *))SpriteFrame::Create},
    {0x85, (CBaseMenu *(*)(MenuManager *))Label::Create},
    {0x38, (CBaseMenu *(*)(MenuManager *))MTFScrollText::Create},
    {0x39, (CBaseMenu *(*)(MenuManager *))SunRays::Create},
    {0, 0}
};

void MenuManager::UpdateTapState(u32 state, s16 x, s16 y)
{
    switch (state) {
    case 0:
        break;
    case 1:
    case 2:
        touch_state = state;
        break;
    case 4:
        if (touch_state == 1 || touch_state == 4) {
            state = touch_state | 4;
            touch_state = state;
        }
        break;
    }
    touch_x = x;
    touch_y = y;
}

s16 MenuManager::GetTouchX()
{
    return touch_x;
}

s16 MenuManager::GetTouchY()
{
    return touch_y;
}

s32 MenuManager::GetTapState()
{
    return touch_state;
}

MenuPath *MenuManager::FindPathById(s32 id)
{
    for (s32 i = 0; i < (s16)path_count; i++)
        if (paths[i].id == id)
            return &paths[i];
    return 0;
}

void MenuManager::SetCurrentScreen(CBaseMenu *screen)
{
    if (current_screen) {
        current_screen->OnLeaveComponent();
        current_screen->Hide();
    }
    current_screen = screen;
    if (screen) {
        screen->PrepareComponent();
        current_screen->Show();
    }
}

s32 MenuManager::GetCurrentScreenId()
{
    return current_screen ? current_screen->menu_id : -1;
}

void MenuManager::ClearInputFlags(s32 which)
{
    input_flags &= ~which;
    if (which & 2)
        *(s8 *)&input_lock_frames = 0;
}

void MenuManager::SetParam(s32 which, s32 value)
{
    switch (which) {
    case PARAM_AI_FACTION:
        g_AiFaction = value;
        break;
    case PARAM_PLAYER_FACTION:
        ((u8 *)g_RedAlert3)[0xa5] = value;
        g_PlayerFaction = value;
        break;
    case PARAM_LEVEL:
        g_LevelIndex = value;
        break;
    case PARAM_PLAYER_MONEY:
        g_PlayerMoney = value;
        break;
    case PARAM_DOWNLOADED_MAP:
        g_DownloadedMapId = value;
        break;
    }
    params[which] = value;
}

s32 MenuManager::SliderFieldForId(CBaseMenu *item)
{
    switch (item->menu_id) {
    case 801:
        return params[PARAM_SOUND_VOLUME];
    case 802:
        return params[PARAM_MUSIC_VOLUME];
    case 803:
        return params[PARAM_SCROLL_SPEED];
    case 0x100d: case 0x100e:
        return params[PARAM_20];
    default:
        return 0;
    case 701:
        return params[PARAM_SHARE_USAGE];
    case 325: case 326: case 327:
        return params[PARAM_DIFFICULTY];
    }
}

s32 MenuManager::GetVar(s32 which)
{
    return params[which];
}

bool MenuManager::IsDelayed()
{
    return *(s8 *)&input_lock_frames > 0;
}

CBaseMenu *CMenu_PopMenuScreen(MenuManager *menus)
{
    CBaseMenu *screen = 0;
    if (menus->stack_top >= 0) {
        screen = menus->screen_stack[menus->stack_top];
        menus->screen_stack[menus->stack_top] = 0;
        menus->stack_top--;
    }
    return screen;
}

CBaseMenu *MenuManager::GetStackEntry(s32 at)
{
    if (at < 0)
        return 0;
    return screen_stack[at];
}

__attribute__((noinline)) CBaseMenu *MenuManager::FindById(s32 id)
{
    return root->FindComponent(id);
}

void MenuManager::ScheduleScreenSwitch(s32 id)
{
    CBaseMenu *screen = FindById(id);
    input_flags = 5;
    pending_screen = screen;
}

void MenuManager::ShowBackground()
{
    if (g_MenuThemeFlag) {
        background_root->FindComponent(0x23)->Hide();
        background_root->FindComponent(0x24)->Show();
    } else {
        background_root->FindComponent(0x23)->Show();
        background_root->FindComponent(0x24)->Hide();
    }
    background_root->PrepareComponent();
}

void MenuManager_RefreshContinue(MenuManager *menus)
{
    if (g_LevelStoreObject->IsSaveValid() && !g_InvalidateSaves) {
        CBaseMenu *button = menus->FindById(1)->FindComponent(102);
        button->Show();
        button->Enable();
        button = menus->FindById(39)->FindComponent(102);
        button->Show();
        button->Enable();
    } else {
        CBaseMenu *button = menus->FindById(1)->FindComponent(102);
        button->Show();
        button->Disable();
        button = menus->FindById(39)->FindComponent(102);
        button->Show();
        button->Disable();
    }
}

void MenuManager::PushScreen(CBaseMenu *screen)
{
    if (stack_top > 30) {
        PMemCopy(this, &screen_stack[16], stack_top - 16);
        stack_top -= 16;
    }
    screen_stack[++stack_top] = screen;
}

// The sound and difficulty settings as the game reads them.
struct GameSettings {
    float music_volume, sound_volume;
    s32 usage;
    s32 pad_c[2];
    s32 difficulty;
};
extern GameSettings g_MusicVolume;
extern s32 g_UsageTrackingOn;
extern CSoundBuffer *g_SoundHandles[];          // the preview of the sound volume is its entry 64
void Game_SetMusicVolume(CRedAlert3 *app, s32 volume);
void Game_SetSfxVolume(CRedAlert3 *app, s32 volume);
void Options_Save(s32 a, s32 b);
struct IPCMAudioSource { virtual ~IPCMAudioSource(); virtual void Read(s32 at, u8 **data, u32 *size) = 0; };
class PCMPlayer {                       // one playing sound; audio.h
public:
    PCMPlayer() : position(0), flags(0), sound(0) {}
    virtual void read(u8 **data, u32 *size)
    {
        if (!sound) { *size = 0; return; }
        if (flags & 4) {
            flags &= ~4;
            *size = 0;
            return;
        }
        u32 n = *size;
        sound->Read(position, data, &n);
        if ((flags & 1) && n == 0) {
            position = 0;
            sound->Read(0, data, size);
        } else
            *size = n;
        position += *size;
    }
    s32 position;
    u32 flags;
    s32 volume;
    IPCMAudioSource *sound;
};
void PlaySoundAtPosition(PCMPlayer *channel, CSoundBuffer *sound, u32 flags, CSoundSystem *system, s32 volume);

// A setting was changed on the options or skirmish screen. Sliders run from 0 to 0x10000.
void Menu_OptionsEvent(MenuManager *menus, CBaseMenu *item, s32 value)
{
    switch (item->menu_id) {
    case 802:
        menus->params[PARAM_MUSIC_VOLUME] = value;
        g_MusicVolume.music_volume = value * (1.0f / 65536);
        Game_SetMusicVolume(g_RedAlert3, value);
        break;
    case 801: {
        menus->params[PARAM_SOUND_VOLUME] = value;
        g_MusicVolume.sound_volume = value * (1.0f / 65536);
        Game_SetSfxVolume(g_RedAlert3, value);
        if (!g_SoundHandles[64])
            g_SoundHandles[64] = SOUND->Load("audio/FX", "SUKirov_bomDropA.wav");
        static PCMPlayer channel;
        PlaySoundAtPosition(&channel, g_SoundHandles[64], 8, SOUND, 0x10000);
        break;
    }
    case 803:
        menus->params[PARAM_SCROLL_SPEED] = value;
        break;
    case 701:
        menus->params[PARAM_SHARE_USAGE] = value;
        g_UsageTrackingOn = g_MusicVolume.usage = value != 0;
        break;
    case 325:
        menus->params[PARAM_DIFFICULTY] = 0;
        g_MusicVolume.difficulty = g_Difficulty = 0;
        break;
    case 326:
        menus->params[PARAM_DIFFICULTY] = 1;
        g_MusicVolume.difficulty = 1;      // set twice
        g_MusicVolume.difficulty = g_Difficulty = 1;
        break;
    case 327:
        menus->params[PARAM_DIFFICULTY] = 2;
        g_MusicVolume.difficulty = g_Difficulty = 2;
        break;
    }
    Options_Save(1, 0);
}

void MenuManager::Draw(GLES *gl, s32 dx, s32 dy)
{
    SpriteBatch_SetClipRect(gl, 0, 0, g_ScreenWidth, g_ScreenHeight);
    if (!current_screen)
        return;
    if (current_screen->menu_id != 21 && current_screen->menu_id != 34 && current_screen->menu_id != 20 && current_screen->menu_id != 38 && current_screen->menu_id != 37 && current_screen->menu_id != 19 && current_screen->menu_id != 24 && current_screen->menu_id != 31 && current_screen->menu_id != 22)
        background_root->Draw(gl, dx + draw_offset_x, dy + draw_offset_y);
    if (popup_screen)
        popup_screen->Draw(gl, dx + popup_screen->x, dy + popup_screen->y);
    else
        current_screen->Draw(gl, dx + draw_offset_x, dy + draw_offset_y);
}

void MenuManager::SetActiveComponent(CBaseMenu *screen, bool slide)
{
    if (isIPad() && current_screen &&
        (current_screen->menu_id == 11 || current_screen->menu_id == 12 || current_screen->menu_id == 25)) {
        CRedAlert3_UnloadBriefingSprite(g_RedAlert3);
        if (current_screen->FindComponent(0x1006))
            current_screen->ClearContainer1006();
    }
    if (current_screen && current_screen->menu_id == 15)
        CRedAlert3_UnloadBriefingSprite(g_RedAlert3);
    if (current_screen == screen) {
        if (screen)
            screen->PrepareComponent();
        return;
    }
    if (stack_top > 0 && screen_stack[stack_top - 1] == screen) {
        CMenu_PopMenuScreen(this);
    } else if (screen) {
        if (screen->menu_id == 1)
            ClearMenuQueue();
        PushScreen(screen);
    }
    SetCurrentScreen(screen);
    if (slide && current_screen) {
        draw_offset_x = current_screen->GetSnappingPosX();
        draw_offset_y = current_screen->GetSnappingPosY();
        input_flags |= 1;
    }
}

s32 MenuManager::Update(u32 state, s32 x, s32 y)
{
    s32 result = 0;
    if ((input_flags & 1) && current_screen) {
        if (current_screen->menu_id != 21 && current_screen->menu_id != 34 && current_screen->menu_id != 20 && current_screen->menu_id != 38 && current_screen->menu_id != 37 && current_screen->menu_id != 24 && current_screen->menu_id != 31 && current_screen->menu_id != 19 && current_screen->menu_id != 22)
            background_root->Update(0, 0, 0);
        if (!popup_screen) {
            result = current_screen->Update(state, x + draw_offset_x, y + draw_offset_y);
        } else {
            current_screen->Update(0x10, x + draw_offset_x, y + draw_offset_y);
            result = popup_screen->Update(state, x + popup_screen->x, y + popup_screen->y);
        }
    }
    if (input_flags & 2) {
        if ((*(s8 *)&input_lock_frames)-- == 1)
            ClearInputFlags(2);
    } else {
        *(s8 *)&input_lock_frames = 0;
        if (input_flags & 4) {
            ClearInputFlags(4);
            SetActiveComponent(pending_screen, true);
        }
        if (touch_state & 2) {
            touch_state = 0;
            touch_x = 0;
            touch_y = 0;
        }
    }
    return result;
}

void MenuManager::ShowScreen(s32 id, bool slide)
{
    if (!root)
        return;
    if (id) {
        CBaseMenu *screen = FindById(id);
        if (screen)
            SetActiveComponent(screen, slide);
    } else {
        SetActiveComponent(0, slide);
    }
}

void MenuManager::ClearMenuQueue()
{
    stack_top = -1;
    ShowScreen(0, false);
    PMemSet(screen_stack, 0, 32);
}

void MenuManager::FreeMenus()
{
    if (root)
        delete root;
    root = 0;
    if (paths)
        delete[] paths;
    paths = 0;
    if (background_root)
        delete background_root;
    background_root = 0;
}

MenuManager::~MenuManager()
{
    delete string_buffer;
    if (root)
        FreeMenus();
    delete[] level_name;
    level_name = 0;
}

void MenuManager::LoadMenuPath(InStream *in)
{
    *(s16 *)&path_count = SDKInputStream_readShort(in);
    paths = new MenuPath[*(s16 *)&path_count];
    for (s32 i = 0; i < (s16)path_count; i++)
        paths[i].Load(in);
}

MenuManager::MenuManager()
{
    level_name = 0;
    continue_saved_game = 0;
    root = 0;
    paths = 0;
    *(s32 *)pad_a0 = 0;
    input_flags = 1;
    draw_offset_x = 0;
    draw_offset_y = 0;
    popup_screen = 0;
    *(s8 *)&input_lock_frames = 0;
    PMemSet(params, 0, 16 * sizeof(s32));
    SetParam(PARAM_18, 1);
    SetParam(PARAM_PLAYER_FACTION, 3);
    SetParam(PARAM_AI_FACTION, 3);
    string_buffer = new TextStr(64, 0);
    ClearMenuQueue();
    touch_x = 0;
    touch_y = 0;
    touch_state = 0;
    pending_screen = 0;
}

void MenuManager::LockInput(s8 frames)
{
    *(s8 *)&input_lock_frames = frames;
    input_flags |= 2;
}

static inline CBaseMenu *CreateWidget(MenuManager *menus, u32 type)
{
    MenuFactory *factory = g_MenuFactoryTable2;
    while (factory->type && type != factory->type)
        factory++;
    return factory->create(menus);
}

CBaseMenu *MenuManager::LoadMenus(InStream *in)
{
    if (!root)
        current_screen = root = CreateWidget(this, 1);
    while (SDKInputStream_available(in)) {
        CBaseMenu *screen = CreateWidget(this, SDKInputStream_read(in));
        screen->LoadMenu(in);
        root->AddChild(screen);
        root->child_count++;
    }
    FindById(0x6c)->Hide();
    FindById(0x325)->Hide();
    FindById(0x325)->Disable();
    FindById(0x327)->Hide();
    FindById(0x327)->Disable();
    FindById(0x68)->Show();
    FindById(0x68)->Enable();
    root->PrepareComponent();
    return root;
}

void MenuManager::LoadBackground(InStream *in)
{
    background_root = CreateWidget(this, 1);
    while (SDKInputStream_available(in)) {
        CBaseMenu *item = CreateWidget(this, SDKInputStream_read(in));
        item->LoadMenu(in);
        background_root->AddChild(item);
        background_root->child_count++;
    }
    ShowBackground();
}

static inline __attribute__((always_inline)) void StopMusic()
{
    if (APP->sound->cooperative_levels() == 1) {
        APP->sound->StopMusic();
        if (APP->music) {
            delete APP->music;
            APP->music = 0;
        }
    }
}

static const char *const g_LanguageCodes[] = {"en", "fr", "it", "de", "es", "ja"};

// A button was pressed or an entry chosen: what it does, by its number. Returns whether the number is known.
s32 Menu_FrontEndEvent(MenuManager *menus, CBaseMenu *item)
{
    if (!item)
        return 0;
    s16 id = item->menu_id;
    switch (item->menu_id) {
    case 64:
        if (menus->popup_screen) {
            menus->popup_screen->Hide();
            menus->popup_screen = 0;
            break;
        }
        menus->stack_top--;
        menus->ScheduleScreenSwitch(menus->screen_stack[menus->stack_top - 1]->menu_id);
        break;
    case 2606:
        if (menus->popup_screen) {
            menus->popup_screen->Hide();
            menus->popup_screen = 0;
        } else {
            menus->stack_top--;
            menus->ScheduleScreenSwitch(menus->screen_stack[menus->stack_top - 1]->menu_id);
        }
        Stub_242c();
        break;
    case 808:                           // the game's music instead of the player's own
        g_MusicRestartFlag = 1;
        item->Disable();
        APP->sound->cooperative_levels(1, 0);
        APP->music_forced = true;
        item->PrepareComponent();
        break;
    case 60: case 62:                   // back
        if (menus->popup_screen) {
            menus->popup_screen->Hide();
            menus->popup_screen = 0;
            break;
        }
        {
            CBaseMenu *under = menus->screen_stack[menus->stack_top - 1];
            if (menus->stack_top <= 0)
                menus->ScheduleScreenSwitch(1);
            else
                menus->ScheduleScreenSwitch(under->menu_id);
        }
        break;
    case 102:                           // continue the saved game
        if (g_LevelStoreObject->IsSaveValid()) {
            CRedAlert3_SetGameMode(g_RedAlert3, 0);
            AudioMessageQuerry_instance()->paused = false;
            StopMusic();
            menus->continue_saved_game = 1;
            g_RedAlert3->SetAppState(4);
        } else {
            menus->FindById(1)->FindComponent(102)->Disable();
            menus->FindById(39)->FindComponent(102)->Disable();
        }
        break;
    case 503: {                         // the missions of the chosen campaign
        CRedAlert3_SetGameMode(g_RedAlert3, 0);
        s32 side = menus->params[PARAM_PLAYER_FACTION];
        s32 progress = 0;
        CBaseMenu *mission = 0;
        CBaseMenu *list = 0;
        switch (side) {
        case 1:
            menus->ScheduleScreenSwitch(11);
            list = menus->pending_screen->FindComponent(218);
            mission = list->first_child;
            progress = g_ProgressAllied;
            break;
        case 0:
            menus->ScheduleScreenSwitch(12);
            list = menus->pending_screen->FindComponent(218);
            mission = list->first_child;
            progress = g_ProgressSoviet;
            break;
        case 2:
            menus->ScheduleScreenSwitch(25);
            list = menus->pending_screen->FindComponent(218);
            mission = list->first_child;
            progress = g_ProgressJapan;
            break;
        }
        if (isIPad()) {
            LoadBriefingMapPair(g_RedAlert3, menus->params[PARAM_LEVEL] - 9);
            ListBox *briefing = (ListBox *)menus->pending_screen->FindComponent(4102);
            if (briefing) {
                menus->pending_screen->BuildMissionObjectives(side, menus->params[PARAM_LEVEL]);
                briefing->PrepareComponent();
            }
        }
        for (s32 i = 0; i <= progress; i++) {
            mission->Enable();
            mission->Select();
            mission = mission->next;
        }
        list->focused->SelectComponent(list->focused);
        while (mission) {
            mission->Disable();
            mission = mission->next;
        }
        break;
    }
    case 1102:
        menus->ScheduleScreenSwitch(5);
        break;
    case 1101:
        LoadBriefingMapPair(g_RedAlert3, menus->params[PARAM_LEVEL] - 9);
        menus->ScheduleScreenSwitch(15);
        return 1;
    case 311:                           // start a skirmish; asks first if that loses a saved game
        CRedAlert3_SetGameMode(g_RedAlert3, 0);
        if (g_LevelStoreObject->IsSaveValid()) {
            menus->popup_screen = menus->FindById(23);
            menus->popup_screen->Show();
        } else {
            menus->SelectComponent(2301);
        }
        break;
    case 106:
        menus->ScheduleScreenSwitch(8);
        break;
    case 111:
        menus->ScheduleScreenSwitch(14);
        menus->pending_screen->FindComponent(1403)->Hide();
        menus->pending_screen->FindComponent(1404)->Show();
        break;
    case 750: case 751: case 752: {
        char url[1024];
        char language[3];
        switch (SDKUtils_getCurrentLanguage()) {
        case 1:
            strcpy(language, g_LanguageCodes[1]);
            break;
        case 2:
            strcpy(language, g_LanguageCodes[2]);
            break;
        case 3:
            strcpy(language, g_LanguageCodes[3]);
            break;
        case 4:
            strcpy(language, g_LanguageCodes[4]);
            break;
        case 5:
            strcpy(language, g_LanguageCodes[5]);
            break;
        default:
            strcpy(language, g_LanguageCodes[0]);
            break;
        }
        switch (item->menu_id) {
        case 750:
            snprintf(url, 1023, "http://tos.ea.com/legalapp/mobileeula/US/%s/OTHER/", language);
            break;
        case 751:
            snprintf(url, 1023, "http://tos.ea.com/legalapp/WEBPRIVACY/US/%s/PC/", language);
            break;
        case 752:
            snprintf(url, 1023, "http://tos.ea.com/legalapp/WEBTERMS/US/%s/PC/", language);
            break;
        }
        OpenURL(url);
        break;
    }
    case 107:
        menus->ScheduleScreenSwitch(16);
        menus->pending_screen->FindComponent(1601)->Hide();
        menus->pending_screen->FindComponent(1602)->Show();
        break;
    case 104:                           // multiplayer: WiFi or Bluetooth
        menus->ScheduleScreenSwitch(26);
        if (!Device_IsCapableHardware() || !g_IsIOS4Plus)
            menus->pending_screen->FindComponent(2605)->Disable();
        if (menus->params[PARAM_18] == 1) {
            menus->pending_screen->FindComponent(2604)->Select();
            if (g_UsageTrackingOn)
                EA_SdkTrackingCall(50008);
        } else {
            menus->pending_screen->FindComponent(2605)->Select();
            if (g_UsageTrackingOn)
                EA_SdkTrackingCall(50005);
        }
        break;
    case 105: {                         // skirmish
        if (menus->params[PARAM_AI_FACTION] == 2 && g_ExpansionOwned != 1)
            menus->SetParam(PARAM_AI_FACTION, 0);
        if (menus->GetVar(PARAM_LEVEL) <= 0 || menus->GetVar(PARAM_LEVEL) > 8)
            menus->SetParam(PARAM_LEVEL, 1);
        menus->SetParam(PARAM_DIFFICULTY, g_Difficulty);
        if (g_Difficulty == 0)
            menus->FindById(325)->Select();
        else if (g_Difficulty == 1)
            menus->FindById(326)->Select();
        else
            menus->FindById(327)->Select();
        menus->ScheduleScreenSwitch(2);
        ((ComboBox *)menus->FindById(317))->SelectItem(menus->params[PARAM_PLAYER_FACTION]);
        ((ComboBox *)menus->FindById(318))->SelectItem(menus->params[PARAM_AI_FACTION]);
        CBaseMenu *maps = menus->pending_screen->FindComponent(218);
        maps->focused->SelectComponent(maps->focused);
        break;
    }
    case 4110:
        g_MenuThemeFlag = 1;
        break;
    case 4109:
        g_MenuThemeFlag = 0;
        break;
    case 110:
        StartMoreGames();
        break;
    case 103:                           // campaign
        menus->ScheduleScreenSwitch(5);
        if (g_ExpansionOwned) {
            menus->FindById(504)->Hide();
            CBaseMenu *sides = menus->FindById(505);
            sides->Show();
            sides->FindComponent(500)->Select();
        } else {
            CBaseMenu *sides = menus->FindById(504);
            menus->FindById(505)->Hide();
            sides->Show();
            sides->FindComponent(500)->Select();
        }
        menus->SetParam(PARAM_PLAYER_FACTION, 0);
        menus->SetParam(PARAM_AI_FACTION, 1);
        menus->SetParam(PARAM_LEVEL, 9);
        break;
    case 501:                           // the level comes from the Japanese progress, in the original too
        menus->SetParam(PARAM_PLAYER_FACTION, 1);
        menus->SetParam(PARAM_AI_FACTION, 0);
        menus->SetParam(PARAM_LEVEL, g_ProgressJapan + 14);
        if (item->IsSelected())
            Menu_FrontEndEvent(menus, menus->current_screen->FindComponent(503));
        break;
    case 500:
        menus->SetParam(PARAM_PLAYER_FACTION, 0);
        menus->SetParam(PARAM_AI_FACTION, 1);
        menus->SetParam(PARAM_LEVEL, g_ProgressSoviet + 9);
        if (item->IsSelected())
            Menu_FrontEndEvent(menus, menus->current_screen->FindComponent(503));
        break;
    case 502:
        menus->SetParam(PARAM_PLAYER_FACTION, 2);
        menus->SetParam(PARAM_AI_FACTION, 2);
        menus->SetParam(PARAM_LEVEL, g_ProgressJapan + 19);
        if (item->IsSelected())
            Menu_FrontEndEvent(menus, menus->current_screen->FindComponent(503));
        break;
    case 220:
        CRedAlert3_SetGameMode(g_RedAlert3, 0);
        if (g_LevelStoreObject->IsSaveValid()) {
            menus->popup_screen = menus->FindById(23);
            menus->popup_screen->Show();
        } else {
            menus->SelectComponent(2301);
        }
        if (Level_IsDownloadedMap()) {
            s32 at = MapIndex_FindById(g_DownloadedMapId);
            if (at >= 0)
                g_CurrentLevelInfo->LoadInfo(g_DownloadedMapPaths[at]);
        } else {
            g_CurrentLevelInfo->LoadInfo(g_LevelInfoPathTable[g_LevelIndex]);
        }
        menus->SetParam(PARAM_PLAYER_MONEY, g_CurrentLevelInfo->player_money);
        break;
    case 224: {                         // the settings of a skirmish
        menus->SetParam(PARAM_PLAYER_MONEY, g_CurrentLevelInfo->player_money);
        menus->ScheduleScreenSwitch(3);
        s32 player_list, ai_list;
        if (g_ExpansionOwned) {
            menus->FindById(313)->Hide();
            menus->FindById(314)->Hide();
            menus->FindById(322)->Show();
            menus->FindById(323)->Show();
            player_list = 322;
            ai_list = 323;
        } else {
            menus->FindById(313)->Show();
            menus->FindById(314)->Show();
            menus->FindById(322)->Hide();
            menus->FindById(323)->Hide();
            player_list = 313;
            ai_list = 314;
        }
        ((Counter *)menus->pending_screen->FindComponent(319))->value = menus->params[PARAM_PLAYER_MONEY];
        ((ComboBox *)menus->pending_screen->FindComponent(315))->SelectItem(menus->params[PARAM_PLAYER_FACTION]);
        ((ComboBox *)menus->pending_screen->FindComponent(316))->SelectItem(menus->params[PARAM_AI_FACTION]);
        ListBox *players = (ListBox *)menus->pending_screen->FindComponent(player_list);
        ListBox *ais = (ListBox *)menus->pending_screen->FindComponent(ai_list);
        CBaseMenu *player = players->FindComponent(menus->params[PARAM_PLAYER_FACTION] + 300);
        CBaseMenu *ai = ais->FindComponent(menus->params[PARAM_AI_FACTION] + 304);
        player->Select();
        ai->Select();
        switch ((u32)g_Difficulty) {
        case 0:
            menus->pending_screen->FindComponent(325)->Select();
            break;
        case 1:
            menus->pending_screen->FindComponent(326)->Select();
            break;
        case 2:
            menus->pending_screen->FindComponent(327)->Select();
            break;
        }
        break;
    }
    case 300: case 301: case 302: case 303:
        menus->params[PARAM_PLAYER_FACTION] = g_PlayerFaction = item->menu_id - 300;
        ((ComboBox *)menus->FindById(315))->SelectItem(g_PlayerFaction);
        ((ComboBox *)menus->FindById(317))->SelectItem(g_PlayerFaction);
        break;
    case 304: case 305: case 306: case 307:
        menus->params[PARAM_AI_FACTION] = g_AiFaction = item->menu_id - 304;
        ((ComboBox *)menus->FindById(316))->SelectItem(g_AiFaction);
        ((ComboBox *)menus->FindById(318))->SelectItem(g_AiFaction);
        break;
    case 310:
        menus->ScheduleScreenSwitch(2);
        break;
    case 2101:                          // resume from the pause menu
        g_RedAlert3->SetAppState(1);
        if (g_RedAlert3->online == 1 && g_RedAlert3->GetOpponent() && g_RedAlert3->GetOpponent()->GetConnection()) {
            ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->ResetPing(0);
            ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->SendSystemMessage(11);
        }
        break;
    case 2102:                          // save and leave
        g_LevelStoreObject->SaveToLevelStore();
        menus->ShowScreen(1, false);
        if (g_RedAlert3->online == 1)
            ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->SendSystemMessage(12);
        AudioMessageQuerry_instance()->Clear();
        g_RedAlert3->SetAppState(5);
        break;
    case 2103:
        menus->ScheduleScreenSwitch(38);
        break;
    case 2104:
        menus->ScheduleScreenSwitch(22);
        break;
    case 2105:
        menus->popup_screen = menus->FindById(18);
        menus->popup_screen->Show();
        break;
    case 1801:                          // restart the mission
        menus->popup_screen->Hide();
        menus->popup_screen = 0;
        AudioMessageQuerry_instance()->paused = false;
        StopMusic();
        ResolveRandomFaction();
        g_RedAlert3->SetAppState(4);
        UnloadLevel(g_RedAlert3);
        AudioMessageQuerry_instance()->Clear();
        break;
    case 2106:
        menus->ScheduleScreenSwitch(37);
        menus->pending_screen->FindComponent(1601)->Hide();
        menus->pending_screen->FindComponent(1602)->Show();
        break;
    case 805:
        menus->ScheduleScreenSwitch(90);
        break;
    case 3401:
        menus->popup_screen = menus->FindById(17);
        menus->popup_screen->Show();
        break;
    case 1701:
        menus->SelectComponent(2102);
        menus->popup_screen->Hide();
        menus->popup_screen = 0;
        break;
    case 96:
        menus->ScheduleScreenSwitch(8);
        break;
    case 91:
        g_CheatBits |= 1;
        CLevelStore_SetCampaignStatus(4, 4, 4);
        break;
    case 94:
        g_CheatBits |= 8;
        menus->ScheduleScreenSwitch(610);
        break;
    case 611:
        g_CheatBits |= 8;
        menus->ScheduleScreenSwitch(90);
        break;
    case 92:
        g_CheatBits |= 2;
        break;
    case 93:
        g_CheatBits |= 4;
        break;
    case 95:
        g_CheatBits = 0;
        break;
    case 702:
        menus->ScheduleScreenSwitch(42);
        break;
    case 701: {                         // may the game report how it is used
        MenuButton *button = (MenuButton *)item;
        s32 on = menus->params[PARAM_SHARE_USAGE];
        on = !on;
        if (!on)
            EA_SdkTrackingCall(30024);
        if (button->text) {
            delete button->text;
            button->text = 0;
        }
        if (on)
            button->text_id = 871;
        else
            button->text_id = 870;
        Menu_OptionsEvent(menus, item, on);
        button->PrepareComponent();
        menus->FindById(704)->PrepareComponent();
        break;
    }
    case 807:
        menus->ScheduleScreenSwitch(13);
        break;
    case 108:
        break;
    case 1310:
        menus->ScheduleScreenSwitch(8);
        break;
    case 1301:
        CTextManager_LoadLanguage(g_TextManager, 0);
        Text_LoadFontsByMask(g_TextManager, 0x440dd);
        menus->root->PrepareComponent();
        break;
    case 1302:
        CTextManager_LoadLanguage(g_TextManager, 1);
        Text_LoadFontsByMask(g_TextManager, 0x440dd);
        menus->root->PrepareComponent();
        break;
    case 1303:
        CTextManager_LoadLanguage(g_TextManager, 2);
        Text_LoadFontsByMask(g_TextManager, 0x440dd);
        menus->root->PrepareComponent();
        break;
    case 1304:
        CTextManager_LoadLanguage(g_TextManager, 3);
        Text_LoadFontsByMask(g_TextManager, 0x440dd);
        menus->root->PrepareComponent();
        break;
    case 1305:
        CTextManager_LoadLanguage(g_TextManager, 4);
        Text_LoadFontsByMask(g_TextManager, 0x440dd);
        menus->root->PrepareComponent();
        break;
    case 1306:                          // Japanese has fonts of its own
        CTextManager_LoadLanguage(g_TextManager, 5);
        Text_LoadFontsByMask(g_TextManager, 0x7801);
        menus->root->PrepareComponent();
        break;
    case 1501:                          // start the mission; asks first if that loses a saved game
        if (g_LevelStoreObject->IsSaveValid()) {
            menus->popup_screen = menus->FindById(23);
            menus->popup_screen->Show();
        } else {
            menus->SelectComponent(2301);
        }
        break;
    case 2301:                          // yes, start it
        AudioMessageQuerry_instance()->paused = false;
        StopMusic();
        ResolveRandomFaction();
        g_RedAlert3->SetAppState(4);
        menus->popup_screen = 0;
        menus->current_screen->Hide();
        CRedAlert3_UnloadBriefingSprite(g_RedAlert3);
        if (menus->current_screen->FindComponent(4102))
            menus->current_screen->ClearContainer1006();
        break;
    case 1508:
        ((MenuBriefing *)menus->current_screen->FindComponent(1510))->PrevMessage();
        break;
    case 1509:
        ((MenuBriefing *)menus->current_screen->FindComponent(1510))->NextMessage();
        break;
    case 1901:                          // to the next mission, or to the main menu after a skirmish
        menus->SetParam(PARAM_PLAYER_FACTION, g_PlayerFaction);
        menus->ClearMenuQueue();
        FreeMenuSpriteSheets(g_RedAlert3);
        if (menus->params[PARAM_LEVEL] > 8) {
            menus->ShowScreen(1, false);
            switch (g_PlayerFaction) {
            case 0:
                menus->ScheduleScreenSwitch(12);
                break;
            case 1:
                menus->ScheduleScreenSwitch(11);
                break;
            case 2:
                menus->ScheduleScreenSwitch(25);
                break;
            }
            menus->SelectComponent(503);
        } else {
            menus->ScheduleScreenSwitch(1);
        }
        break;
    case 2001:                          // play the lost mission again
        AudioMessageQuerry_instance()->paused = false;
        StopMusic();
        ResolveRandomFaction();
        g_RedAlert3->SetAppState(4);
        AudioMessageQuerry_instance()->Clear();
        break;
    case 2002: case 2003:
        if (g_MainMenuFlag)
            g_MainMenuFlag = false;
        menus->ClearMenuQueue();
        FreeMenuSpriteSheets(g_RedAlert3);
        menus->ScheduleScreenSwitch(1);
        AudioMessageQuerry_instance()->Clear();
        break;
    case 2601: {                        // host a game
        if (menus->params[PARAM_18] == 1 && !Net_HasUsableAddress()) {
            menus->popup_screen = menus->FindById(40);
            menus->popup_screen->Show();
            break;
        }
        menus->ScheduleScreenSwitch(27);
        menus->SetParam(PARAM_LEVEL, 1);
        CBaseMenu *maps = menus->pending_screen->FindComponent(218);
        maps->focused->SelectComponent(maps->focused);
        break;
    }
    case 2604:
        menus->SetParam(PARAM_18, 1);
        if (g_UsageTrackingOn)
            EA_SdkTrackingCall(50008);
        break;
    case 2605:
        menus->SetParam(PARAM_18, 0);
        if (g_UsageTrackingOn)
            EA_SdkTrackingCall(50005);
        break;
    case 2904: {                        // a game in the list of those found
        menus->FindById(2901)->Enable();
        s32 at = item->GetIndex(-1);
        PStrCpyN(g_GameClient->peer_name, g_GameClient->servers[at].name, PStrLen(g_GameClient->servers[at].name) + 1);
        break;
    }
    case 2602:                          // look for games
        if (menus->params[PARAM_18] == 1 && !Net_HasUsableAddress()) {
            menus->popup_screen = menus->FindById(40);
            menus->popup_screen->Show();
            break;
        }
        if (!g_GameClient)
            g_GameClient = new GameClient;
        if (g_GameServer) {
            g_GameServer->ResetConnections();
            if (g_GameServer) {
                delete g_GameServer;
                g_GameServer = 0;
            }
        }
        g_GameClient->SetLinkType(menus->params[PARAM_18]);
        g_MultiplayerFlag = 2;
        CRedAlert3_SetGameMode(g_RedAlert3, 1);
        g_RedAlert3->GetOpponent()->SetConnection(g_GameClient);
        if (g_GameClient->StartSearch()) {
            CRedAlert3_SetFlagEC(g_RedAlert3, true);
            menus->ScheduleScreenSwitch(29);
        }
        break;
    case 2701:                          // the map is chosen: open the game to others
        if (!g_GameServer)
            g_GameServer = new GameServer;
        if (g_GameClient) {
            g_GameClient->ResetConnections();
            if (g_GameClient) {
                delete g_GameClient;
                g_GameClient = 0;
            }
        }
        g_GameServer->SetLinkType(menus->params[PARAM_18]);
        g_MultiplayerFlag = 1;
        menus->SetParam(PARAM_PLAYER_MONEY, 2000);
        menus->SetParam(PARAM_PLAYER_FACTION, g_PlayerFaction);
        if (g_GameServer->StartHosting()) {
            CRedAlert3_SetGameMode(g_RedAlert3, 1);
            g_RedAlert3->GetOpponent()->SetConnection(g_GameServer);
            CBaseMenu *sides, *hidden;
            if (g_ExpansionOwned) {
                hidden = menus->FindById(2816);
                sides = menus->FindById(2817);
            } else {
                hidden = menus->FindById(2817);
                sides = menus->FindById(2816);
            }
            hidden->Hide();
            sides->Show();
            sides->FindComponent(g_PlayerFaction + 2800 + 3)->Select();
            CRedAlert3_SetFlagEC(g_RedAlert3, true);
            menus->ScheduleScreenSwitch(28);
        }
        break;
    case 2801: {                        // the host starts the game
        void *message = NetPacker_EncapsulateSetFaction(1, g_PlayerFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(message);
        message = NetPacker_EncapsulateSetFaction(2, g_AiFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(message);
        ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->SendSystemMessage(15);
        ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->SendSystemMessage(3);
        ((ComboBox *)menus->FindById(32)->FindComponent(2807))->SelectItem(g_PlayerFaction);
        ((ComboBox *)menus->FindById(32)->FindComponent(2808))->SelectItem(g_AiFaction);
        ResolveRandomFaction();
        message = NetPacker_EncapsulateSetFaction(1, g_PlayerFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(message);
        message = NetPacker_EncapsulateSetFaction(2, g_AiFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(message);
        g_GameServer->SendAllBuffers();
        g_RedAlert3->SetAppState(4);
        menus->ShowScreen(32, false);
        break;
    }
    case 2802:                          // the host leaves the lobby, or throws the other player out
        if (g_GameServer->state == 3) {
            g_GameServer->SendSystemMessage(2);
            CBaseMenu *button = menus->FindById(id);
            button->text_id = 65;
            button->PrepareComponent();
        } else {
            g_GameServer->ResetConnections();
            g_RedAlert3->GetOpponent()->SetConnection(0);
            CRedAlert3_SetGameMode(g_RedAlert3, 0);
            menus->SelectComponent(60);
        }
        break;
    case 2902:
        g_GameClient->ResetConnections();
        g_RedAlert3->GetOpponent()->SetConnection(0);
        CRedAlert3_SetGameMode(g_RedAlert3, 0);
        menus->SelectComponent(60);
        break;
    case 2901:
    {
        s32 at = menus->current_screen->FindComponent(2903)->focused->GetIndex(-1);
        g_GameClient->JoinServer(at);
        break;
    }
    case 3001:                          // the client leaves the lobby
        g_GameClient->SendSystemMessage(2);
        g_GameClient->SendAllBuffers();
        g_GameClient->ResetConnections();
        if (g_GameClient->StartSearch()) {
            menus->SelectComponent(60);
        } else {
            menus->SelectComponent(60);
            menus->SelectComponent(2902);
        }
        break;
    case 2803: case 2804: case 2805: case 2806:
        menus->SetParam(PARAM_PLAYER_FACTION, item->menu_id - 2803);
        ((ComboBox *)menus->current_screen->FindComponent(2807))->SelectItem(g_PlayerFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(NetPacker_EncapsulateSetFaction(1, g_PlayerFaction));
        break;
    case 3002: case 3003: case 3004: case 3005:
        menus->SetParam(PARAM_PLAYER_FACTION, item->menu_id - 3002);
        ((ComboBox *)menus->current_screen->FindComponent(3006))->SelectItem(g_PlayerFaction);
        g_RedAlert3->GetOpponent()->WriteSetFaction(NetPacker_EncapsulateSetFaction(2, g_PlayerFaction));
        break;
    case 4101:
        menus->ScheduleScreenSwitch(26);
        break;
    case 325:
        menus->SetParam(PARAM_DIFFICULTY, 0);
        g_Difficulty = menus->params[PARAM_DIFFICULTY];
        break;
    case 326:
        menus->SetParam(PARAM_DIFFICULTY, 1);
        g_Difficulty = menus->params[PARAM_DIFFICULTY];
        break;
    case 327:
        menus->SetParam(PARAM_DIFFICULTY, 2);
        g_Difficulty = menus->params[PARAM_DIFFICULTY];
        break;
    default:
        return 0;
    }
    return 1;
}

void MenuManager::SelectComponent(s32 id)
{
    Menu_FrontEndEvent(this, FindById(id));
}
