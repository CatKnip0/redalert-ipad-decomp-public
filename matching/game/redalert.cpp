// The application object: start, the frame, states, touches and loading; with it the options file and the sprite sheets.
#include "app.h"
#include "particles.h"
#include "player.h"
#include "level.h"
#include "sprites.h"
#include "keys.h"
#include "gles.h"
#include "touch.h"

struct FILE;
extern "C" FILE *fopen(const char *path, const char *mode);
extern "C" u32 fread(void *to, u32 size, u32 count, FILE *file);
extern "C" u32 fwrite(const void *from, u32 size, u32 count, FILE *file);
extern "C" int fseek(FILE *file, long to, int from);
extern "C" long ftell(FILE *file);
extern "C" int fflush(FILE *file);
extern "C" int fclose(FILE *file);
extern "C" s32 _PStrCmp(const char *a, const char *b);
extern "C" u32 mach_host_self();
extern "C" int host_page_size(u32 host, u32 *size);
extern "C" int host_statistics(u32 host, int flavor, int *info, u32 *count);

void PSleep(s32 ms);
const char *GetDocumentsPath(const char *name);
s32 SDKUtils_getCurrentLanguage();
cSprite *XSprite_loadSprite(s32 sprite, s32 texture);
CKeyController *CKeyController_GetInstance();
void Touch_HandleEvents(CKeyController *keys, u32 flags, s32 x, s32 y, u32 time);
void CKeyController_SetDragTouchObject(CKeyController *keys, s32 finger, s32 x, s32 y, u32 time);
void SetupBatcherForViewport(PDisplayProperties properties);
void MTX_HandleAdTouch(CRedAlert3 *app, s32 x, s32 y, s32 kind);

cSprite **g_SpriteTable;
s32 g_DeviceType;
s32 g_MenuThemeFlag;

struct AdText { s32 id; const u16 *text; s32 length; s32 pad_c; };
struct AdTicker {
    bool shown;
    s32 last, text_x, current;
    float x, y, w, h;
    AdText text[1];
};
struct AdBanner { bool shown; float x, y, w, h; };
extern AdTicker g_AdTicker;
extern AdBanner g_MtxBanner;
void MTX_OpenAd(s32 id);
void P3D_ReconfigureDisplay(GLES *gl);
void Script_Scripts_Clean();
void FreeSpriteSheets26To28(CRedAlert3 *app);
struct Options {                        // options.ini, in the order of the variables
    float music_volume, sfx_volume;
    s32 analytics, version, theme, difficulty;
};
Options g_Options;
MenuManager *g_MenuManager;
CRedAlert3 *g_RedAlert3;
fixed g_FrameDtSeconds;
s32 g_GameTime, g_PrevGameTime, g_LastFrameMs;
s32 g_Difficulty;

// what else the program's core uses
struct PVFS { u8 pad_0[0x30]; bool OpenVFS(const char *name); s32 Open(const char *name, s32 mode); };
class SDKGraphics;
struct PCanvas { u8 pad_0[0x40]; SDKGraphics *graphics; };
struct App { u8 pad_0[0x10]; PCanvas *canvas; u8 pad_14[0x60 - 0x14]; PVFS vfs; };
struct CDeletable { virtual ~CDeletable(); };
struct CMusicFile { virtual ~CMusicFile(); };
struct P3D { ~P3D(); };
struct MapIndex { MapIndex(); ~MapIndex(); void LoadIfPresent(); };
struct TextStr {
    TextStr(const u16 *from, s32 at, s32 end);
    ~TextStr();
    struct StrRep *rep;
};
struct CTextManager;
class CLevelStore { public: void SaveToLevelStore(); void LoadEssentialInfo(); void Restore(s32 invalidate); };
struct Connector {
    virtual ~Connector();
    virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24();
    virtual void SetLastLoop();                // vt+0x28
    virtual bool IsConnected();         // vt+0x2c
    virtual void Reconnect();           // vt+0x30
    u8 pad_4[0x450 - 4];
    s32 busy;                           // 0x450
};
struct Connection {
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual void v18(); virtual void v1c(); virtual void v20();
    virtual void Update();              // vt+0x24
    virtual void Close();               // vt+0x28
    u8 pad_4[0x28 - 4];
    s32 state;                          // 0x28
    u8 pad_2c[0x464 - 0x2c];
    s32 silent_ms;                      // 0x464
};
struct WifiInterface { void ResetPing(s32 start); void SendSystemMessage(s32 message); };
struct AudioMessageQueue { u8 pad_0[0x98]; AudioDevice *audio; u8 pad_9c[4]; bool level_music; };
struct OnlinePlayer : Player {
    OnlinePlayer();
    virtual void AI_Init(); virtual void AI_Clean(); virtual void AI_Release(); virtual void Update();
    u8 pad[0x838 - sizeof(Player)];
};
struct MasterAI : Player {
    virtual void AI_Init(); virtual void AI_Clean(); virtual void AI_Release(); virtual void Update();
};

#define HUD_FIELD(at) (*(s32 *)((u8 *)g_Hud + (at)))
#define HUD_BYTE(at) (*((bool *)g_Hud + (at)))

extern App *g_App;
extern s32 g_ExpansionOwned, g_Objectives, g_UsageTrackingOn, g_FlagsIniValue, g_FirstRun, g_InvalidateSaves;
extern s32 g_DebugDtMs, g_MusicRestartFlag;
extern s8 g_Language;
u32 g_TickerTime, g_TickerNow;
s32 g_FramesDrawn, g_TrianglesDrawn;
extern CTextManager *g_TextManager;
extern Player *g_MasterAI, *g_OnlinePlayer;
extern CLevelStore *g_LevelStoreObject;
extern PRand g_PRand;
s32 g_ExpansionLoaded, g_MenuSkinLoaded, g_FreeMemory, g_UsedMemory;
MapIndex *g_MapIndex;
TextStr *g_AppString, *g_TickerText;
Connector *g_ConnectorA, *g_ConnectorB;
bool g_MenuMusicEnabledFlag, g_LowDiskSpace, g_ServerMessageShown, g_LostConnection, g_ResumeWaiting;

const char *GetPreferredLang();
void PSetTls(void *value);
void *PGetTls();
u32 PTickCount();
void CTextManager_CreateInstance(s32 mask, s32 a);
void Text_DestroyManager();
void Text_LoadAllLanguageFolders(MapIndex *maps, CTextManager *texts);
void SDKUtils_setCurrentLanguage(s32 language);
void CTextManager_LoadLanguage(CTextManager *texts, s32 language);
void Text_LoadFontsByMask(CTextManager *texts, s32 mask);
void SDKUtils_setGraphics(SDKGraphics *graphics);
void Stub_3c8a0(CTextManager *texts, s32 mask);
void XSprite_SetGraphics(SDKGraphics *graphics);
void XSprite_static_ctor();
void XSprite_static_dtor();
void SDKGraphics_ReInitGL(SDKGraphics *graphics);
void SDKGraphics_flush(SDKGraphics *graphics);
void HUD_InitLayoutConstants(bool big);
void cHUD_Update(cHUD *hud, u32 ms);
void cHUD_SetState(cHUD *hud, s32 state);
void HUD_ShowMessage(cHUD *hud, s32 a, s32 b, s32 c, s32 text, s32 d, s32 e, s32 f, s32 g, s32 h);
void cHUD_ShowRightMenu(cHUD *hud, bool a);
void HUD_PlacementAbort(cHUD *hud);
void HUD_DestroyAll();
void HUD_Create();
void HUD_CreateB();
void HUD_CreateC();
s32 HUD_Draw(cHUD *hud, GLES *gl);
s32 cHUD_RenderSel(cHUD *hud, GLES *gl, s32 second, bool first);
s32 cHUD_RenderLines(cHUD *hud, GLES *gl);
s32 DrawEntityShadows(cHUD *hud, GLES *gl, bool first);
bool CRedAlert3_InitGL(CRedAlert3 *app);
void CRedAlert3_Draw(CRedAlert3 *app);
void MtxTicker_SetVisible(bool visible);
void SpriteBatch_SetClipRect(SDKGraphics *graphics, s32 x, s32 y, s32 w, s32 h);
void CTextManager_SetCurrentFont(CTextManager *texts, s32 style);
s32 SDKUtils_getStringSize(const TextStr *text);
void CTextManager_DrawText(void *manager, TextStr *text, s32 x, s32 y, s32 flags);
void CTextManager_DrawText(CTextManager *texts, s32 id, s32 x, s32 y, s32 flags);
void RenderLine(GLES *gl, const PVector3 *from, const PVector3 *to, s32 r, s32 g, s32 b, s32 a);
void CRedAlert3_UpdateInput(CRedAlert3 *app, u32 ms);
void Level_UpdateLevel(u32 ms);
void SelectionLists_Unused();
void CSceneManager_Update(CSceneManager *scene, u32 ms);
void Menu_OptionsEvent(MenuManager *menu, class CBaseMenu *current);
void MenuManager_RefreshContinue(MenuManager *menu);
class CBaseMenu *CMenu_PopMenuScreen(MenuManager *menu);
void MTX_ServerMessage();
void DisableIdleTimer(bool disabled);
void App_HideWaitAlert();
AudioDevice *CreateAudio(float music, float sfx);
PDisplay *PDisplay_Get3D(PGameDispatcher *app, PDisplayProperties *wanted, void *wanted3d, s32 index);
GLES *P3D_Create(PDisplay *display, void *surface);
AudioMessageQueue *AudioMessageQuerry_instance();
void AudioMessageQuerry_update();
void Waypoints_Clear();
void Areas_Clear();
void Objectives_Clear();
void DestroyEntityPool();
void FreeLevelAssets();
void deleteArrFunc(void *block);
void PreloadAssetsSlice();
void CLevelStore_LoadCampaign();
void CreatePlayers();
extern "C" void AudioSessionSetActive(u32 active);
extern "C" void AudioSessionSetProperty(u32 id, u32 size);
void Touch_GestureHandlerD(CKeyController *keys, u32 time);
void Options_Save(bool options, bool flags);
void Level_ReloadLevel(s32 stage, u8 from_save);
void MusicChannel_Play(MusicChannel *channel, u32 flags, AudioDevice *audio);
Player *OnlinePlayer_GetInstance();
Player *MasterAI_GetInstance();

static inline void ResetGesture(CKeyController *keys)
{
    keys->gesture = GESTURE_NONE;
    keys->tap_state = 1;
    keys->previous_gesture = GESTURE_NONE;
    keys->drag_dy = 0;
    keys->drag_dx = 0;
    keys->v48 = 0;
    keys->v44 = 0;
    keys->zoom = 0;
}

class CBaseMenu {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual void DrawMinimized(); virtual void v1c(); virtual void v20(); virtual void OnSelectComponent(); virtual void v28(); virtual void v2c();
    virtual void v30(); virtual void v34(); virtual void v38(); virtual void v3c(); virtual void v40(); virtual void v44();
    virtual void v48(); virtual void v4c(); virtual void v50(); virtual void v54(); virtual void v58();
    virtual void Show();                // vt+0x5c
    virtual void Enable();              // vt+0x60
    virtual void Disable();             // vt+0x64
    CBaseMenu *FindComponent(s32 id);
    u8 pad_4[0x10 - 4];
    u16 id;                             // 0x10
    u8 flags;                           // 0x12
};

static inline __attribute__((always_inline)) void FreeSheet(s32 i)
{
    if (g_SpriteTable[i]) {
        delete g_SpriteTable[i];
        g_SpriteTable[i] = 0;
    }
}

// the texture is another sheet's
static inline __attribute__((always_inline)) void FreeSharedSheet(s32 i)
{
    if (g_SpriteTable[i]) {
        g_SpriteTable[i]->textures[0] = 0;
        FreeSheet(i);
    }
}

static inline bool Is(CRedAlert3 *app, s32 screen) { return app->screen == screen; }

void SetupBatcherForViewport(PDisplayProperties properties)
{
    s32 width = properties.width, height = properties.height;
    if (width == 1024 && height == 768)
        g_DeviceType = 7;
    else
        g_DeviceType = 3;
}

bool isIPad()
{
    return g_DeviceType == 7;
}

void CRedAlert3::OnRedraw()
{
    display->Flip(0);
}

bool CRedAlert3_collPointBox(s32 x, s32 y, s32 left, s32 top, s32 width, s32 height)
{
    if (x >= left && x <= left + width)
        if (y >= top && y <= top + height)
            return true;
    return false;
}

void CRedAlert3_SetGameMode(CRedAlert3 *app, s32 value)
{
    if (value == 0)
        g_MultiplayerFlag = 0;
    app->online = value;
}

void Game_SetMusicVolume(CRedAlert3 *app, u32 volume)
{
    app->audio->SetVBRVolume(volume);
    app->music_volume = volume;
    g_Options.music_volume = volume * (1.0f / 65536);
}

void Game_SetSfxVolume(CRedAlert3 *app, u32 volume)
{
    app->audio->SetPCMVolume(volume);
    app->sfx_volume = volume;
    g_Options.sfx_volume = volume * (1.0f / 65536);
}

void CRedAlert3::SetFlagEC(bool value)
{
    waiting = value;
}

void ReloadLevelRadarTexture()
{
    g_SpriteTable[29]->RemImage(0);
    g_SpriteTable[29]->loadSpriteGraphics(g_CurrentLevelInfo->radar_texture, 0);
}

void CRedAlert3_GetMemoryInfo(s32 *free_bytes, s32 *used_bytes)
{
    s32 stats[15];
    u32 host = mach_host_self();
    u32 count = 15;
    u32 page;
    host_page_size(host, &page);
    host_statistics(host, 2, stats, &count);
    *used_bytes = (stats[1] + stats[2] + stats[3]) * page;
    *free_bytes = (s32)page * stats[0];
}

void FreeLevelSprites(CRedAlert3 *app)
{
    FreeSheet(7);
    FreeSheet(9);
    FreeSheet(10);
    FreeSheet(11);
    FreeSheet(12);
    FreeSheet(6);
    FreeSharedSheet(13);
    FreeSheet(26);
    FreeSheet(27);
    FreeSheet(28);
}

void SkinReloadFreeSprites(CRedAlert3 *app, s32 japan)
{
    if (japan) {
        FreeSheet(5);
        g_SpriteTable[20] = 0;
        FreeSheet(14);
        g_SpriteTable[8] = 0;
        FreeSheet(18);
        FreeSheet(19);
    } else {
        FreeSheet(20);
        FreeSheet(14);
        FreeSheet(18);
        FreeSheet(19);
    }
    FreeSharedSheet(1);
}

void FreeSpriteSheets26To28(CRedAlert3 *app)
{
    FreeSheet(26);
    FreeSheet(27);
    FreeSheet(28);
}

void FreeMenuSpriteSheets(CRedAlert3 *app)
{
    FreeSheet(4);
    FreeSheet(2);
}

void FreeMenuSprites(CRedAlert3 *app, bool hud_too)
{
    FreeSheet(17);
    FreeSheet(19);
    FreeMenuSpriteSheets(app);
    if (g_MenuThemeFlag) {
        FreeSheet(5);
        g_SpriteTable[20] = 0;
        FreeSheet(14);
        g_SpriteTable[8] = 0;
    } else {
        FreeSheet(20);
        FreeSheet(14);
    }
    if (hud_too)
        FreeSpriteSheets26To28(app);
}

void CRedAlert3_UnloadBriefingSprite()
{
    FreeSheet(3);
}

void LoadFactionHudSprites(CRedAlert3 *app, s32 faction)
{
    switch (faction) {
    case 0:
        FreeSheet(27);
        FreeSheet(28);
        if (!g_SpriteTable[26])
            g_SpriteTable[26] = XSprite_loadSprite(66, 67);
        break;
    case 1:
        FreeSheet(26);
        FreeSheet(28);
        if (!g_SpriteTable[27])
            g_SpriteTable[27] = XSprite_loadSprite(68, 69);
        break;
    case 2:
        FreeSheet(26);
        FreeSheet(27);
        if (!g_SpriteTable[28])
            g_SpriteTable[28] = XSprite_loadSprite(70, 71);
        break;
    }
}

void UnloadLevel(CRedAlert3 *app)
{
    Pathfinder_Shutdown();
    FreeLevelSprites(app);
    for (s32 i = 0; i < 1658; i++) {
        if (g_EntitySlotInUse[i] == 1)
            g_EntityPool[i]->Destructor();
        g_EntitySlotInUse[i] = 0;
    }
    FreeUnitMeshSlots();
    Level_UnLoadLevelTextures();
    ResetProductionSlots();
    CSceneManager::GetInstance()->ClearNodes();
    Script_Scripts_Clean();
    LoadFactionHudSprites(app, 0);
}

void LoadMenuSpriteSet(CRedAlert3 *app, s32 step)
{
    switch (step) {
    case 0:
        g_SpriteTable[17] = XSprite_loadSprite(49, 50);
        break;
    case 1:
        if (g_MenuThemeFlag) {
            g_SpriteTable[5] = XSprite_loadSprite(61, 62);
            g_SpriteTable[20] = g_SpriteTable[5];
        } else
            g_SpriteTable[20] = XSprite_loadSprite(59, 60);
        break;
    case 2:
        if (g_MenuThemeFlag) {
            g_SpriteTable[14] = XSprite_loadSprite(44, 45);
            g_SpriteTable[8] = g_SpriteTable[14];
        } else
            g_SpriteTable[14] = XSprite_loadSprite(42, 43);
        break;
    case 3:
        if (g_MenuThemeFlag)
            g_SpriteTable[19] = XSprite_loadSprite(56, 58);
        else
            g_SpriteTable[19] = XSprite_loadSprite(56, 57);
        break;
    }
}

void LoadBriefingMapPair(CRedAlert3 *app, s32 map)
{
    FreeSheet(3);
    s32 pair = map / 2 * 2;
    g_SpriteTable[3] = XSprite_loadSprite(pair + 4, pair + 5);
}

void LoadHudSprites(CRedAlert3 *app, s32 step)
{
    switch (step) {
    case 0:
        FreeLevelSprites(app);
        g_SpriteTable[7] = XSprite_loadSprite(32, 33);
        break;
    case 1:
        g_SpriteTable[9] = XSprite_loadSprite(34, 35);
        break;
    case 2:
        g_SpriteTable[10] = XSprite_loadSprite(36, 37);
        break;
    case 3:
        g_SpriteTable[11] = XSprite_loadSprite(38, 39);
        break;
    case 4:
        g_SpriteTable[12] = XSprite_loadSprite(40, 41);
        break;
    case 5:
        LoadFactionHudSprites(app, g_PlayerFaction);
        switch (g_PlayerFaction) {
        case 0:
            g_SpriteTable[6] = XSprite_loadSprite(28, 29);
            g_SpriteTable[13] = XSprite_loadSprite(63, -1);
            g_SpriteTable[13]->SetTexture(g_SpriteTable[26]->textures[0], 0);
            break;
        case 1:
            g_SpriteTable[6] = XSprite_loadSprite(28, 30);
            g_SpriteTable[13] = XSprite_loadSprite(64, -1);
            g_SpriteTable[13]->SetTexture(g_SpriteTable[27]->textures[0], 0);
            break;
        case 2:
            g_SpriteTable[6] = XSprite_loadSprite(28, 31);
            g_SpriteTable[13] = XSprite_loadSprite(65, -1);
            g_SpriteTable[13]->SetTexture(g_SpriteTable[28]->textures[0], 0);
            break;
        }
        break;
    }
}

void LoadMenuFactionSprites(CRedAlert3 *app, s32 japan)
{
    if (japan) {
        g_SpriteTable[5] = XSprite_loadSprite(61, 62);
        g_SpriteTable[20] = g_SpriteTable[5];
        g_SpriteTable[14] = XSprite_loadSprite(44, 45);
        g_SpriteTable[8] = g_SpriteTable[14];
        g_SpriteTable[18] = XSprite_loadSprite(54, 55);
        g_SpriteTable[19] = XSprite_loadSprite(56, 58);
    } else {
        g_SpriteTable[20] = XSprite_loadSprite(59, 60);
        g_SpriteTable[14] = XSprite_loadSprite(42, 43);
        g_SpriteTable[18] = XSprite_loadSprite(52, 53);
        g_SpriteTable[19] = XSprite_loadSprite(56, 57);
    }
    FreeSheet(31);
    g_SpriteTable[31] = XSprite_loadSprite(26, 27);
    FreeSheet(32);
    if (japan)
        g_SpriteTable[32] = XSprite_loadSprite(47, 48);
    else
        g_SpriteTable[32] = XSprite_loadSprite(46, 48);
    g_SpriteTable[1] = XSprite_loadSprite(51, -1);
    g_SpriteTable[1]->SetTexture(g_SpriteTable[18]->textures[0], 0);
}

void LoadMenuSprites(CRedAlert3 *app)
{
    g_SpriteTable[17] = XSprite_loadSprite(49, 50);
    g_SpriteTable[29] = XSprite_loadSprite(72, 78);
    LoadMenuFactionSprites(app, g_MenuThemeFlag);
    LoadFactionHudSprites(app, 0);
}

void LoadEndScreens(CRedAlert3 *app)
{
    s32 screen = g_MenuManager->GetCurrentScreenId();
    if (screen == 19 || screen == 24 || screen == 20) {
        g_SpriteTable[4] = XSprite_loadSprite(20, 21);
        if (g_DeviceType == 7)
            g_SpriteTable[30] = XSprite_loadSprite(24, 25);
    } else if (screen == 31)
        g_SpriteTable[2] = XSprite_loadSprite(22, 23);
}

void LoadFonts(CRedAlert3 *app)
{
    if (g_SpriteTable) {
        for (s32 i = 0; i < (s32)(((u32 *)g_SpriteTable)[-1] / 4); i++) {
            if (i == 8)
                g_SpriteTable[8] = 0;
            else if (g_MenuThemeFlag && i == 20)
                g_SpriteTable[20] = 0;
            else if (i == 1 || i == 13)
                FreeSharedSheet(i);
            else
                FreeSheet(i);
        }
    } else {
        g_SpriteTable = (cSprite **)newArrFunc(4, 33);
        for (s32 i = 0; i < (s32)(((u32 *)g_SpriteTable)[-1] / 4); i++)
            g_SpriteTable[i] = 0;
    }
}

bool CRedAlert3::OnInput()
{
    if (keys & 0x40)
        Exit(0);
    return true;
}

s32 CRedAlert3::OnEvent(u32 event, s32 a, s32 b)
{
    PSleep(600);
    if (event == 32) {
        P3D_ReconfigureDisplay(gles);
        display->GetProperties(&properties);
        return 1;
    }
    return PGameDispatcher::OnEvent(event, a, b);
}

static inline bool HasMenu(MenuManager *manager) { return manager->Current() != 0; }

void MTX_HandleAdTouch(CRedAlert3 *app, s32 x, s32 y, s32 kind)
{
    if (!Is(app, 2) || kind != 1)
        return;
    if (!g_MenuManager)
        return;
    if (!HasMenu(g_MenuManager))
        return;
    if (g_MenuManager->Current()->id == 1) {
        if (g_AdTicker.shown && x > g_AdTicker.x && x < g_AdTicker.x + g_AdTicker.w
            && y > g_AdTicker.y && y < g_AdTicker.y + g_AdTicker.h) {
            MTX_OpenAd(g_AdTicker.current);
            return;
        }
        if (g_MtxBanner.shown && x > g_MtxBanner.x && x < g_MtxBanner.x + g_MtxBanner.w
            && y > g_MtxBanner.y && y < g_MtxBanner.y + g_MtxBanner.h)
            MTX_OpenAd(-1);
    }
}

void CRedAlert3::ForwardTouchToMenu(s32 x, s32 y, u16 kind)
{
    s32 state = kind;
    if (screen == 2 || screen == 3)
        g_MenuManager->UpdateTapState(state, x, y);
    MTX_HandleAdTouch(this, x, y, kind);
}

static inline bool IsPlaying(CRedAlert3 *app) { return app->screen == 1; }
static inline bool IsInMenu(CRedAlert3 *app) { return app->screen == 3; }
static inline void EnterScreenMode(SDKGraphics *graphics)
{
    if (!graphics->screen_mode) {
        s32 x = graphics->origin.saved_x;
        graphics->origin.y = graphics->origin.saved_y;
        graphics->origin.x = x;
        graphics->scale_x = graphics->saved_scale_x;
        graphics->screen_mode = true;
    }
}

static inline void ForgetOnScreen(CSelectionManager *selection)
{
    selection->on_screen_count = 0;
    selection->remembered_count = 0;
}

// The advertisements' line of text in the main menu, one after the other.
void DrawMtxTicker(CRedAlert3 *app, bool visible)
{
    MtxTicker_SetVisible(visible);
    if (!visible || !g_AdTicker.shown)
        return;
    if (!g_TickerText) {
        s32 i = g_AdTicker.current;
        while (!g_AdTicker.text[i].text) {
            i++;
            if (i > g_AdTicker.last)
                i = 0;
            if (i == g_AdTicker.current)
                break;
        }
        if (!g_AdTicker.text[i].text)
            return;
        g_TickerText = new TextStr(g_AdTicker.text[i].text, 0, g_AdTicker.text[i].length);
        if (!g_TickerText)
            return;
    }
    SpriteBatch_SetClipRect(g_App->canvas->graphics, (s32)g_AdTicker.x, (s32)g_AdTicker.y, (s32)g_AdTicker.w, (s32)(g_AdTicker.h + 20.0f));
    CTextManager_SetCurrentFont(g_TextManager, 0x10);
    CTextManager_DrawText(g_TextManager, g_TickerText, g_AdTicker.text_x, (s32)g_AdTicker.y, 1);
    g_TickerNow = PTickCount();
    u32 step = g_TickerNow - g_TickerTime;
    step /= 10;
    if (step == 0)
        step = 1;
    if (step > 5)
        step = 5;
    g_AdTicker.text_x -= step;
    g_TickerTime = g_TickerNow;
    if (g_AdTicker.text_x < g_AdTicker.x - SDKUtils_getStringSize(g_TickerText)) {
        g_AdTicker.text_x = (s32)(g_AdTicker.x + g_AdTicker.w);
        g_AdTicker.current++;
        if (g_AdTicker.current > g_AdTicker.last)
            g_AdTicker.current = 0;
        if (g_TickerText) {
            delete g_TickerText;
            g_TickerText = 0;
        }
    }
}

void DrawLoadingScreen(CRedAlert3 *app)
{
    SDKGraphics *graphics = g_App->canvas->graphics;
    SDKGraphics_ReInitGL(graphics);
    app->gles->glMatrixMode(0x1701);
    app->gles->glLoadIdentity();
    app->gles->glMatrixMode(0x1700);
    app->gles->glLoadIdentity();
    app->gles->glClear(0x4100);
    if (app->online != 1) {
        if (SDKUtils_getCurrentLanguage() == 1)
            g_SpriteTable[0]->DrawFrame(5, 0, 0, 0);
        else if (SDKUtils_getCurrentLanguage() == 3)
            g_SpriteTable[0]->DrawFrame(6, 0, 0, 0);
        else
            g_SpriteTable[0]->DrawFrame(4, 0, 0, 0);
        if (g_MenuThemeFlag) {
            if (g_DeviceType == 7)
                g_SpriteTable[0]->DrawArcModule(2, 125, 551, 0, app->loading + 1);
            else
                g_SpriteTable[0]->DrawArcModule(2, 21, 223, 0, app->loading + 1);
        } else {
            if (g_DeviceType == 7)
                g_SpriteTable[0]->DrawArcModule(2, 109, 492, 0, app->loading + 1);
            else
                g_SpriteTable[0]->DrawArcModule(2, 18, 192, 0, app->loading + 1);
        }
        CTextManager_SetCurrentFont(g_TextManager, 0x4000);
        if (g_DeviceType == 7)
            CTextManager_DrawText(g_TextManager, 763, 512, 736, 34);
        else
            CTextManager_DrawText(g_TextManager, 763, 240, 318, 34);
    } else
        g_MenuManager->Draw((GLES *)graphics, 0, 0);
    SDKGraphics_flush(graphics);
}

bool CRedAlert3_InitGL(CRedAlert3 *app)
{
    app->gles->glDisable(0xbe2);
    app->gles->glDisable(0xb90);
    app->gles->glDisable(0x803a);
    app->gles->glDisable(0xc11);
    app->gles->glEnable(0xb71);
    app->gles->glDepthFunc(0x203);
    app->gles->glEnable(0xb44);
    app->gles->glFrontFace(0x900);
    app->gles->glCullFace(0x405);
    app->gles->glHint(0xc50, 0x1102);
    app->gles->glEnable(0xde1);
    app->gles->glTexEnvx(0x2300, 0x2200, 0x2100);
    app->gles->glDepthMask(1);
    app->gles->glColor4x(0, 0, 0, FIXED(1));
    app->gles->glDisable(0xc11);
    app->gles->glTexParameterx(0xde1, 0x2801, 0x2601);
    app->gles->glTexParameterx(0xde1, 0x2800, 0x2601);
    app->gles->glDisableClientState(0x8076);
    app->gles->glEnableClientState(0x8074);
    app->gles->glEnableClientState(0x8078);
    app->gles->glEnable(0xbc0);
    app->gles->glAlphaFuncx(0x204, 0);
    return true;
}

void CRedAlert3_Draw(CRedAlert3 *app)
{
    g_FramesDrawn++;
    g_TrianglesDrawn = 0;
    app->gles->glMatrixMode(0x1700);
    app->gles->glLoadIdentity();
    CRedAlert3_InitGL(app);
    app->gles->glClear(0x100);
    if (HUD_FIELD(0x58) == 0)
        app->gles->glClear(0x4100);
    if (app->screen == 3 || HUD_FIELD(0x58) != 0) {
        if (Is(app, 0) || Is(app, 4) || app->screen == 5 || Is(app, 6)) {
            DrawLoadingScreen(app);
            DrawMtxTicker(app, false);
        } else if (app->screen == 2) {
            SDKGraphics *graphics = g_App->canvas->graphics;
            SDKGraphics_ReInitGL(graphics);
            app->gles->glMatrixMode(0x1701);
            app->gles->glLoadIdentity();
            app->gles->glClear(0);
            app->gles->glMatrixMode(0x1700);
            app->gles->glLoadIdentity();
            g_MenuManager->Draw((GLES *)graphics, 0, 0);
            if (g_MenuManager->Current())
                DrawMtxTicker(app, g_MenuManager->Current()->id == 1 ? true : false);
            SDKGraphics_flush(graphics);
            g_SelectionManager->pickable_count = 0;
            ForgetOnScreen(g_SelectionManager);
        } else if (app->skip_frame) {
            app->gles->glClear(0);
            app->gles->glClear(0x4100);
        } else {
            app->frames_shown++;
            if (app->frames_shown > 10) {
                CSceneManager::GetInstance();
                g_TrianglesDrawn += CSceneManager::GetInstance()->Render(app->gles);
                g_TrianglesDrawn += g_ParticleEngine->RenderPE(app->gles);
                if (g_SelectionManager->fog)
                    g_TrianglesDrawn += CSceneManager::GetInstance()->world->terrain->RenderFOW(app->gles);
                g_TrianglesDrawn += HUD_Draw(g_Hud, app->gles);
                if (app->screen == 3) {
                    SDKGraphics *graphics = g_App->canvas->graphics;
                    SDKUtils_setGraphics(graphics);
                    EnterScreenMode(graphics);
                    PVector3 zero(0, 0, 0);
                    RenderLine(app->gles, &zero, &zero, 255, 255, 255, 255);
                    SDKGraphics_ReInitGL(graphics);
                    app->gles->glMatrixMode(0x1701);
                    app->gles->glLoadIdentity();
                    app->gles->glMatrixMode(0x1700);
                    app->gles->glLoadIdentity();
                    g_MenuManager->Draw((GLES *)graphics, 0, 0);
                    SDKGraphics_flush(graphics);
                }
            } else
                app->gles->glClear(0x4100);
        }
    }
    SDKGraphics_flush(g_App->canvas->graphics);
    app->display->Flip(1);
}

void Options_GetMenuValues(CRedAlert3 *app)
{
    g_PlayerFaction = g_CurrentLevelInfo->player_faction;
    g_AiFaction = g_CurrentLevelInfo->ai_faction;
    g_PlayerMoney = g_CurrentLevelInfo->player_money;
    g_MenuManager->SetParam(11, g_PlayerFaction);
    g_MenuManager->SetParam(12, g_AiFaction);
    g_MenuManager->SetParam(10, g_PlayerMoney);
    g_MenuManager->SetParam(3, g_LevelIndex);
    g_MenuManager->SetParam(13, (s32)(g_Options.sfx_volume * 65536.0f));
    g_MenuManager->SetParam(14, (s32)(g_Options.music_volume * 65536.0f));
    g_MenuManager->SetParam(15, 0x10000);
    g_MenuManager->SetParam(20, g_MenuThemeFlag);
    g_MenuManager->SetParam(19, g_Options.analytics);
    g_MenuManager->SetParam(22, g_Options.difficulty);
}

static inline __attribute__((always_inline)) void SetLanguage(s32 language, s32 fonts)
{
    g_Language = language;
    SDKUtils_setCurrentLanguage(language);
    CTextManager_LoadLanguage(g_TextManager, language);
    Text_LoadFontsByMask(g_TextManager, fonts);
}

void DetectLanguage(CRedAlert3 *app)
{
    if (g_TextManager)
        Text_DestroyManager();
    CTextManager_CreateInstance(0x440dd, 0);
    Text_LoadAllLanguageFolders(g_MapIndex, g_TextManager);
    Text_DestroyManager();
    CTextManager_CreateInstance(0x440dd, 0);
    const char *language = GetPreferredLang();
    if (!_PStrCmp(language, "fr"))
        SetLanguage(1, 0x440dd);
    else if (!_PStrCmp(language, "it"))
        SetLanguage(2, 0x440dd);
    else if (!_PStrCmp(language, "de"))
        SetLanguage(3, 0x440dd);
    else if (!_PStrCmp(language, "es"))
        SetLanguage(4, 0x440dd);
    else if (!_PStrCmp(language, "ja"))
        SetLanguage(5, 0x7801);
    else
        SetLanguage(0, 0x440dd);
}

void LoadCustomMapList(CRedAlert3 *app)
{
    delete g_MapIndex;
    g_MapIndex = new MapIndex;
    g_MapIndex->LoadIfPresent();
}

Player *CRedAlert3::GetOpponent()
{
    if (online == 1)
        return OnlinePlayer_GetInstance();
    return MasterAI_GetInstance();
}

s32 PFile_OpenVFS(void *file, const char *name, s32 mode)
{
    CRedAlert3 *app = (CRedAlert3 *)PGetTls();
    if (!app->file_system)
        return 0;
    return ((PVFS *)app->file_system)->Open(name, mode);
}

void Options_Save(bool options, bool flags)
{
    if (g_LowDiskSpace)
        return;
    if (options) {
        FILE *file = fopen(GetDocumentsPath("options.ini"), "wb");
        g_Options.difficulty = g_Difficulty;
        fwrite(&g_Options.difficulty, 4, 1, file);
        g_Options.theme = g_MenuThemeFlag;
        fwrite(&g_Options.theme, 4, 1, file);
        fwrite(&g_Options.music_volume, 4, 1, file);
        fwrite(&g_Options.sfx_volume, 4, 1, file);
        fwrite(&g_Options.analytics, 4, 1, file);
        fwrite(&g_Options.version, 4, 1, file);
        fflush(file);
        fclose(file);
    }
    if (flags) {
        FILE *file = fopen(GetDocumentsPath("flags.ini"), "wb");
        s32 value = 3;
        fwrite(&value, 4, 1, file);
        fflush(file);
        fclose(file);
    }
}

static inline bool IsCurrentFormat(FILE *file)
{
    fseek(file, 0, 2);
    if (ftell(file) == 24)
        return true;
    return false;
}

void Options_Load()
{
    g_Options.music_volume = 1.0f;
    g_Options.sfx_volume = 1.0f;
    g_Options.analytics = 1;
    g_Options.version = 0;
    g_Options.theme = 0;
    g_Options.difficulty = 1;
    g_FirstRun = 0;
    g_InvalidateSaves = 0;
    FILE *options = fopen(GetDocumentsPath("options.ini"), "rb");
    FILE *level = fopen(GetDocumentsPath("level_store.sav"), "rb");
    FILE *campaign = fopen(GetDocumentsPath("RA_campaign.sav"), "rb");
    if (options) {
        if (IsCurrentFormat(options)) {
            fseek(options, 0, 0);
            fread(&g_Options.difficulty, 4, 1, options);
            fread(&g_Options.theme, 4, 1, options);
            fread(&g_Options.music_volume, 4, 1, options);
            fread(&g_Options.sfx_volume, 4, 1, options);
            fseek(options, 16, 0);
            fread(&g_Options.analytics, 4, 1, options);
            fread(&g_Options.version, 4, 1, options);
            if (g_Options.version < 182)
                g_InvalidateSaves = 1;
        } else {
            fseek(options, 0, 0);
            g_Options.difficulty = 1;
            fread(&g_Options.theme, 4, 1, options);
            fread(&g_Options.music_volume, 4, 1, options);
            fread(&g_Options.sfx_volume, 4, 1, options);
            g_InvalidateSaves = 1;
        }
        g_MenuThemeFlag = g_Options.theme;
        g_MenuSkinLoaded = g_Options.theme;
        g_Difficulty = g_Options.difficulty;
        fclose(options);
    } else {
        if (level || campaign)
            g_InvalidateSaves = 1;
        else
            g_FirstRun = 1;
    }
    g_UsageTrackingOn = g_Options.analytics;
    if (!g_LowDiskSpace) {
        g_FlagsIniValue = 3;
        FILE *flags = fopen(GetDocumentsPath("flags.ini"), "rb");
        if (flags) {
            fread(&g_FlagsIniValue, 4, 1, flags);
            fclose(flags);
        }
        flags = fopen(GetDocumentsPath("flags.ini"), "wb");
        s32 value = 4;
        fwrite(&value, 4, 1, flags);
        fflush(flags);
        fclose(flags);
    }
    if (level)
        fclose(level);
    if (campaign)
        fclose(campaign);
    g_Options.version = 182;
    Options_Save(true, false);
}

void Game_OnMusicStateChanged(s32 state)
{
    if (g_MenuManager && g_MenuManager->Root()) {
        g_MenuManager->FindById(8)->FindComponent(0x328)->v3c();
        g_MenuManager->FindById(38)->FindComponent(0x328)->v3c();
    }
    if (state == 1) {
        if (g_RedAlert3->screen) {
            if (!g_RedAlert3->music.file)
                g_MusicRestartFlag = 1;
            else
                MusicChannel_Play(&g_RedAlert3->music, 0, g_RedAlert3->audio);
        }
    } else
        g_RedAlert3->audio->stop();
}

void CRedAlert3::OnEnterBackground()
{
    Options_Save(true, true);
    switch (screen) {
    case 1:
    case 3:
        g_LevelStoreObject->SaveToLevelStore();
        break;
    }
}

s32 CRedAlert3::BeforeEntsRender()
{
    s32 count = cHUD_RenderSel(g_Hud, gles, 1, 0);
    count += cHUD_RenderLines(g_Hud, gles);
    CRedAlert3_InitGL(this);
    return count;
}

s32 CRedAlert3::AfterTerreinRender(bool first)
{
    s32 count = DrawEntityShadows(g_Hud, gles, first);
    count += cHUD_RenderSel(g_Hud, gles, 0, first);
    return count;
}

bool CRedAlert3::OnMouseMove(s32 x, s32 y, s32 finger)
{
    if (g_DeviceType == 7)
        y += 445;
    CKeyController *keys = CKeyController_GetInstance();
    CKeyController_SetDragTouchObject(keys, finger, x, y, ticker());
    ForwardTouchToMenu(x, y, 4);
    return true;
}

bool CRedAlert3::OnMouseButton(s32 x, s32 y, s32 finger, u32 flags)
{
    if (skip_frame)
        skip_frame = false;
    if (screen) {
        if (g_DeviceType == 7)
            y += 445;
        ForwardTouchToMenu(x, y, (flags & 1) ? 1 : 2);
        CKeyController *keys = CKeyController_GetInstance();
        Touch_HandleEvents(keys, flags, x, y, ticker());
    }
    return true;
}

bool CRedAlert3::Init()
{
    g_ExpansionOwned = 1;
    g_ExpansionLoaded = 1;
    PSleep(3000);
    display = PDisplay_Get3D(this, 0, 0, 0);
    if (!display)
        return false;
    display->GetProperties(&properties);
    SetupBatcherForViewport(properties);
    gles = P3D_Create(display, 0);
    if (!gles)
        return false;
    gles->glMatrixMode(0x1700);
    gles->glLoadIdentity();
    CRedAlert3_InitGL(this);
    gles->glClear(0x4100);
    const char *data = g_DeviceType == 7 ? "data_ipad.vfs" : "data_iphone.vfs";
    if (!g_App->vfs.OpenVFS(data))
        return false;
    file_system = &g_App->vfs;
    sfx_volume = g_Options.sfx_volume * 65536.0f;
    music_volume = g_Options.music_volume * 65536.0f;
    audio = CreateAudio(g_Options.music_volume, g_Options.sfx_volume);
    audio->SetMusicCallback(Game_OnMusicStateChanged);
    AudioMessageQuerry_instance()->audio = audio;
    sfx_setting = g_Options.analytics;
    CSceneManager *scene = CSceneManager::GetInstance();
    SDKMIDlet::Init(gles);
    HUD_InitLayoutConstants(g_DeviceType == 7);
    XSprite_static_ctor();
    SDKGraphics *graphics = g_App->canvas->graphics;
    SDKUtils_setGraphics(graphics);
    XSprite_SetGraphics(graphics);
    SDKGraphics_ReInitGL(graphics);
    gles->glMatrixMode(0x1701);
    gles->glLoadIdentity();
    gles->glMatrixMode(0x1700);
    gles->glLoadIdentity();
    scene->Load(gles, display);
    SDKGraphics_flush(graphics);
    display->Flip(1);
    cHUD::Create();
    loading = 0;
    boot_step = 0;
    buffer = 0;
    g_MenuManager = new MenuManager;
    return true;
}

void CRedAlert3::OnExit()
{
    switch (screen) {
    case 1:
    case 3:
        g_LevelStoreObject->SaveToLevelStore();
        break;
    }
}

#define SAFE_DELETE(p) if (p) { delete p; p = 0; }

CRedAlert3::~CRedAlert3()
{
    if (music.file)
        delete (CMusicFile *)music.file;
    if (audio)
        delete audio;
    DestroyEntityPool();
    FreeLevelAssets();
    MasterAI *computer = (MasterAI *)MasterAI_GetInstance();
    OnlinePlayer *other = (OnlinePlayer *)OnlinePlayer_GetInstance();
    if (computer)
        delete computer;
    if (other)
        delete other;
    Waypoints_Clear();
    Areas_Clear();
    Objectives_Clear();
    HUD_DestroyAll();
    LoadFonts(this);
    XSprite_static_dtor();
    Close();
    CParticleEngine::Destroy();
    Text_DestroyManager();
    delete (CDeletable *)CSceneManager::GetInstance();
    delete (CDeletable *)CKeyController_GetInstance();
    cCollisionManager::DestroyInstance();
    if (gles) {
        delete (P3D *)gles;
        gles = 0;
    }
    if (g_SpriteTable) {
        deleteArrFunc(g_SpriteTable);
        g_SpriteTable = 0;
    }
    if (g_MenuManager) {
        delete g_MenuManager;
        g_MenuManager = 0;
    }
    if (g_AppString) {
        delete g_AppString;
        g_AppString = 0;
    }
    if (g_MapIndex) {
        delete g_MapIndex;
        g_MapIndex = 0;
    }
    if (g_ConnectorA) {
        g_ConnectorA->SetLastLoop();
        SAFE_DELETE(g_ConnectorA);
    }
    if (g_ConnectorB) {
        g_ConnectorB->SetLastLoop();
        SAFE_DELETE(g_ConnectorB);
    }
    if (buffer) {
        delete[] buffer;
        buffer = 0;
    }
}

CRedAlert3::CRedAlert3()
    : skip_frame(true), loading(0), display(0), gles(0), last_tick(0), load_step(0), drag_seen(-1), drag_kind(0), online(0)
{
    PSetTls(this);
    g_App = (App *)this;
    g_RedAlert3 = this;
    boot_step = 0;
    screen = 0;
    frames_shown = 0;
    g_FrameDtSeconds = 0;
    waiting = false;
    music_forced_on = false;
    cCollisionManager::CreateCollisionMan();
    g_ServerMessageShown = false;
}

CRedAlert3 *PGameApp_Create()
{
    CRedAlert3_GetMemoryInfo(&g_FreeMemory, &g_UsedMemory);
    return new CRedAlert3;
}

void CRedAlert3::SetAppState(s32 state)
{
    if (screen == state)
        return;
    s32 previous = screen;
    screen = state;
    if (previous == 4) {
        CKeyController *keys = CKeyController_GetInstance();
        keys->Reset();
        ResetGesture(keys);
    }
    switch (state) {
    case 2:
        DisableIdleTimer(false);
        MenuManager_RefreshContinue(g_MenuManager);
        g_MenuManager->ClearMenuQueue();
        if (!g_ServerMessageShown) {
            MTX_ServerMessage();
            g_ServerMessageShown = true;
        }
        break;
    case 5:
        HUD_FIELD(0x58) = -2;
        if (online == 1)
            g_LostConnection = true;
        CRedAlert3_SetGameMode(this, 0);
    case 4:
    case 6:
        loading = 0;
        load_step = 0;
        remote_loading = 0;
        DisableIdleTimer(true);
        break;
    case 1:
        DisableIdleTimer(true);
        if (previous != 3)
            frames_shown = 0;
        break;
    case 3:
        g_MenuManager->ClearMenuQueue();
        DisableIdleTimer(false);
        if (!g_MenuManager) {
            g_MenuManager = new MenuManager;
            {
                InStream *in = new InStream("levels/menuWaypoints.bin");
                g_MenuManager->LoadMenuPath(in);
                in->close();
                delete in;
            }
            {
                InStream *in = new InStream("levels/menus.bin");
                g_MenuManager->LoadMenus(in);
                in->close();
                delete in;
            }
            {
                InStream *in = new InStream("levels/menuBackground.bin");
                g_MenuManager->LoadBackground(in);
                in->close();
                delete in;
            }
            Options_GetMenuValues(this);
        }
        if (online == 1) {
            g_MenuManager->ScheduleScreenSwitch(34);
            WifiInterface *wifi = (WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection();
            wifi->ResetPing(0);
        } else
            g_MenuManager->ScheduleScreenSwitch(21);
        if (g_Objectives > 0)
            g_MenuManager->Pending()->FindComponent(0x838)->Enable();
        else
            g_MenuManager->Pending()->FindComponent(0x838)->Disable();
        if (g_MenuManager->Popup()) {
            g_MenuManager->Popup()->Show();
            g_MenuManager->Popup() = 0;
        }
        break;
    }
}

void CRedAlert3::OnFocus(s32 focused)
{
    if (IsPlaying(this) || IsInMenu(this)) {
        CBaseMenu *button = g_MenuManager->FindById(21)->FindComponent(0x835);
        if (focused) {
            if (screen == 3 && (button->flags & 1))
                g_ResumeWaiting = true;
        } else {
            if (screen != 3)
                button->Enable();
            else {
                if (online == 1)
                    button->Disable();
                g_ResumeWaiting = false;
            }
        }
    }
    if (g_RedAlert3->online != 1)
        g_RedAlert3->waiting = false;
    if (!focused && IsPlaying(g_RedAlert3)) {
        if (g_RedAlert3->online == 0)
            g_RedAlert3->SetAppState(3);
        else if (screen != 3) {
            g_RedAlert3->SetAppState(3);
            WifiInterface *wifi = (WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection();
            wifi->SendSystemMessage(10);
        }
    } else if (g_RedAlert3->waiting) {
        if (g_ConnectorB && !g_ConnectorB->busy && !g_ConnectorB->IsConnected()) {
            if (focused)
                App_HideWaitAlert();
            g_ConnectorB->Reconnect();
            if (g_MenuManager->GetStackEntry(g_MenuManager->StackTop())->id == 27)
                g_MenuManager->SelectComponent(60);
            else if (g_MenuManager->GetStackEntry(g_MenuManager->StackTop())->id == 28) {
                CMenu_PopMenuScreen(g_MenuManager);
                g_MenuManager->SelectComponent(60);
            }
            g_RedAlert3->waiting = false;
        }
        if (g_ConnectorA && !g_ConnectorA->busy && !g_ConnectorA->IsConnected()) {
            if (focused)
                App_HideWaitAlert();
            g_ConnectorA->Reconnect();
            if (CMenu_PopMenuScreen(g_MenuManager)->id == 30)
                g_MenuManager->SelectComponent(60);
            g_RedAlert3->waiting = false;
        }
    }
    audio->focus(focused != 0);
    if (focused) {
        g_MusicRestartFlag = g_MusicRestartFlag || audio->cooperative_levels(1, 1);
        MusicChannel_Play(&g_RedAlert3->music, 0, g_RedAlert3->audio);
    } else
        g_RedAlert3->audio->stop();
    HUD_PlacementAbort(g_Hud);
    CKeyController_GetInstance()->Reset();
}

static inline __attribute__((always_inline)) void load_vbr(MusicChannel *channel, AudioDevice *audio, const char *name, s32 loop)
{
    channel->file = audio->load_vbr("audio/Music", name, loop);
    channel->flags = 1;
    channel->position = 0;
}

static inline __attribute__((always_inline)) void StartPlaying(CRedAlert3 *app)
{
    FreeMenuSprites(app, false);
    app->SetAppState(1);
    CKeyController *keys = CKeyController_GetInstance();
    keys->Reset();
    ResetGesture(keys);
}

void CRedAlert3_UpdateGameLoading(CRedAlert3 *app)
{
    PTickCount();
    if (app->load_step == 1) {
        if (app->online != 1)
            FreeMenuSprites(app, true);
    } else if (app->load_step >= 2 && app->load_step <= 25) {
        if (g_MenuManager->continue_saved_game && app->load_step == 2)
            g_LevelStoreObject->LoadEssentialInfo();
        Level_ReloadLevel(app->load_step - 2, (u8)g_MenuManager->continue_saved_game);
    } else if (app->load_step >= 26 && app->load_step <= 31) {
        LoadHudSprites(app, app->load_step - 26);
    } else if (app->load_step == 32) {
        g_Hud->StartLevel();
    } else if (app->load_step == 33) {
        if (g_MenuManager->continue_saved_game) {
            g_LevelStoreObject->Restore(g_InvalidateSaves);
            g_SpriteTable[29]->RemImage(0);
            g_SpriteTable[29]->loadSpriteGraphics(g_CurrentLevelInfo->radar_texture, 0);
            g_MenuManager->continue_saved_game = false;
            cHUD_ShowRightMenu(g_Hud, HUD_BYTE(0x29c));
        }
    } else if (app->load_step == 34) {
        AudioMessageQuerry_instance()->level_music = true;
        if (g_RedAlert3->audio->cooperative_levels() == 1) {
            if (g_PlayerFaction == 2)
                load_vbr(&g_RedAlert3->music, g_RedAlert3->audio, "JapanCombat2Triumphal.mp3", 1);
            else
                load_vbr(&g_RedAlert3->music, g_RedAlert3->audio, "SovietCombat1.mp3", 1);
            MusicChannel_Play(&g_RedAlert3->music, 0, g_RedAlert3->audio);
        }
    } else if (app->load_step == 36) {
        if (app->online == 1 && ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->state != 3) {
            app->remote_loading = 360;
            cHUD_SetState(g_Hud, 4);
            HUD_ShowMessage(g_Hud, 0, 0, 0, 0x309, -1, -1, 0, 0, 5);
            ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->Close();
        }
        if (app->online != 1 || app->remote_loading == 360) {
            if (app->online == 1)
                ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->ResetPing(1);
            StartPlaying(app);
        }
    }
    if (app->screen == 4 && app->load_step != 36)
        app->load_step++;
    if (g_RedAlert3->online == 1 && g_RedAlert3->GetOpponent()) {
        if (g_RedAlert3->GetOpponent()->GetConnection())
            ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->SendSystemMessage(5);
    }
    PTickCount();
}

void CRedAlert3::UnloadToMenuStep()
{
    PTickCount();
    if (load_step < 2)
        UnloadLevel(g_RedAlert3);
    else if ((s32)load_step < 6)
        LoadMenuSpriteSet(this, load_step - 2);
    else if (load_step == 6)
        LoadEndScreens(this);
    if (loading == 360) {
        s32 current = g_MenuManager->GetCurrentScreenId();
        g_MusicRestartFlag = g_MusicRestartFlag || g_RedAlert3->audio->cooperative_levels() == 1;
        SetAppState(2);
        g_MenuManager->ShowScreen(current, false);
    }
    if (load_step != 12)
        load_step++;
    PTickCount();
}

void CRedAlert3::SkinReloadStep()
{
    PTickCount();
    if (load_step < 2) {
        SkinReloadFreeSprites(this, g_MenuSkinLoaded);
        FreeMenuSprites(this, false);
    } else if ((s32)load_step < 6) {
        LoadMenuSpriteSet(this, load_step - 2);
    } else if (load_step == 6) {
        FreeSheet(18);
        if (g_MenuThemeFlag) {
            g_SpriteTable[18] = XSprite_loadSprite(54, 55);
            g_SpriteTable[32] = XSprite_loadSprite(47, 48);
        } else {
            g_SpriteTable[18] = XSprite_loadSprite(52, 53);
            g_SpriteTable[32] = XSprite_loadSprite(46, 48);
        }
        g_SpriteTable[1] = XSprite_loadSprite(51, -1);
        g_SpriteTable[1]->SetTexture(g_SpriteTable[18]->textures[0], 0);
    } else if (load_step == 7) {
        if (SDKUtils_getCurrentLanguage() == 5) {
            Stub_3c8a0(g_TextManager, 0x7801);
            Text_LoadFontsByMask(g_TextManager, 0x7801);
        } else {
            Stub_3c8a0(g_TextManager, 0x440dd);
            Text_LoadFontsByMask(g_TextManager, 0x440dd);
        }
    }
    if (loading == 360) {
        s32 current = g_MenuManager->GetCurrentScreenId();
        SetAppState(2);
        g_MenuManager->ShowScreen(current, false);
        g_MenuManager->ShowBackground();
        g_ExpansionLoaded = g_ExpansionOwned;
        g_MenuSkinLoaded = g_MenuThemeFlag;
    }
    if (load_step != 12)
        load_step++;
    PTickCount();
}

void FrontEnd_StartMusic(CRedAlert3 *app)
{
    if (g_MenuManager) {
        delete g_MenuManager;
        g_MenuManager = 0;
    }
    g_MenuManager = new MenuManager;
    Options_GetMenuValues(app);
    {
        InStream *in = new InStream("menu/menuWaypoints.bin");
        g_MenuManager->LoadMenuPath(in);
        in->close();
        delete in;
    }
    {
        InStream *in = new InStream("menu/menus.bin");
        g_MenuManager->LoadMenus(in);
        in->close();
        delete in;
    }
    {
        InStream *in = new InStream("menu/menuBackground.bin");
        g_MenuManager->LoadBackground(in);
        in->close();
        delete in;
    }
    if (g_MenuMusicEnabledFlag) {
        if (app->audio->cooperative_levels() == 1) {
            if (!g_MenuThemeFlag) {
                if (g_PRand() * 2 >> 16 == 0)
                    load_vbr(&app->music, app->audio, "HellMarch1.mp3", 0);
                else
                    load_vbr(&app->music, app->audio, "HellMarch3.mp3", 0);
            } else
                load_vbr(&app->music, app->audio, "JapanCombat2Triumphal.mp3", 0);
            MusicChannel_Play(&app->music, 0, app->audio);
        }
    }
    g_MenuManager->SetParam(11, 3);
    g_MenuManager->SetParam(12, 3);
    app->SetAppState(2);
    g_MenuManager->ShowScreen(1, false);
}

s32 CRedAlert3::BootStep()
{
    g_LevelIndex = 16;
    switch (boot_step) {
    case 0:
        LoadCustomMapList(this);
        DetectLanguage(this);
        LoadFonts(this);
        if (g_MenuThemeFlag)
            g_SpriteTable[0] = XSprite_loadSprite(2, 3);
        else
            g_SpriteTable[0] = XSprite_loadSprite(0, 1);
        break;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        PreloadAssetsSlice();
        break;
    case 13:
        CLevelStore_LoadCampaign();
        break;
    case 14:
        LoadMenuSprites(this);
        break;
    case 15:
        CParticleEngine_CreatePEInstance(gles);
        g_RedAlert3->GetOpponent()->AI_Init();
        break;
    case 16:
        Level_InitLevel();
        Level_InitStats();
        Level_InitEntities();
        Options_GetMenuValues(this);
        break;
    case 17:
        HUD_Create();
        HUD_CreateB();
        HUD_CreateC();
        break;
    case 19:
        g_RedAlert3->GetOpponent()->Init_Seeds();
        SetKeyMask(0x60, 0x1000);
        SetKeyMask(0x61, 0x2000);
        SetKeyMask(0x62, 0x4000);
        SetKeyMask(0x63, 0x8000);
        SetKeyMask(0x64, 0x10000);
        SetKeyMask(0x65, 0x20000);
        SetKeyMask(0x66, 0x40000);
        SetKeyMask(0x67, 0x80000);
        SetKeyMask(0x68, 0x100000);
        SetKeyMask(0x69, 0x200000);
        SetKeyMask(0x41, 0x400000);
        SetKeyMask(0x42, 0x800000);
        SetKeyMask(0x43, 0x1000000);
        SetKeyMask(0x44, 0x2000000);
        SetKeyMask(0x45, 0x4000000);
        SetKeyMask(0x46, 0x8000000);
        SetKeyMask(0x47, 0x10000000);
        break;
    case 20:
        FrontEnd_StartMusic(this);
        break;
    }
    return ++boot_step;
}

void CRedAlert3::UpdateMainMenu()
{
    if (!g_MenuManager->GetTapState())
        g_MenuManager->Update(0, 0, 0);
    else
        g_MenuManager->Update(g_MenuManager->GetTapState(), g_MenuManager->GetTouchX(), g_MenuManager->GetTouchY());
    ResetGesture(CKeyController_GetInstance());
}

static inline __attribute__((always_inline)) void RestartMusic(CRedAlert3 *app)
{
    if (g_MusicRestartFlag) {
        if (g_RedAlert3->audio->cooperative_levels() == 1) {
            g_RedAlert3->audio->stop();
            if (g_RedAlert3->music.file) {
                delete (CMusicFile *)g_RedAlert3->music.file;
                g_RedAlert3->music.file = 0;
            }
        }
        g_MusicRestartFlag = 0;
        if (!g_MenuThemeFlag) {
            if (g_PRand() * 2 >> 16 == 0)
                load_vbr(&g_RedAlert3->music, app->audio, "HellMarch1.mp3", 0);
            else
                load_vbr(&g_RedAlert3->music, app->audio, "HellMarch3.mp3", 0);
        } else
            load_vbr(&g_RedAlert3->music, app->audio, "JapanCombat2Triumphal.mp3", 0);
        MusicChannel_Play(&g_RedAlert3->music, 0, app->audio);
    }
}

static inline bool IsStopped(CRedAlert3 *app)
{
    if (app->screen == 3 || HUD_FIELD(0x218) == 4) {
        if (app->online == 1 && HUD_FIELD(0x218) == 4)
            return false;
        return true;
    }
    return false;
}

struct SelectionReset {                 // the parts of the selection manager that start again with every frame
    u8 pad_0[4];
    s32 count, on_screen_count, remembered_count, pickable_count;
    u32 owner_flags[3];                 // 0x14
    u32 old_flags[3];                   // 0x20
    u8 pad_2c[0x1a34 - 0x2c];
    s32 v1a34;
};

static inline void BeginFrame(SelectionReset *selection)
{
    selection->count = 0;
    selection->v1a34 = 0;
    for (s32 i = 0; i < 3; i++) {
        selection->old_flags[i] = selection->owner_flags[i];
        selection->owner_flags[i] = 0;
    }
}

void Game_UpdateFrame(CRedAlert3 *app, u32 ms)
{
    if (g_DebugDtMs)
        ms = g_DebugDtMs;
    g_FrameDtSeconds = (((s64)(s32)(ms << 16)) << 16) / FIXED(1000);
    if (!g_DebugDtMs && g_FrameDtSeconds > 0x4ccc)
        g_FrameDtSeconds = 0x4ccc;
    g_PrevGameTime = g_GameTime;
    g_GameTime += g_FrameDtSeconds;
    CKeyController *keys = CKeyController_GetInstance();
    keys->SetTime(app->keys);
    if (g_RedAlert3->online == 1 && g_RedAlert3->GetOpponent()) {
        if (g_RedAlert3->GetOpponent()->GetConnection())
            ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->Update();
    }
    if (app->screen == 0) {
        if (app->loading % 18 == 0)
            app->BootStep();
        app->loading += 2;
        if (app->loading > 360)
            app->loading = 360;
    } else if (app->screen == 5) {
        if (app->loading % 30 == 0)
            app->UnloadToMenuStep();
        if (app->loading != 360) {
            app->loading += 5;
            if (app->loading > 360)
                app->loading = 360;
        }
    } else if (app->screen == 6) {
        if (app->loading % 30 == 0)
            app->SkinReloadStep();
        if (app->loading != 360) {
            app->loading += 5;
            if (app->loading > 360)
                app->loading = 360;
        }
    } else if (app->screen == 4) {
        if (app->loading % 10 == 0)
            CRedAlert3_UpdateGameLoading(app);
        if (app->loading != 360) {
            app->loading += 5;
            if (app->loading > 360)
                app->loading = 360;
        }
    } else if (app->screen == 2) {
        app->UpdateMainMenu();
        RestartMusic(app);
        AudioMessageQuerry_instance();
        AudioMessageQuerry_update();
        if (g_MenuThemeFlag != g_MenuSkinLoaded) {
            Menu_OptionsEvent(g_MenuManager, g_MenuManager->Current());
            app->SetAppState(6);
            FreeSheet(0);
            g_SpriteTable[0] = g_MenuThemeFlag == 1 ? XSprite_loadSprite(2, 3) : XSprite_loadSprite(0, 1);
            g_MusicRestartFlag = 1;
        } else if (g_ExpansionOwned != g_ExpansionLoaded && g_ExpansionOwned) {
            app->SetAppState(6);
            FreeSheet(0);
            g_SpriteTable[0] = XSprite_loadSprite(2, 3);
        }
    } else {
        if (app->skip_frame)
            return;
        if (app->screen == 1) {
            if (g_RedAlert3->online == 1
                && ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->state == 0
                && HUD_FIELD(0x218) != 4) {
                cHUD_SetState(g_Hud, 4);
                HUD_ShowMessage(g_Hud, 0, 0, 0, 0x309, -1, -1, 0, 0, 5);
                ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->Close();
            }
            if (g_RedAlert3->online == 1
                && ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->state == 3
                && ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->silent_ms > 24000
                && HUD_FIELD(0x218) != 4) {
                cHUD_SetState(g_Hud, 4);
                HUD_ShowMessage(g_Hud, 0, 0, 0, 0x309, -1, -1, 0, 0, 5);
                ((Connection *)g_RedAlert3->GetOpponent()->GetConnection())->Close();
            }
        }
        if (app->screen != 3)
            cHUD_Update(g_Hud, ms);
        if (IsStopped(app)) {
            g_FrameDtSeconds = 0;
            ms = 0;
        }
        CRedAlert3_UpdateInput(app, ms);
        Level_UpdateLevel(ms);
        if (IsInMenu(app) || IsPlaying(app))
            g_ParticleEngine->UpdatePE(ms);
        BeginFrame((SelectionReset *)g_SelectionManager);
        g_SelectionManager->pickable_count = 0;
        ForgetOnScreen(g_SelectionManager);
        if (IsInMenu(app) || IsPlaying(app)) {
            g_CollisionManager->Update(ms);
            CSceneManager_Update(CSceneManager::GetInstance(), ms);
        }
        RestartMusic(app);
        AudioMessageQuerry_instance();
        AudioMessageQuerry_update();
    }
    if (app->screen == 3)
        app->UpdateMainMenu();
    keys->UpdateEnd();
}

// What a gesture does: an order, a selection or a tap on the battlefield. The controls have had their turn before.
#define SELECTION ((TouchSelection *)g_SelectionManager)
#define HUD ((TouchHud *)g_Hud)

static inline PVector3 EyeOf(CCamera *camera) { return camera->eye; }

// the touch state with its pairs as points
struct GestureState {
    u8 pad_0[0x18];
    FingerPoint drag;                   // 0x18
    FingerPoint start, drop;            // 0x20
    s32 drag_count;                     // 0x30
    FingerPoint rect_from, rect_to;     // 0x34
    FingerPoint tap;                    // 0x44
    s32 v4c, v50;
    s32 zoom;                           // 0x54
    s32 gesture;                        // 0x58
    s32 gesture_time;
    s32 tap_state;                      // 0x60
    s32 previous_gesture;               // 0x64
};

static inline void ResetGesture(GestureState *keys)
{
    keys->gesture = GESTURE_NONE;
    keys->tap_state = 1;
    keys->previous_gesture = GESTURE_NONE;
    keys->drag.x = keys->drag.y = 0;
    keys->tap.x = keys->tap.y = 0;
    keys->zoom = 0;
}

static inline void EndGesture(GestureState *keys)
{
    keys->gesture = GESTURE_NONE;
    keys->drag.x = keys->drag.y = 0;
    keys->zoom = 0;
}

static inline void StartRect(TouchHud *hud, FingerPoint at)
{
    hud->drag_start = at;
    hud->drag_rect_shown = true;
}

static inline void EndRect(TouchHud *hud, FingerPoint at)
{
    hud->drag_end = at;
}

static inline bool IsPlacing(TouchHud *hud)
{
    if (hud->mode == 8)
        return true;
    if (hud->mode == 4)
        return true;
    return false;
}

static inline FingerPoint PointOf(FingerPoint &p) { return p; }
static inline void StartDragging(TouchHud *hud)
{
    hud->drop_time = 0;
    hud->dragging = true;
}

void CRedAlert3_UpdateInput(CRedAlert3 *app, u32)
{
    GameTouch *game = (GameTouch *)app;
    GestureState *keys = (GestureState *)CKeyController_GetInstance();
    u32 gesture = keys->gesture;
    s32 previous = keys->previous_gesture;
    FingerPoint tap = keys->tap;
    bool boxing = false;
    bool moved = false;                 // the drag is used up
    if (HUD->state == 6)
        return;
    if (HUD->state == 5)
        return;
    if (HUD->state == 8)
        return;
    if (HUD->state == 7)
        return;
    if (HUD->state == 4)
        return;
    if (g_RedAlert3->screen == 3)
        return;

    switch (previous) {
    case GESTURE_THREE_FINGERS_END:
        HUD_HandleModeTap(g_Hud, 0, 0, 0, 0, 0);
        ResetGesture(keys);
        break;
    case GESTURE_DRAG_END: {
        FingerPoint drop = keys->drop, delta;
        CCamera *camera;
        switch (game->drag_kind) {
        case DRAG_CAMERA:
            camera = CSceneManager::GetInstance()->camera;
            delta = keys->drag;
            camera->AccumulateDrag(delta, false);
            keys->drag.x = keys->drag.y = 0;
            break;
        case DRAG_SELECTION_TO_GROUP:
            cHUD_DoDrop(g_Hud, drop.x, drop.y);
            break;
        case DRAG_ON_MAP: {
            camera = CSceneManager::GetInstance()->camera;
            PVector3 at = ZERO;
            s32 layer = 0;
            PickHit hit;
            PVector3 target;
            CCamera_GetRayPoint(camera, drop.x - 40, drop.y - 35, &target);
            PVector3 direction = target - EyeOf(camera);
            direction.Normalize2();
            PVector3 from = EyeOf(camera);
            if (CSceneManager_RayHit(CSceneManager::GetInstance(), &from, &direction, FIXED(300), 5, &hit)) {
                at = hit.at;
                layer = hit.layer;
            }
            HUD_HandleModeTap(g_Hud, at.x, at.y, at.z, layer, 0);
            break;
        }
        case DRAG_SELECT_BOX:
        case DRAG_MODE_16:
            HUD_HandleModeTap(g_Hud, 0, 0, 0, 0, 0);
            break;
        }
        ResetGesture(keys);
        break;
    }
    }

    switch (gesture) {
    case GESTURE_THREE_FINGERS: {
        HUD_PlacementAbort(g_Hud);
        FingerPoint from = keys->rect_from, to = keys->rect_to;
        if (HUD->drag_select_button->GetState() != 1)
            HUD_DispatchAction(g_Hud, HUD->drag_select_button, 13, 0);
        StartRect(HUD, from);
        EndRect(HUD, to);
        boxing = true;
        break;
    }
    case GESTURE_DRAG: {
        CCamera *camera = CSceneManager::GetInstance()->camera;
        FingerPoint start = keys->start, delta = keys->drag, at = keys->tap;
        PVector3 target;
        CCamera_GetRayPoint(camera, start.x, start.y, &target);
        PVector3 direction = target - EyeOf(camera);
        direction.Normalize2();
        PVector3 from = EyeOf(camera);

        if (game->drag_seen != keys->drag_count) {
            game->drag_kind = DRAG_CAMERA;
            if (g_Hud->WantDrag(start.x, start.y, delta.x, delta.y)) {
                if (HUD->mode == 16)
                    game->drag_kind = DRAG_MODE_16;
                else
                    game->drag_kind = DRAG_BUILD_LIST;
            } else if (cHUD_RadarSelected(g_Hud, at.x, at.y)) {
                game->drag_kind = DRAG_MINIMAP;
            } else if (HUD->mode_armed) {
                if (HUD->mode == 8)
                    goto on_map;
                else if (HUD->mode == 4) {
on_map:
                    game->drag_kind = DRAG_ON_MAP;
                } else if (HUD->mode == 13) {
                    game->drag_kind = DRAG_SELECT_BOX;
                    if (!HUD->drag_rect_shown) {
                        StartRect(HUD, start);
                    }
                }
            }
            game->drag_seen = keys->drag_count;
        } else if (game->drag_kind == DRAG_BUILD_LIST) {
            // a build button pulled out of the list: from now on it is placed on the map
            if (!g_Hud->WantDrag(start.x, start.y, delta.x, delta.y))
                if (HUD->mode_armed && HUD->mode == 8)
                    game->drag_kind = DRAG_ON_MAP;
        }

        moved = true;
        switch (game->drag_kind) {
        case DRAG_CAMERA:
          {
            FingerPoint by = keys->drag;
            camera->AccumulateDrag(by, false);
            keys->drag.x = keys->drag.y = 0;
            break;
          }
        case DRAG_SELECTION_TO_GROUP:
            if (!HUD->dragging)
                StartDragging(HUD);
            cHUD_SetCursor(g_Hud, at.x, at.y, 0, -1);
            keys->drag.x = keys->drag.y = 0;
            goto finish;

        case DRAG_ON_MAP: {
            CCamera_GetRayPoint(camera, at.x - 40, at.y - 35, &target);
            direction = target - EyeOf(camera);
            direction.Normalize2();
            PickHit hit;
            if (CSceneManager_RayHit(CSceneManager::GetInstance(), &from, &direction, FIXED(300), 5, &hit)) {
                if (HUD->mode == 8) {
                    CTerrainEOS_PutBuildingBlueprintOnConstructionMap(CSceneManager::GetInstance()->world->terrain, &hit.at, HUD->ghost_type);
                    HUD->ghost_shown = true;
                    HUD->ghost_at.x = hit.at.x / 0x10000 << 16;
                    HUD->ghost_at.y = hit.at.y;
                    HUD->ghost_at.z = hit.at.z / 0x10000 << 16;
                    HUD->ghost_layer = hit.layer;
                } else {
                    cHUD_SetCursor(g_Hud, hit.at.x, hit.at.y, hit.at.z, 2);
                }
            }
            // within 50 pixels of an edge the view scrolls
            if (at.x < 50)
                camera->PanAlongRight(FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds));
            else if (at.x > g_ScreenWidth - 50)
                camera->PanAlongRight(FixMul(-(g_ScriptCameraSpeed << 16), g_FrameDtSeconds));
            if (at.y < 50)
                camera->PanAlongForward(FixMul(g_ScriptCameraSpeed << 16, g_FrameDtSeconds));
            else if (at.y > g_ScreenHeight - 50)
                camera->PanAlongForward(FixMul(-(g_ScriptCameraSpeed << 16), g_FrameDtSeconds));
            break;
        }
        case DRAG_BUILD_LIST:
          {
            FingerPoint by = keys->drag;
            cHUD_Scroll(g_Hud, by);
            break;
          }
        case DRAG_MINIMAP:
            cHUD_RadarScroll(g_Hud, at);
            break;
        case DRAG_SELECT_BOX:
            EndRect(HUD, at);
            boxing = true;
            break;
        case DRAG_MODE_16:
            HUD->aiming = true;
            cHUD_SetCursor(g_Hud, at.x, at.y, 0, -1);
            keys->drag.x = keys->drag.y = 0;
            goto finish;

        default:
            keys->drag.x = keys->drag.y = 0;
            HUD->dragging = false;
            HUD->aiming = false;
            goto finish;
        }
        break;
    }
    case GESTURE_TAP: {
        CCamera *camera = CSceneManager::GetInstance()->camera;
        PVector3 target;
        CCamera_GetRayPoint(camera, tap.x, tap.y, &target);
        PVector3 direction = target - EyeOf(camera);
        direction.Normalize2();
        PVector3 from = EyeOf(camera);
        PickHit hit;
        if (!CSceneManager_RayHit(CSceneManager::GetInstance(), &from, &direction, FIXED(300), 0x1f, &hit))
            break;
        if (HUD->mode_armed) {
            HUD_HandleModeTap(g_Hud, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
            EndGesture(keys);
            break;
        }
        switch (hit.hit) {
        case 1:
        case 3:                         // something standing on the map
            if (!hit.entity)
                break;
            switch (hit.entity->kind) {
            case 11: {                  // a garrison
                s32 order = 0;
                if (SELECTION->count > 0 && SELECTION->units[0]->GetAllegiance() == 0) {
                    if (hit.entity->GetAllegiance() == 1)
                        order = 1;
                    else if (((CGarrison *)hit.entity)->capacity > ((CGarrison *)hit.entity)->occupant_count
                            && cHUDData_CanGarrison(g_SelectionManager))
                        order = 2;
                }
                switch (order) {
                case 0:
                    UI_SelectEntity(g_Hud, hit.entity);
                    cHUDData_MarkUnSelectAll(g_SelectionManager);
                    hit.entity->SetSelected(true);
                    g_ActiveSquad = 0;
                    break;
                case 1:
                    cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                    break;
                case 2:
                    cHUDData_Garrison(g_SelectionManager, hit.entity->slot);
                    break;
                }
                EndGesture(keys);
                break;
            }
            case CLASS_UNIT:
            case CLASS_BUILDING:
            case 10:
                if (hit.entity->GetAllegiance() == 0) {
                    UI_SelectEntity(g_Hud, hit.entity);
                    cHUDData_MarkUnSelectAll(g_SelectionManager);
                    if (!hit.entity->IsSelected() && hit.entity->kind == CLASS_UNIT && hit.entity->status != 4
                            && hit.entity->status != 3)
                        Event_unit_selected(hit.entity);
                    hit.entity->SetSelected(true);
                    g_ActiveSquad = 0;
                } else if (SELECTION->count == 0
                        || (SELECTION->count == 1
                            && (SELECTION->units[0]->GetAllegiance() != 0
                                || !(SELECTION->units[0]->GetCommands() & 0x11)
                                || !(SELECTION->units[0]->GetCommands() & 0x11)))) {
                    cHUDData_MarkUnSelectAll(g_SelectionManager);
                    hit.entity->SetSelected(true);
                    g_ActiveSquad = 0;
                    UI_SelectEntity(g_Hud, hit.entity);
                } else if (!(hit.entity->flags & FLAG_NOT_SELECTABLE)) {
                    cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                }
                EndGesture(keys);
                break;
            case 0:                     // scenery
                if (hit.entity->IsExplozible()) {
                    if (!(hit.entity->flags & FLAG_NOT_SELECTABLE))
                        cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                } else {
                    Order_GroupMove(g_SelectionManager, hit.at, hit.layer, false);
                }
                EndGesture(keys);
                break;
            case 9:                     // the hut of a bridge; the tap is not used up
                if (SELECTION->count > 0) {
                    cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                } else {
                    hit.entity->SetSelected(true);
                    g_ActiveSquad = 0;
                    UI_SelectEntity(g_Hud, hit.entity);
                }
                break;
            default:                    // the tap is not used up
                Order_GroupMove(g_SelectionManager, hit.at.x, hit.at.y, hit.at.z, hit.layer, false);
                break;
            }
            break;
        case 2:                         // the ground
        case 4:                         // a bridge's deck
            if (SELECTION->count == 1 && SELECTION->units[0]->GetAllegiance() == 0
                    && SELECTION->units[0]->kind == CLASS_BUILDING) {
                // a factory alone: the tap sets its rally point
                if (SELECTION->units[0]->type == 3 || SELECTION->units[0]->type == 4 || SELECTION->units[0]->type == 13) {
                    PVector3 point = hit.at;
                    point.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &point, 1);
                    ((CBuilding *)SELECTION->units[0])->SetRallyPosition(point);
                }
            } else {
                Order_GroupMove(g_SelectionManager, hit.at, hit.layer, hit.hit == 4);
            }
            EndGesture(keys);
            break;
        }
        break;
    }
    case GESTURE_DOUBLE_TAP: {
        CCamera *camera = CSceneManager::GetInstance()->camera;
        PVector3 target;
        CCamera_GetRayPoint(camera, tap.x, tap.y, &target);
        PVector3 direction = target - EyeOf(camera);
        direction.Normalize2();
        PVector3 from = EyeOf(camera);
        PickHit hit;
        if (!CSceneManager_RayHit(CSceneManager::GetInstance(), &from, &direction, FIXED(300), 0x1f, &hit))
            break;
        if (HUD->mode_armed)
            break;
        switch (hit.hit) {
        case 1:
            if (!hit.entity)
                break;
            switch (hit.entity->kind) {
            case CLASS_UNIT:
                if (!(hit.entity->status == 3 || hit.entity->status == 4)) {
                    Selection_SelectSameTypeOnScreen(g_SelectionManager, hit.entity);
                    ResetGesture(keys);
                    moved = keys->zoom;             // always 0 here; stand-in found by trial for the block order, original wording unknown
                }
                break;
            }
            break;
        }
        break;
    }
    }

    if (moved)
        keys->drag.x = keys->drag.y = 0;
    HUD->dragging = false;
    HUD->aiming = false;
finish:
    // the box is left on screen only while it is being drawn: any other frame selects what is in it
    if (!boxing) {
        if (HUD->drag_rect_shown)
            HUD_HandleModeTap(g_Hud, 0, 0, 0, 0, 0);
        HUD->drag_rect_shown = false;
    }
}

void CRedAlert3::MainLoop()
{
    s32 ms = ticker() - last_tick;
    g_LastFrameMs = ms;
    last_tick = ticker();
    CKeyController *keys = CKeyController_GetInstance();
    if (HUD_FIELD(0x218) != 6)
        Touch_GestureHandlerD(keys, ticker());
    Game_UpdateFrame(this, ms);
    CRedAlert3_Draw(this);
}
