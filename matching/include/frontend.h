// What Menu_FrontEndEvent uses besides the menus: the network game, the sound of the front end, links.
#ifndef MATCHING_FRONTEND_H
#define MATCHING_FRONTEND_H
#include "menu.h"
#include "player.h"

extern "C" s32 PStrLen(const char *text) __attribute__((pure));
extern "C" void PStrCpyN(char *to, const char *from, s32 size);

extern GameClient *g_GameClient;
extern GameServer *g_GameServer;
extern s32 g_MultiplayerFlag;           // 1 this computer has the server, 2 it is the client
void *NetPacker_EncapsulateSetFaction(s8 side, s8 faction);
s8 Net_HasUsableAddress();
s8 Device_IsCapableHardware();

class FrontEndSound {                   // CSoundSystem, the music
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void StopChannel(void *channel);                                        // vt+0x20
    virtual void v24();
    virtual void StopMusic();                                                       // vt+0x28
    virtual void v2c();
    virtual void cooperative_levels(s32 on, s32 a);                                    // vt+0x30
    virtual s32 cooperative_levels();
};
struct MusicFile { virtual ~MusicFile(); };

struct FrontEndApp {                    // CRedAlert3 with what the front end needs of it
    u8 pad_0[0x7c];
    FrontEndSound *sound;               // 0x7c
    u8 pad_80[0x88 - 0x80];
    MusicFile *music;                   // 0x88
    bool music_forced;                  // 0x8c
};
#define APP ((FrontEndApp *)g_RedAlert3)

struct AudioMessageQuerry {             // the voices waiting to be played
    u8 pad_0[0x94];
    s32 count;                          // 0x94
    FrontEndSound *sound;               // 0x98
    u8 pad_9c[4];
    bool paused;                        // 0xa0
    void Clear()
    {
        sound->StopChannel(this);
        count = 0;
    }
};
AudioMessageQuerry *AudioMessageQuerry_instance() throw();

extern s32 g_MusicRestartFlag;
extern s32 g_ProgressSoviet, g_ProgressAllied, g_ProgressJapan;
extern const char *g_LevelInfoPathTable[];
extern const char **g_DownloadedMapPaths;
void CRedAlert3_SetGameMode(CRedAlert3 *app, s32 online);
void CRedAlert3_SetFlagEC(CRedAlert3 *app, s32 on);
void LoadBriefingMapPair(CRedAlert3 *app, s32 mission);
void FreeMenuSpriteSheets(CRedAlert3 *app);
void UnloadLevel(CRedAlert3 *app);
void ResolveRandomFaction();
void CLevelStore_SetCampaignStatus(s32 soviet, s32 allied, s32 japan);
void EA_SdkTrackingCall(s32 event);
void StartMoreGames();
void Stub_242c();
void OpenURL(const char *url);
void CTextManager_LoadLanguage(struct CTextManager *manager, s32 language);
void Text_LoadFontsByMask(struct CTextManager *manager, s32 mask);
extern "C" int snprintf(char *to, __SIZE_TYPE__ size, const char *format, ...);
extern "C" char *strcpy(char *to, const char *from);
#endif
