// Orders given to the selected units.
#ifndef MATCHING_ORDERS_H
#define MATCHING_ORDERS_H
#include "game.h"

struct CSelection {
    s32 v00;
    s32 count;                          // 0x04
    u8 pad_8[0x34 - 8];
    CEntity *units[(0x1a38 - 0x34) / 4]; // 0x34
    PVector3 centre;                    // 0x1a38
};
enum { HUD_MODE_5 = 5, HUD_MODE_8 = 8 };        // no orders in these
struct CHud {
    u8 pad_0[0x218];
    s32 mode;                           // 0x218
};
extern CHud *g_Hud;

bool cHUDData_ComputeGravity(CSelection *selection);
void cHUD_SetCursor(CHud *hud, fixed x, fixed y, fixed z, s32 kind);
void Event_selected_unit_goto(CEntity *unit);
s32 Pathfinder_IsWalkable(s32 x0, s32 z0, s32 layer0, s32 x1, s32 z1, s32 layer1, u8 ramps);
#endif
