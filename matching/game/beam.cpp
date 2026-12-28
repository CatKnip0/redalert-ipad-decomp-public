#include "combat.h"

CSelectionManager *g_SelectionManager;                                  // the file of the HUD owns it

void cHUDData_RemTesla(CSelectionManager *manager, s32 i)
{
    if (i < 48)
        BEAMS(manager)[i].age = -1;
    for (s32 j = i; j < 47; j++)
        BEAMS(manager)[j] = BEAMS(manager)[j + 1];
}

void cHUDData_AddTesla(CSelectionManager *manager, const PVector3 *at, s32 target, s32 kind, fixed width, bool to_muzzle,
                bool follow, s32 attacker)
{
    if (!Level_GetEntity(target))
        return;
    for (s32 i = 0; i < 47; i++) {
        BeamEntry *beam = &BEAMS(manager)[i];
        if (beam->age < 0) {
            beam->age = 0;
            beam->kind = kind;
            beam->from = *at;
            beam->width = width;
            beam->target = target;
            beam->to_muzzle = to_muzzle;
            beam->follow = follow;
            beam->attacker = attacker;
            return;
        }
    }
}

void Beam_Update(cHUD *hud, GLES *gl, s32 a, s32 ms)
{
    for (s32 i = 0; i < 48; i++) {
        if (BEAMS(g_SelectionManager)[i].age < 0)
            return;
        CEntity *target = Level_GetEntity(BEAMS(g_SelectionManager)[i].target);
        CEntity *shooter = 0;
        if (!target) {
            cHUDData_RemTesla(g_SelectionManager, i);
            i--;
            continue;
        }
        if (BEAMS(g_SelectionManager)[i].attacker >= 0) {
            shooter = Level_GetEntity(BEAMS(g_SelectionManager)[i].attacker);
            if (!shooter) {
                cHUDData_RemTesla(g_SelectionManager, i);
                i--;
                continue;
            }
        }
        PVector3 to = target->position;
        to.y += 0x10000;
        CSelectionManager *selection = g_SelectionManager;
        if (BEAMS(selection)[i].to_muzzle) {
            CMeshKeyFrameAnimation *model = target->body;
            if (model->mesh->muzzles)
                to = to + *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
        }
        if (BEAMS(selection)[i].follow && shooter)
            shooter->GetBeamStart(&BEAMS(selection)[i].from);
        cHUD_LineSprite(hud, gl, a, &BEAMS(g_SelectionManager)[i], &to, BEAMS(g_SelectionManager)[i].width,
                  BEAMS(g_SelectionManager)[i].age, BEAMS(g_SelectionManager)[i].kind, 0);
        BEAMS(g_SelectionManager)[i].age += ms;
        if (XSprite_GetAnimLength(g_SpriteTable[9], BEAMS(g_SelectionManager)[i].kind) <=
            BEAMS(g_SelectionManager)[i].age) {
            cHUDData_RemTesla(g_SelectionManager, i);
            i--;
        }
    }
}
