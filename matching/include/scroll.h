// What the texts and lists of the menus use besides the menus themselves.
#ifndef MATCHING_SCROLL_H
#define MATCHING_SCROLL_H
#include "menu.h"

struct GLES {                           // the SpriteBatch; sprites.h
    u8 pad_0[0x5038];
    s32 forced_mode;                    // 0x5038: the blend mode for everything, 0: each picture's own
};

struct InStream {                       // a file read into memory; sprites.h
    InStream(s32 resource);
    InStream(const char *path);
    ~InStream();
    void *rep;
};
void SDKInputStream_reset(InStream *in);
void SDKInputStream_skip(InStream *in, s32 bytes);
s32 SDKInputStream_getLength(InStream *in);

struct PathStep { s32 x, y; };
struct FlightPath {                     // Path of path.h, as far as the airship needs it
    u8 pad_0[0x28];
    struct {
        u8 pad_0[5];
        s8 count;                       // 0x05
        u8 pad_6[6];
        PathStep *steps;                // 0x0c
    } *parts;                           // 0x28
};
s32 PVector2_Distance(const Point *a, const Point *b);
void PVector2_Normalize(Point *v);

struct MenuApp {
    u8 pad_0[0x10];
    struct {
        u8 pad_0[0x40];
        GLES *gl;                       // 0x40
    } *canvas;                          // 0x10
};
extern MenuApp *g_App;

s32 SDKUtils_getLeadingSpacing();
void SDKUtils_setLeadingSpacing(s32 spacing);
s16 *SDKUtils_wrapString(TextStr *text, s16 *lines, s32 width, u16 mark);
void DrawText(TextStr *text, const s16 *lines, s32 first, s32 count, s32 x, s32 y, s32 align);
s32 SDKCanvas_isNewKeyPressed(u32 keys);
bool CRedAlert3_collPointBox(s32 x, s32 y, s32 left, s32 top, s32 width, s32 height);
#endif
