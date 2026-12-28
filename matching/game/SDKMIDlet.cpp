// The application object: the frame clock, pause and resume, input, and the text system.
#include "sdk.h"
#include "sprites.h"

struct PDisplay;
class P3D { public: virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void Query(void *info); void ReconfigureDisplay(); };
struct PDisplay { P3D *Get3D(s32 a, s32 b, s32 c); };
class Property : public Object {
public:
    virtual ~Property() { delete name; delete value; }
    TextStr *name, *value;              // 0x04
};
s32 SDKConfig_getMaxFPS();
const char *SDKMIDlet_GetPropertiesPath();
s32 PStrLen(const char *text);

void SDKMIDlet::OnExit()
{
}

s32 SDKMIDlet::OnMouseMove(s32 x, s32 y, s32 moved)
{
    if (moved) canvas->PointerDragged(x << 16 | (u16)y, 0);
    return 0;
}

s32 SDKMIDlet::OnMouseButton(s32 x, s32 y, s32 a, u32 flags)
{
    switch (flags & 1) {
    case 1:
        canvas->PointerPressed(x << 16 | (u16)y, 0);
        break;
    default:
        canvas->PointerReleased(x << 16 | (u16)y, 0);
    }
    return 0;
}

void SDKMIDlet::OnRedraw()
{
    canvas->Paint();
}

void SDKMIDlet::pauseApp()
{
    if (running) return;
    paused_at = PTickCount();
    if (canvas->client) canvas->client->Resume();
    running = true;
}

void SDKMIDlet::run()
{
    u32 now = PTickCount();
    canvas->updateKeys();
    if (canvas->client) canvas->client->Update(now - clock);
    canvas->Paint();
}

void SDKMIDlet::MainLoop()
{
    u32 now = PTickCount();
    if ((s32)(now - last_frame) > frame_ms) {
        g_MIDlet->run();
        last_frame = now;
    }
}

void SDKMIDlet::resumeApp()
{
    if (!running) return;
    s32 before = clock;
    s32 now = PTickCount();
    clock = before - paused_at + now;
    SDKCanvas_disableInput(0);
    running = false;
    if (canvas->client) canvas->client->Pause();
}

void SDKMIDlet::OnFocus(s32 lost)
{
    if (lost)
        resumeApp();
    else
        pauseApp();
}

void SDKMIDlet::destroyApp()
{
    if (canvas->client) canvas->client->SetLastLoop();
    if (properties) {
        for (s32 i = 0; i < properties->Size(); i++) {
            Object *property = (Object *)properties->ElementAt(i);
            delete property;
        }
        delete properties;
    }
    delete canvas;
    freeSDK();
}

s32 SDKMIDlet::Close()
{
    destroyApp();
    return 1;
}

static inline bool IsSpace(u16 c) { return c == ' ' || c == '\t'; }
static inline bool IsLineEnd(u16 c) { return c == '\n' || c == '\r'; }

// "name: value" lines in big-endian UTF-16
void SDKMIDlet::LoadProperties()
{
    const char *path = SDKMIDlet_GetPropertiesPath();
    if (PStrLen(path) == 0) {
        properties = 0;
        return;
    }
    SdkFile *file = g_MIDlet->files.Open(path, 1);
    u16 c = 0;
    TextStr *word = new TextStr(256, 0);
    properties = new Vector;
    file->Read(&c, 2);                  // the byte order mark
    TextStr *name = 0;
    u32 state = 0;                      // 0 before the name, 1 in it, 0x10 before the value, 0x11 in it
    for (;;) {
        if (file->Read(&c, 2) != 2) c = 0;
        c = c >> 8 | c << 8;
        s32 at, end;
        Property *property;
        if (state <= 1) {
            if (IsLineEnd(c)) {
                if (state == 0) continue;
                break;
            }
            if (c == 0) break;
            if (IsSpace(c)) break;
            if (c == ':') {
                name = word->toSDKString();
                word->setLength(0);
                state = 0x10;
            } else {
                at = word->length();
                word->setLength(at + 1);
                word->setCharAt(at, c);
                state = 1;
            }
        } else if (IsLineEnd(c) || c == 0) {
            property = new Property;
            u16 last = word->charAt(word->length() - 1);
            while (IsSpace(last)) {
                word->setLength(word->length() - 1);
                last = word->charAt(word->length() - 1);
            }
            property->value = word->toSDKString();
            property->name = name;
            properties->AddElement(property);
            word->setLength(0);
            state = 0;
            if (c == 0) break;
        } else {
            if (IsSpace(c) && state == 0x10) continue;
            end = word->length();
            word->setLength(end + 1);
            word->setCharAt(end, c);
            state = 0x11;
        }
    }
    delete word;
    delete file;
}

void SDKMIDlet::StartApp(void *surface)
{
    canvas = new SDKCanvas;
    canvas->Init(surface);
    frame_ms = 1000 / SDKConfig_getMaxFPS();
    running = false;
    paused_at = 0;
    clock = 0;
    if (canvas->client) canvas->client->v08();
    LoadProperties();
}

s32 SDKMIDlet::OnEvent(u32 event, s32 a, s32 b)
{
    if (event == 0x20 && GetCanvas()) {
        P3D *gl = (P3D *)GetCanvas()->GetGraphics()->gl;
        if (gl) gl->ReconfigureDisplay();
        display->Query(display_info);
        return 1;
    }
    return PGameDispatcher::OnEvent(event, a, b);
}

s32 SDKMIDlet::OnInput(s32 key, s32 a, u32 flags)
{
    if (flags & 1)
        canvas->KeyPressed(key);
    else
        canvas->KeyReleased(key);
    return 1;
}

s32 SDKMIDlet::Init(void *surface)
{
    last_frame = PTickCount();
    display = ((PDisplay *)this)->Get3D(0, 0, 0);
    if (!display) return 0;
    display->Query(display_info);
    loadSDK();
    StartApp(surface);
    return 1;
}

void SDKMIDlet_exit()
{
    g_MIDlet->Exit(0);
}

void SDKMIDlet::OnClose()
{
    SDKMIDlet_exit();
}

