// The SDK's application shell: a midlet with its canvas, shaped after J2ME.
#ifndef MATCHING_SDK_H
#define MATCHING_SDK_H
#include "types.h"
#include "text.h"

class Object {
public:
    virtual ~Object() {}
};

class Vector : public Object {
public:
    Vector();
    virtual ~Vector();
    s32 Size();
    void *ElementAt(s32 index);
    void Init(s32 room, s32 step);
    void Grow();
    void AddElement(void *element);

    void **items;                       // 0x04
    s32 capacity;                       // 0x08
    s32 count;                          // 0x0c
    s32 increment;                      // 0x10: 0 doubles
};

class CanvasClient {                    // the game, as the canvas calls it
public:
    virtual ~CanvasClient();
    virtual void v08();
    virtual void Update(s64 ms);                         // vt+0x0c
    virtual void Paint(class SDKGraphics *graphics);    // vt+0x10
    virtual void Resume();                               // vt+0x14
    virtual void Pause();                                // vt+0x18
    virtual void SetLastLoop();                                 // vt+0x1c
    virtual void KeyPressed(s32 button, s32 time);       // vt+0x20
    virtual void KeyReleased(s32 button, s32 time);
    virtual void v28();
    virtual void v2c();
    virtual void PointerPressed(s32 x, s32 y, s32 time, s32 pointer);    // vt+0x30
    virtual void PointerReleased(s32 x, s32 y, s32 time, s32 pointer);
    virtual void PointerDragged(s32 x, s32 y, s32 time, s32 pointer);
};

class SDKCanvas {
public:
    SDKCanvas();
    ~SDKCanvas();
    virtual void drawButton();                 // the vtable holds two empty functions
    virtual void drawBackground();
    void Init(void *surface);
    void PointerDragged(s32 at, s32 pointer);
    void PointerReleased(s32 at, s32 pointer);
    void PointerPressed(s32 at, s32 pointer);
    void Paint();
    void KeyReleased(u16 key);
    void KeyPressed(u16 key);
    void updateKeys();

    CanvasClient *client;               // 0x04
    s32 *events;                        // 0x08: rings of 16
    union InputValue { u32 at; u16 key; } *values;
    s32 *times, *pointers;
    s32 write, read;                    // 0x18
    u32 word_20;
    u32 frame_pressed;                  // 0x24
    u32 word_28, word_2c;
    u32 keys_pressed;                   // 0x30
    u32 word_34;
    u32 keys_released;                  // 0x38
    s32 blocked;                        // 0x3c: input is dropped while above 0
    class SDKGraphics *graphics;        // 0x40
    class SDKGraphics *GetGraphics() { return graphics; }
};

// The engine's application object, as far as the SDK uses it.
class PGameDispatcher {
public:
    PGameDispatcher();
    virtual s32 OnEvent(u32 event, s32 a, s32 b);
    virtual ~PGameDispatcher();
    virtual s32 Init() = 0;                              // vt+0x0c
    virtual void OnFocus(s32 lost);
    virtual s32 OnInput(s32 key, s32 a, u32 flags);        // vt+0x14
    virtual s32 OnMouseButton(s32 x, s32 y, s32 a, u32 flags);
    virtual s32 OnMouseMove(s32 x, s32 y, s32 moved);
    virtual void OnRedraw();                            // vt+0x20
    virtual void OnClose();
    virtual void OnExit();                            // vt+0x28
    virtual void MainLoop() = 0;
    void Exit(s32 code);
    u32 word_4, word_8;
};
class PGameApp : public PGameDispatcher {
public:
    PGameApp() {}
    virtual ~PGameApp();
};
class SDK : public PGameApp {
public:
    SDK() : text(0) {}
    virtual ~SDK() {}
    TextSystem *text;                   // 0x0c
};

struct SdkStream {
    virtual ~SdkStream();
    virtual void v08();
    virtual s32 Read(void *to, s32 size);                // vt+0x0c
};
struct SdkFile : SdkStream {
    virtual ~SdkFile();
};
class SdkFileSystem {                   // PVFS of the engine
public:
    SdkFileSystem();
    ~SdkFileSystem();
    SdkFile *Open(const char *name, s32 mode);
    u8 pad_0[0x14];
};

void SDK_Shutdown();                    // empty

class SDKMIDlet : public SDK {
public:
    SDKMIDlet() {}
    virtual ~SDKMIDlet() { SDK_Shutdown(); }
    virtual s32 OnEvent(u32 event, s32 a, s32 b);
    virtual s32 Init() = 0;
    virtual void OnFocus(s32 lost);
    virtual s32 OnInput(s32 key, s32 a, u32 flags);
    virtual s32 OnMouseButton(s32 x, s32 y, s32 a, u32 flags);
    virtual s32 OnMouseMove(s32 x, s32 y, s32 moved);
    virtual void OnRedraw();
    virtual void OnClose();
    virtual void OnExit();
    virtual void MainLoop();
    s32 Init(void *surface);
    void StartApp(void *surface);
    void LoadProperties();
    void pauseApp();
    void run();
    void resumeApp();
    void destroyApp();
    s32 Close();
    void freeSDK();
    void loadSDK();
    SDKCanvas *GetCanvas() { return canvas; }

    SDKCanvas *canvas;                  // 0x10
    s32 frame_ms;                       // 0x14
    bool running;                       // 0x18
    s32 paused_at;                      // 0x1c
    s32 clock;                          // 0x20
    u32 last_frame;                     // 0x24
    Vector *properties;                 // 0x28
    class P3D *display;                 // 0x2c
    s32 display_info[12];               // 0x30
    SdkFileSystem files;                // 0x60
};

extern SDKMIDlet *g_MIDlet;

void SDKCanvas_disableInput(s32 blocked);
s32 SDKCanvas_isNewKeyPressed(u32 keys);
void SDKCanvas_push(SDKCanvas *canvas, s32 event, s32 value, u32 time, s32 pointer);
void SDKGraphics_toscreen(class SDKGraphics *graphics);
extern "C" u32 PTickCount();
#endif
