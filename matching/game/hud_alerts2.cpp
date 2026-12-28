// The warning for a unit under attack: the adviser speaks for one off the screen, a hero answers for himself.
#include "hud_main.h"
#include "entity.h"
#include "pmath.h"

struct HudMessage { s32 text, name, ms; };
void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message);
void PlayEvaEvent(s32 event, s32 priority);
void cHUDData_AddBlip(CSelectionManager *selection, const PVector3 &at, s32 kind);
void Event_querry_unique_sound(s32 a, s32 b, s32 c, s32 priority, s32 *last, s32 seconds);
s32 g_UnitUnderAttackTime;
s32 g_HeroUnderFireTime;

void Event_unit_under_atack(CEntity *unit)
{
    if (unit && unit->GetAllegiance() == 0) {
        if (!unit->IsVisible()) {
            HudMessage message;
            message.text = 0x1e1;
            message.name = -1;
            message.ms = 5000;
            cFastCQueue_tHUDText_EnQ(&((cHUDData *)g_SelectionManager)->event_ring, &message);
            s32 now = PGetTime();
            if (now - g_UnitUnderAttackTime >= 30) {
                g_UnitUnderAttackTime = now;
                PlayEvaEvent(27, 4);
                cHUDData_AddBlip(g_SelectionManager, unit->position, 3);
            }
        } else if (unit->type == 5 || unit->type == 6 || unit->type == 28) {
            Event_querry_unique_sound(46, 47, 48, 4, &g_HeroUnderFireTime, 30);
        }
    }
}
