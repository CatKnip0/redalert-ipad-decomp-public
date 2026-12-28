// What a gesture does on the battlefield (input.cpp).
#ifndef MATCHING_TOUCH_H
#define MATCHING_TOUCH_H
#include "keys.h"
#include "economy.h"
#include "hud.h"

// what a drag does, chosen when it starts
enum DragKind {
    DRAG_CAMERA = 0,
    DRAG_SELECTION_TO_GROUP,
    DRAG_ON_MAP,                        // placing a building or aiming a super weapon
    DRAG_BUILD_LIST,
    DRAG_MINIMAP,
    DRAG_SELECT_BOX,
    DRAG_MODE_16
};
struct GameTouch {                      // part of CRedAlert3
    u8 pad_0[0x114];
    s32 drag_seen;                      // 0x114: keys->drag_count of the drag in hand
    s32 drag_kind;                      // 0x118
};

// The parts of cHUD a gesture works on; the whole class is in hud_main.h, which cannot be used next to hud.h.
struct TouchHud {
    u8 pad_0[4];
    bool dragging;                      // 0x04: the selection is being dragged
    bool aiming;                        // 0x05: the same for mode 16
    bool drag_rect_shown;               // 0x06
    s32 ghost_type;                     // 0x08: of the building being placed
    bool ghost_shown;                   // 0x0c
    u8 pad_d[0x1c - 0xd];
    PVector3 ghost_at;                  // 0x1c
    s32 ghost_layer;                    // 0x28
    u8 pad_2c[0x100 - 0x2c];
    cHUDItem *drag_select_button;       // 0x100
    u8 pad_104[0x1c4 - 0x104];
    bool mode_armed;                    // 0x1c4
    s32 mode;                           // 0x1c8
    u8 pad_1cc[0x1d4 - 0x1cc];
    s32 drop_time;                      // 0x1d4
    u8 pad_1d8[0x218 - 0x1d8];
    s32 state;                          // 0x218
    FingerPoint drag_start, drag_end;   // 0x21c
};
struct TouchSelection {                 // the start of cHUDData
    u8 pad_0[4];
    s32 count;                          // 0x04
    u8 pad_8[0x34 - 8];
    CEntity *units[1];                  // 0x34
};

extern fixed g_FrameDtSeconds;
extern s32 g_ScriptCameraSpeed, g_ScreenWidth, g_ScreenHeight, g_ActiveSquad;

CKeyController *CKeyController_GetInstance();
void CCamera_GetRayPoint(CCamera *camera, s32 x, s32 y, PVector3 *out);
s32 CSceneManager_RayHit(CSceneManager *scene, const PVector3 *from, const PVector3 *direction, fixed reach, u32 mask,
                  PickHit *hit);
void CTerrainEOS_PutBuildingBlueprintOnConstructionMap(Terrain *terrain, const PVector3 *at, s32 type);
void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 layer, s32 extra);
void cHUD_SetCursor(cHUD *hud, fixed x, fixed y, fixed z, s32 kind);
void cHUD_DoDrop(cHUD *hud, s32 x, s32 y);
void cHUD_Scroll(cHUD *hud, s32 dx, s32 dy);
void cHUD_Scroll(cHUD *hud, FingerPoint delta);           // the same functions, called with points
s32 cHUD_RadarSelected(cHUD *hud, s32 x, s32 y);
void cHUD_RadarScroll(cHUD *hud, s32 x, s32 y);
void cHUD_RadarScroll(cHUD *hud, FingerPoint at);
void HUD_PlacementAbort(cHUD *hud);
void HUD_DispatchAction(cHUD *hud, cHUDItem *item, s32 action, s32 arg);
void UI_SelectEntity(cHUD *hud, CEntity *entity);
void cHUDData_MarkUnSelectAll(CSelectionManager *manager);
void Selection_SelectSameTypeOnScreen(CSelectionManager *manager, CEntity *like);
void Event_unit_selected(CEntity *unit);
void Order_GroupMove(CSelectionManager *manager, fixed x, fixed y, fixed z, s32 layer, u8 on_deck);
void Order_GroupMove(CSelectionManager *manager, PVector3 at, s32 layer, u8 on_deck);
void cHUDData_Attack(CSelectionManager *manager, const PVector3 *at, s32 layer, s32 target);
void cHUDData_Garrison(CSelectionManager *manager, s32 target);
s32 cHUDData_CanGarrison(CSelectionManager *manager);
#endif
