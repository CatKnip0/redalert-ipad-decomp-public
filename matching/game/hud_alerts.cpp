// The warnings for a base or a unit under attack. Each keeps quiet for 30 seconds after speaking.
#include "hud_main.h"
#include "entity.h"
#include "pmath.h"

struct HudMessage {
    s32 text, name, ms;
};
void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message);
void PlayEvaEvent(s32 event, s32 priority);
void cHUDData_AddBlip(CSelectionManager *selection, const PVector3 &at, s32 kind);
void Event_querry_unique_sound(s32 a, s32 b, s32 c, s32 priority, s32 *last, s32 seconds);
static inline void Say(cHUDData *data, s32 text)
{
    HudMessage message;
    message.text = text;
    message.name = -1;
    message.ms = 5000;
    cFastCQueue_tHUDText_EnQ(&data->event_ring, &message);
}
s32 g_BaseUnderAttackTime;

// The blink of the no-power icon: a new round at most once a second, and only when the last one has ended.
void CBuilding_UpdateLowPowerFlicker(CBuilding *building)
{
    if (!building->blink) {
        if (g_GameClock - building->blink_time > 1000) {
            building->blink_time = g_GameClock;
            building->blink = true;
        }
    }
}

void CBuilding_StopLowPowerFlicker(CBuilding *building)
{
    building->blink_time = g_GameClock;
    building->blink = false;
}

void Event_building_under_attack(CEntity *building)
{
    if (building && building->GetAllegiance() == 0) {
        s32 now = PGetTime();
        if (now - g_BaseUnderAttackTime >= 30) {
            g_BaseUnderAttackTime = now;
            if (building->type == 0) {
                PlayEvaEvent(10, 2);
                Say((cHUDData *)g_SelectionManager, 0x1e4);
            } else {
                if (building->type == 2) {
                    Say((cHUDData *)g_SelectionManager, 0x1e5);
                } else {
                    Say((cHUDData *)g_SelectionManager, 0x1e3);
                }
                PlayEvaEvent(11, 2);
            }
            cHUDData_AddBlip(g_SelectionManager, building->position, 3);
        }
    }
}
