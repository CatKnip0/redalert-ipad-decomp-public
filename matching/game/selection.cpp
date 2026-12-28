// Selecting units on the screen.
#include "selection.h"

extern s32 g_ActiveSquad;
inline s32 Min(s32 a, s32 b) { return b < a ? b : a; }
inline s32 Max(s32 a, s32 b) { return b < a ? a : b; }
// this file owns the HUD and the selection manager
CHud *g_Hud;
CSelectionManager *g_SelectionManager;

void cHUDData_SelectByScreen(CSelectionManager *manager, s32 x0, s32 y0, s32 x1, s32 y1)
{
    if (g_Hud->mode == HUD_MODE_5)
        return;
    if (g_Hud->mode == HUD_MODE_8)
        return;
    s32 left, right, top, bottom;
    if (x0 <= x1) {
        left = x0;
        right = x1;
    } else {
        left = x1;
        right = x0;
    }
    if (y0 <= y1) {
        top = y0;
        bottom = y1;
    } else {
        top = y1;
        bottom = y0;
    }
    g_ActiveSquad = 0;
    cHUDData_MarkUnSelectAll(manager);
    for (s32 i = 0; i < manager->on_screen_count; i++) {
        CEntity *unit = manager->on_screen[i];
        if (unit->GetAllegiance() != 0 || unit->kind == CLASS_BUILDING)
            continue;
        unit->CalcScreenPos();
        if (left < unit->screen_x && unit->screen_x < right && top < unit->screen_y && unit->screen_y < bottom) {
            if (!unit->IsSelected())
                unit->GetSubType();
            unit->SetSelected(true);
        }
    }
}

bool cHUDData_ComputeGravity(CSelection *selection)
{
    if (g_Hud->mode == HUD_MODE_5)
        return false;
    if (g_Hud->mode == HUD_MODE_8)
        return false;
    while (selection->count > 0) {
        selection->centre = Utils_ComputeGroupCenter(selection->units, selection->count, FIXED(100), FIXED(256));
        return true;
    }
    return false;
}

// a rectangle around three fingers of a scripted demonstration
void Selection_ThreeFingerRect(HudFingers *hud, s32 a, s32 b, s32 c)
{
    ScreenPoint p = hud->finger[a], q = hud->finger[b], r = hud->finger[c];
    s32 left = Min(Min(p.x, q.x), r.x), top = Min(Min(p.y, q.y), r.y);
    s32 right = Max(Max(p.x, q.x), r.x), bottom = Max(Max(p.y, q.y), r.y);
    cHUDData_SelectByScreen(g_SelectionManager, left, top, right, bottom);
}

// a double tap: everything of the same kind that is on the screen
void Selection_SelectSameTypeOnScreen(CSelectionManager *manager, CEntity *like)
{
    if (g_Hud->mode == HUD_MODE_5)
        return;
    if (g_Hud->mode == HUD_MODE_8)
        return;
    while (like->IsVisible()) {
        g_ActiveSquad = 0;
        cHUDData_MarkUnSelectAll(manager);
        for (s32 i = 0; i < manager->on_screen_count; i++) {
            CEntity *unit = manager->on_screen[i];
            if (unit->GetAllegiance() == 0 && unit->GetSubType() == like->GetSubType() && unit->kind == like->kind) {
                if (!unit->IsSelected())
                    unit->GetSubType();
                unit->SetSelected(true);
            }
        }
        break;
    }
}
