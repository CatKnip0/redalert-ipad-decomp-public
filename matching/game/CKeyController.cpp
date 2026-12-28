// The touch state. In the order of the original addresses.
#include "keys.h"

void CKeyController::ResetInline()
{
    gesture = GESTURE_NONE;
    tap_state = 1;
    previous_gesture = 1;
    drag_dx = drag_dy = 0;
    v44 = v48 = 0;
    zoom = 0;
    for (s32 i = 0; i < 3; i++)
        if (touches[i]) {
            delete touches[i];
            touches[i] = 0;
        }
}

CKeyController::CKeyController() throw()
{
    drag_count = 0;
    last_time = 0;
    time = 0;
    for (s32 i = 0; i < 3; i++)
        touches[i] = 0;
    v44 = v48 = 0;
    v4c = v50 = 0;
    drag_dx = drag_dy = 0;
    start_x = start_y = 0;
    drop_x = drop_y = 0;
    zoom = 0;
    gesture = 0;
    gesture_time = 0;
    tap_state = 0;
    previous_gesture = 0;
}

void CKeyController::SetTime(u32 ms)
{
    if (v44 || v48) {
        v50 = v48;
        v4c = v44;
    }
    time = ms;
}

void CKeyController::UpdateEnd()
{
    last_time = time;
}

CKeyController::~CKeyController()
{
    for (s32 i = 0; i < 3; i++)
        if (touches[i]) {
            delete touches[i];
            touches[i] = 0;
        }
}

void CKeyController::Reset()
{
    for (s32 i = 0; i < 3; i++)
        if (touches[i]) {
            delete touches[i];
            touches[i] = 0;
        }
    gesture = GESTURE_NONE;
    tap_state = 1;
    previous_gesture = 1;
    drag_dx = drag_dy = 0;
    v44 = v48 = 0;
    zoom = 0;
}
