// Picking units with the fingers.
#ifndef MATCHING_SELECTION_H
#define MATCHING_SELECTION_H
#include "orders.h"

struct ScreenPoint { s32 x, y; };
struct HudFingers {                     // part of the HUD
    u8 pad_0[0x22c];
    ScreenPoint finger[1];              // 0x22c
};

void cHUDData_MarkUnSelectAll(CSelectionManager *manager);
PVector3 Utils_ComputeGroupCenter(CEntity **units, s32 count, fixed radius, fixed reach);
void cHUDData_SelectByScreen(CSelectionManager *manager, s32 x0, s32 y0, s32 x1, s32 y1);
#endif
