// The system manager, the game's dispatcher and the display.
#ifndef ENGINE_PDISPLAY_H
#define ENGINE_PDISPLAY_H
#include "psurface.h"

class PGameDispatcher;
struct PDisplayProperties3D;
enum PBackBufferType { BACK_BUFFER };
enum PDisplayOrientations { PORTRAIT = 1, LANDSCAPE = 2, PORTRAIT_DOWN = 4, LANDSCAPE_RIGHT = 8 };

struct PDisplayProperties { s32 width, height, rest[10]; };

class PDisplay {
public:
    virtual ~PDisplay();
    virtual PDrawableSurface *GetBackBuffer(PBackBufferType which) = 0;     // vt+0x08
    virtual void Update(s32 wait) = 0;
    virtual void WaitVerticalBlank() = 0;                                   // vt+0x10
    virtual void GetInfo(PDisplayProperties &out) = 0;
    virtual s32 Activate(s32 on);                                           // vt+0x18
    virtual s32 ReConfigure(void *how);
    virtual s32 Begin();                                                    // vt+0x20
    virtual void End();
    virtual s32 GetSupportedOrientations();                                 // vt+0x28
    virtual s32 GetCurrentOrientation();
    virtual s32 SetOrientation(PDisplayOrientations to);                    // vt+0x30
    static PDisplay *Get3D(PGameDispatcher *game, PDisplayProperties *want, PDisplayProperties3D *want3D, s32 flags);
};

class PiDisplay : public PDisplay {
public:
    PiDisplay() : v08(0), how(0) { back = 0; orientation = LANDSCAPE; }
    virtual ~PiDisplay();
    virtual PDrawableSurface *GetBackBuffer(PBackBufferType which);
    virtual void Update(s32 wait);
    virtual void WaitVerticalBlank();
    virtual void GetInfo(PDisplayProperties &out);
    virtual s32 ReConfigure(void *how);
    virtual s32 GetCurrentOrientation();
    virtual s32 SetOrientation(PDisplayOrientations to);
    void BeginEGL();
    void Pause();
    s32 Resume();
    PDrawableSurface *back;                    // 0x04
    void *v08;
    void *how;                          // 0x0c
    PDisplayOrientations orientation;   // 0x10
    s32 v14;
};

class PEventHandler {
public:
    virtual s32 OnEvent(u32 event, s32 a, void *b) = 0;
};

class PGameSystemManager;

class PGameDispatcher : public PEventHandler {
public:
    PGameDispatcher();
    virtual ~PGameDispatcher();
    virtual s32 OnEvent(u32 event, s32 a, void *b);                 // vt+0x00
    virtual s32 Init() = 0;                                         // vt+0x0c
    virtual void OnFocus(s32 focused);
    virtual s32 OnInput(s32 key, s32 code, s32 down);                 // vt+0x14
    virtual s32 OnMouseButton(s32 x, s32 y, s32 finger, u32 flags);
    virtual s32 OnMouseMove(s32 x, s32 y, s32 finger);             // vt+0x1c
    virtual void OnRedraw();
    virtual void OnClose();                                          // vt+0x24
    virtual void OnExit();
    virtual void MainLoop() = 0;                                    // vt+0x2c
    void Exit(s32 code);
    s32 GetKeyMapping(s32 key);
    u32 GetKeyMask(s32 key);
    void SetKeyMask(s32 key, u32 mask);
    u32 keys;                           // 0x04
    PGameSystemManager *manager;        // 0x08
};

class PGameSystemManager {
public:
    enum { RUNNING, PAUSED, LEAVING };
    PGameSystemManager();
    virtual ~PGameSystemManager();
    virtual s32 Init(void *what);                                   // vt+0x08
    virtual void OnExit();
    virtual void OnResume();
    static PGameSystemManager *Create(void *what);
    PGameDispatcher *game;              // 0x04
    s32 state;                          // 0x08
    s32 exitCode;                       // 0x0c
    PDisplay *screen;                   // 0x10
};

class PiSystemManager : public PGameSystemManager {
public:
    PiSystemManager() : memory(0), display(0) { state = RUNNING; m_globalman = this; }
    virtual ~PiSystemManager();
    virtual s32 Init(void *what);
    PDisplay *GetDisplay(PDisplayProperties *want);
    s32 Run();
    static PiSystemManager *m_globalman;
    s32 v14;                            // 0x14
    void *memory;                       // 0x18
    PiDisplay *display;                 // 0x1c
    u8 pad_20[0x200];
};

s32 PTickCount();
void PSleep(s32 ms);
#endif
