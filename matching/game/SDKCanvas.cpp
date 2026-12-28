// The canvas: it queues touches and keys and hands the frame to the game.
#include "sdk.h"
#include "sprites.h"
#include "autovec.h"

SDKGraphics *SDKUtils_createGraphics(void *surface);

static inline u32 KeyBit(u16 key)
{
    switch (key) {
    case 48: return 128;
    case 49: return 256;
    case 50: return 512;
    case 51: return 1024;
    case 52: return 2048;
    case 53: return 4096;
    case 54: return 8192;
    case 55: return 16384;
    case 56: return 32768;
    case 57: return 0x10000;
    case 42: return 0x20000;
    case 35: return 0x40000;
    case 3: return 1;
    case 4: return 2;
    case 1: return 4;
    case 2: return 8;
    case 10: return 16;
    case 81: return 32;
    case 87: return 64;
    case 65: return 0x100000;
    default: return 0;
    }
}

void SDKCanvas_push(SDKCanvas *canvas, s32 event, s32 value, u32 time, s32 pointer)
{
    canvas->events[canvas->write] = event;
    canvas->values[canvas->write].at = value;
    canvas->times[canvas->write] = time;
    canvas->pointers[canvas->write] = pointer;
    if (++canvas->write == 16) canvas->write -= 16;
    if (canvas->write == canvas->read) {
        if (++canvas->read == 16) canvas->read -= 16;
    }
}

u32 InputQueue_MapKeyToButton(SDKCanvas *canvas)
{
    s32 read = canvas->read;
    s32 event = canvas->events[read];
    if (event == 3 || event == 4) return canvas->values[read].at;
    return KeyBit(canvas->values[read].key);
}

void SDKCanvas_goToNextKeyEvent(SDKCanvas *canvas)
{
    if (++canvas->read == 16) canvas->read -= 16;
}

void SDKCanvas::drawButton()
{
}

void SDKCanvas::drawBackground()
{
}

void SDKCanvas::PointerDragged(s32 at, s32 pointer)
{
    if (blocked <= 0) SDKCanvas_push(this, 7, at, PTickCount() - g_MIDlet->clock, pointer);
}

void SDKCanvas::PointerReleased(s32 at, s32 pointer)
{
    if (blocked <= 0) SDKCanvas_push(this, 6, at, PTickCount() - g_MIDlet->clock, pointer);
}

void SDKCanvas::PointerPressed(s32 at, s32 pointer)
{
    if (blocked <= 0) SDKCanvas_push(this, 5, at, PTickCount() - g_MIDlet->clock, pointer);
}

void SDKCanvas::Paint()
{
    if (client) client->Paint(graphics);
    SDKGraphics_toscreen(graphics);
}

SDKCanvas::~SDKCanvas()
{
    deleteArrFunc(events);
    deleteArrFunc(values);
    deleteArrFunc(times);
    deleteArrFunc(pointers);
    delete client;
    delete graphics;
}

void SDKCanvas::Init(void *surface)
{
    read = 0;
    write = 0;
    events = (s32 *)newArrFunc(4, 16);
    values = (InputValue *)newArrFunc(4, 16);
    times = (s32 *)newArrFunc(4, 16);
    pointers = (s32 *)newArrFunc(4, 16);
    graphics = SDKUtils_createGraphics(surface);
}

SDKCanvas::SDKCanvas()
{
    client = 0;
    word_20 = 0;
    frame_pressed = 0;
    word_28 = 0;
    word_2c = 0;
    keys_pressed = 0;
    word_34 = 0;
    keys_released = 0;
    blocked = 0;
    PMemSet(this, sizeof(SDKCanvas), 0);        // value and size swapped: clears nothing
}

void SDKCanvas_disableInput(s32 blocked)
{
    SDKCanvas *canvas = g_MIDlet->canvas;
    canvas->word_20 = 0;
    canvas->frame_pressed = 0;
    canvas->word_28 = 0;
    canvas->word_2c = 0;
    canvas->keys_pressed = 0;
    canvas->word_34 = 0;
    canvas->keys_released = 0;
    canvas->blocked = blocked;
    canvas->write = canvas->read;
}

s32 SDKCanvas_isNewKeyPressed(u32 keys)
{
    return (keys & g_MIDlet->canvas->frame_pressed) != 0;
}

void SDKCanvas::KeyReleased(u16 key)
{
    if (blocked <= 0) {
        keys_released |= KeyBit(key);
        SDKCanvas_push(this, 2, key, PTickCount() - g_MIDlet->clock, 0);
    }
}

void SDKCanvas::KeyPressed(u16 key)
{
    if (blocked <= 0) {
        SDKCanvas_push(this, 1, key, PTickCount() - g_MIDlet->clock, 0);
        keys_pressed |= KeyBit(key);
    }
}

void SDKCanvas::updateKeys()
{
    if (!client) return;
    if (blocked > 0) blocked--;
    while (write != read) {
        s32 at = read;
        s32 event = events[at];
        u32 button = InputQueue_MapKeyToButton(this);
        u32 value = values[at].at;
        s32 time = times[at];
        s32 pointer = pointers[at];
        SDKCanvas_goToNextKeyEvent(this);
        if (event == 1)
            client->KeyPressed(button, time);
        else if (event == 2)
            client->KeyReleased(button, time);
        else if (event == 5)
            client->PointerPressed((s32)value >> 16, (u16)value, time, pointer);
        else if (event == 6)
            client->PointerReleased((s32)value >> 16, (u16)value, time, pointer);
        else if (event == 7)
            client->PointerDragged((s32)value >> 16, (u16)value, time, pointer);
    }
    u32 old = word_20;
    word_20 = (word_20 & ~keys_released) | keys_pressed;
    frame_pressed = word_20 & ~old;
    word_28 = frame_pressed | (word_20 & word_34);
    word_2c = keys_released;
    keys_released = keys_released & keys_pressed;
    keys_pressed = 0;
    word_34 = 0;
}
