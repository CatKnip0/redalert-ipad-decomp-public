// What the buttons and markers of the menus use besides scroll.h and frontend.h.
#ifndef MATCHING_MENU_ITEMS_H
#define MATCHING_MENU_ITEMS_H
#include "scroll.h"
#include "frontend.h"

extern "C" void *PMemSet(void *to, s32 value, u32 size);
extern "C" void *memset(void *to, s32 value, __SIZE_TYPE__ size);
extern "C" u32 PTickCount();

struct Scale {                          // 16.16
    Scale(s32 to_x, s32 to_y) : x(to_x), y(to_y) {}
    s32 x, y;
};
void CSpriteActor_DrawCrtAnim(const AnimPlayer *player, GLES *gl, s16 x, s16 y);
void AnimPlayer_DrawScaled(const AnimPlayer *player, GLES *gl, s16 x, s16 y, const Scale &scale);
void XSprite_DrawFrame(cSprite *sprite, s32 frame, s32 x, s32 y, const Scale &scale);     // scale: x and y, 16.16
void XSprite_DrawModule(cSprite *sprite, s32 module, s32 x, s32 y, s32 transform);
void XSprite_DrawArcModule(cSprite *sprite, s32 module, s32 x, s32 y, s32 transform, s32 degrees);
void XSprite_RemImage(cSprite *sprite, s32 index);
void XSprite_loadSpriteGraphics(cSprite *sprite, s32 resource, s32 unused);
void SpriteSheet_ReplaceTextureFile(cSprite *sprite, const char *path, s32 unused);

class MapIndex;                         // the downloaded maps; map_index.cpp
extern MapIndex *g_MapIndex;
bool MapIndex_Contains(MapIndex *index, u32 id);
extern TextStr ***g_CustomMapTitles;    // of each map in each language
extern s32 g_CustomMapIndex;
extern u8 g_Language;

extern bool g_Flag103cb4;               // only MenuButton::Draw uses it: when set, the disabled button 2101 is enabled once

struct ColourBatch {                    // the GLES of scroll.h, for its virtual functions
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual void setColor(u32 argb);                                               // vt+0x0c
};
#define SET_COLOUR(gl, argb) ((ColourBatch *)(gl))->setColor(argb)

struct LoadingApp {                     // CRedAlert3 while a network game loads
    u8 pad_0[0xa8];
    s32 loading, remote_loading;        // 0xa8: 0..360
    const char *host_name;              // 0xb0
};
#define LOADING ((LoadingApp *)g_RedAlert3)
#define OPPONENT_WIFI ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())
#endif
