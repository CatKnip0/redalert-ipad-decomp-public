// The program's core: the application object CRedAlert3, its engine base classes and what only it uses (redalert.cpp).
#ifndef MATCHING_APP_H
#define MATCHING_APP_H
#include "types.h"

class Player;
struct GLES;

struct PDisplayProperties { s32 width, height; s32 rest[10]; };    // filled by the display
struct PDisplay {
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual void Flip(s32 wait);                                    // vt+0x0c
    virtual void v10();
    virtual void GetProperties(PDisplayProperties *out);            // vt+0x14
};

struct AudioDevice {
    virtual ~AudioDevice();
    virtual void *load_vbr(const char *folder, const char *name, s32 loop);    // vt+0x08
    virtual void play(void *channel);                          // vt+0x0c
    virtual void StopMusic();
    virtual void SetVBRVolume(u32 volume);                        // vt+0x14
    virtual void LoadPCM(); virtual void play(); virtual void RemoveChannel();
    virtual void SetPCMVolume(u32 volume);                          // vt+0x24
    virtual void stop();                                         // vt+0x28
    virtual void focus(bool active);                            // vt+0x2c
    virtual s32 cooperative_levels(s32 a, s32 b);                      // vt+0x30
    virtual s32 cooperative_levels();                                  // vt+0x34
    virtual void SetMusicCallback(void (*callback)(s32 state));     // vt+0x38
};

struct MusicChannel {
    MusicChannel() : position(0), flags(0), file(0) { }
    s32 position;                       // 0x00
    u32 flags;                          // 0x04: 1 loops, 2 playing
    void *file;                         // 0x08
};

struct PTicker {
    PTicker();
    u32 operator()();
    s32 v00, v04, v08;
};

struct AppTimes {
    AppTimes() : v0(0), v4(0), v8(0) { }
    s32 v0, v4, v8;
};

struct PGameDispatcher {
    virtual s32 OnEvent(u32 event, s32 a, s32 b);
    virtual ~PGameDispatcher();
    virtual bool Init();                                            // vt+0x0c
    virtual void OnFocus(s32 focused);
    virtual bool OnInput();                                           // vt+0x14
    virtual bool OnMouseButton(s32 x, s32 y, s32 finger, u32 flags);
    virtual bool OnMouseMove(s32 x, s32 y, s32 finger);
    virtual void OnRedraw();                                       // vt+0x20
    virtual void OnClose();
    virtual void OnExit();                                       // vt+0x28
    virtual void MainLoop();
    void Exit(s32 code);
    void SetKeyMask(s32 key, u32 mask);
    u32 keys;                           // 0x04
};
struct SDKMIDlet : PGameDispatcher {
    SDKMIDlet();
    ~SDKMIDlet();
    void Init(GLES *gl);
    void Close();
    u8 pad_8[0x74 - 0x8];
};

struct CRedAlert3 : SDKMIDlet {
    CRedAlert3();
    virtual ~CRedAlert3();
    virtual s32 OnEvent(u32 event, s32 a, s32 b);
    virtual bool Init();
    virtual void OnFocus(s32 focused);
    virtual bool OnInput();
    virtual bool OnMouseButton(s32 x, s32 y, s32 finger, u32 flags);
    virtual bool OnMouseMove(s32 x, s32 y, s32 finger);
    virtual void OnRedraw();
    virtual void OnExit();
    virtual void MainLoop();

    Player *GetOpponent();
    void SetAppState(s32 state);
    void SetFlagEC(bool value);
    void ForwardTouchToMenu(s32 x, s32 y, u16 kind);
    void OnEnterBackground();
    void UpdateMainMenu();
    s32 BootStep();
    void UnloadToMenuStep();
    void SkinReloadStep();
    s32 AfterTerreinRender(bool first);
    s32 BeforeEntsRender();

    s32 music_volume, sfx_volume;       // 0x74, fixed
    AudioDevice *audio;                 // 0x7c
    MusicChannel music;                 // 0x80
    bool music_forced_on;               // 0x8c
    void *file_system;                  // 0x90
    s32 v94;
    u32 boot_step;                      // 0x98
    s32 screen;                         // 0x9c: 0 starting, 1 playing, 2 front end, 3 game menu, 4 loading, 5 unloading, 6 new skin
    s32 frames_shown;                   // 0xa0: since the level began; the first ten stay black
    bool skip_frame;                    // 0xa4: until the first touch
    u8 faction_mirror;                  // 0xa5
    s32 loading;                        // 0xa8: 0..360
    s32 remote_loading;                 // 0xac
    u8 *buffer;                         // 0xb0
    PDisplayProperties properties;      // 0xb4
    PDisplay *display;                  // 0xe4
    GLES *gles;                         // 0xe8
    bool waiting;                       // 0xec: for another player
    u8 pad_ed[3];
    s32 sfx_setting;                    // 0xf0
    PTicker ticker;                     // 0xf4
    AppTimes times;                     // 0x100
    s32 last_tick;                      // 0x10c
    u32 load_step;                      // 0x110
    s32 drag_seen;                      // 0x114
    s32 drag_kind;                      // 0x118
    s32 online;                         // 0x11c
};
extern CRedAlert3 *g_RedAlert3;
#endif
