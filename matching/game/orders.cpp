#include "orders.h"

// this file owns the HUD
CHud *g_Hud;

void cHUDData_Attack(CSelection *selection, const PVector3 &at, s32 layer, s32 target)
{
    if (g_Hud->mode == HUD_MODE_5)
        return;
    if (g_Hud->mode == HUD_MODE_8)
        return;
        for (s32 i = 0; i < selection->count; i++) {
            CEntity *unit = selection->units[i];
            if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80))
                unit->DoAction(ORDER_ATTACK, target, at.x, at.y, at.z, layer, 0);
        }
}

void cHUDData_Garrison(CSelection *selection, s32 target)
{
    if (g_Hud->mode == HUD_MODE_5)
        return;
    if (g_Hud->mode == HUD_MODE_8)
        return;
        for (s32 i = 0; i < selection->count; i++) {
            CEntity *unit = selection->units[i];
            if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80))
                unit->DoAction(ORDER_ENTER_GARRISON, target, 0, 0, 0, -1, 0);
        }
}

static inline bool HUD_TakesNoOrders()
{
    if (g_Hud->mode == HUD_MODE_5)
        return true;
    if (g_Hud->mode == HUD_MODE_8)
        return true;
    return false;
}

// Each unit keeps its place around the centre of the group, drawn in until the straight line from the goal is free.
void Order_GroupMove(CSelection *selection, fixed x, fixed y, fixed z, s32 layer, u8 attack)
{
    if (HUD_TakesNoOrders())
        return;
    if (!cHUDData_ComputeGravity(selection))
        return;
    if (selection->count > 0 && selection->units[0]->GetAllegiance() == 0) {
        if (attack)
            cHUD_SetCursor(g_Hud, x, y, z, 3);
        else
            cHUD_SetCursor(g_Hud, x, y, z, 0);
    }
    s32 i;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    fixed map_x = FixMul(IntToFix(terrain->cells_x), terrain->cell_size);
    fixed map_z = FixMul(IntToFix(terrain->cells_z), terrain->cell_size);
    for (i = 0; i < selection->count; i++) {
        CEntity *unit = selection->units[i];
        if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80)) {
            PVector3 at = unit->position;
            fixed dx = at.x - selection->centre.x, dz = at.z - selection->centre.z;
            s32 goal_x = FixToInt(FixDiv(x, terrain->cell_size));
            s32 goal_z = FixToInt(FixDiv(z, terrain->cell_size));
            Terrain *ground = CSceneManager::GetInstance()->world->terrain;
            for (;;) {
                if (Abs(dx) + Abs(dz) < IntToFix(16)) {
                    if (Pathfinder_IsWalkable(goal_x, goal_z, 0, FixToInt(FixDiv(x + dx, ground->cell_size)), FixToInt(FixDiv(z + dz, ground->cell_size)), 0, 1))
                        break;
                }
                if (Abs(dz) + Abs(dx) <= 2)
                    break;
                dx >>= 1;
                dz >>= 1;
            }
            fixed to_x = x + dx, to_z = z + dz;
            to_x = to_x < 0 ? 0 : to_x;
            if (to_x >= map_x)
                to_x = map_x - 1;
            to_z = to_z < 0 ? 0 : to_z;
            if (to_z >= map_z)
                to_z = map_z - 1;
            if (unit->kind == CLASS_UNIT) {
                Event_selected_unit_goto(unit);
                ((CUnit *)unit)->target = -1;
            }
            unit->DoAction(ORDER_MOVE, -1, to_x, y, to_z, layer, 0);
            if (unit->kind == CLASS_UNIT) {
                switch (unit->type) {
                case 1: case 3: case 11: case 13: case 33: case 34:
                    unit->FireOnMove(true);
                    break;
                default:
                    unit->FireOnMove(false);
                    break;
                }
            }
        }
    }
}
