// Fingers to gestures.
#include "keys.h"
#include "orders.h"
#include "pmath.h"

struct FingerPoint { s32 x, y; };

CKeyController *g_KeyController;

#define MIN(a, b) ((b) < (a) ? (b) : (a))
#define ABS(a) ((a) < 0 ? -(a) : (a))
#define MAX(a, b) ((b) < (a) ? (a) : (b))

CKeyController *CKeyController_GetInstance()
{
    if (!g_KeyController)
        g_KeyController = new CKeyController;
    return g_KeyController;
}

// the first finger that is neither of the two
s32 CKeyController::FindTouchSlot(s16 not_a, s16 not_b)
{
    for (s32 i = 0; i < 3; i++)
        if (touches[i] && touches[i]->id != (u16)not_a && touches[i]->id != (u16)not_b)
            return i;
    return -1;
}

static inline bool IsMode(CHud *hud, s32 mode) { return hud->mode == mode; }
static inline void SetDrag(CKeyController *keys, s32 x, s32 y) { keys->drag_dx = x; keys->drag_dy = y; }
static inline void SetStart(CKeyController *keys, s32 x, s32 y) { keys->start_x = x; keys->start_y = y; }
static inline void SetPoint(CKeyController *keys, s32 x, s32 y) { keys->v44 = x; keys->v48 = y; }

void Touch_ClassifyGesture(CKeyController *keys, s32 now)
{
    if (keys->gesture != GESTURE_NONE)
        keys->previous_gesture = keys->gesture;
    keys->gesture = GESTURE_NONE;
    s32 first = keys->FindTouchSlot(-1, -1);
    if (g_Hud->mode == 4) {
        keys->gesture = GESTURE_NONE;
        keys->tap_state = 1;
        keys->previous_gesture = GESTURE_NONE;
        keys->drag_dx = keys->drag_dy = 0;
        if (first == -1)
            return;
        Touch *a = keys->touches[first];
        SetPoint(keys, a->x, a->y);
        a->phase = 1;
        keys->gesture = GESTURE_TAP;
        keys->tap_state = 1;
        keys->gesture_time = now;
        return;
    }
    if (first == -1)
        return;
    s32 second = keys->FindTouchSlot(keys->touches[first]->id, -1);
    s32 third = second != -1 ? keys->FindTouchSlot(keys->touches[first]->id, keys->touches[second]->id) : -1;
    if (first != -1 && third != -1 && second != -1) {
        if (keys->touches[first]->phase == 0 || keys->touches[second]->phase == 0
                || keys->touches[third]->phase == 0)
            return;
        Touch *a = keys->touches[first];
        Touch *b = keys->touches[second];
        Touch *c = keys->touches[third];
        s32 x0 = MIN(b->x, a->x);
        keys->rect_x0 = MIN(x0, c->x);
        s32 y0 = MIN(b->y, a->y);
        keys->rect_y0 = MIN(y0, c->y);
        s32 x1 = MAX(b->x, a->x);
        keys->rect_x1 = MAX(x1, c->x);
        s32 y1 = MAX(b->y, a->y);
        keys->rect_y1 = MAX(y1, c->y);
        keys->gesture = GESTURE_THREE_FINGERS;
        keys->tap_state = 1;
        keys->gesture_time = now;
    } else if (second != -1) {
        // no gestures with two fingers in these states of the HUD
        if (IsMode(g_Hud, 5) || IsMode(g_Hud, 8) || IsMode(g_Hud, 6) || IsMode(g_Hud, 4))
            return;
        keys->drag_dx = keys->drag_dy = 0;
        if (keys->touches[first]->phase == 0 && keys->touches[second]->phase == 0
                && keys->touches[first]->previous == 1 && keys->touches[second]->previous == 1) {
            keys->zoom = 0;
            keys->gesture = GESTURE_TWO_FINGER_TAP;
            keys->tap_state = 1;
            keys->gesture_time = now;
        } else if (keys->touches[first]->phase == 2 && keys->touches[second]->phase == 2) {
            keys->tap_state = 1;
            keys->gesture_time = now;
            keys->gesture = GESTURE_PINCH;
            Touch *a = keys->touches[first];
            Touch *b = keys->touches[second];
            // the fingers moved apart or together: zoom by how far the first one moved
            s32 old_x = a->x - a->dx;
            s32 ex = a->x - b->x;
            s32 old_y = a->y - a->dy;
            s32 ey = a->y - b->y;
            s32 px = old_x - (b->x - b->dx);
            s32 py = old_y - (b->y - b->dy);
            s32 sign = (-(ey * ey) - ex * ex) + (px * px + py * py) > 0 ? 1 : -1;
            s32 moved = ABS(a->x - old_x) + ABS(a->y - old_y);
            keys->zoom += FixDiv(sign * moved * 65536, 10 << 16);
        }
    } else if (first != -1 && second == -1 && third == -1) {
        Touch *a = keys->touches[first];
        if (a->phase == 0 && a->previous == 1) {
            if (keys->tap_state == 4) {
                if (now - keys->gesture_time < 250) {
                    SetPoint(keys, a->x, a->y);
                    keys->gesture = GESTURE_DOUBLE_TAP;
                    keys->tap_state = 1;
                    keys->gesture_time = now;
                } else {
                    keys->tap_state = 1;
                }
            } else if (keys->tap_state == 1) {
                SetPoint(keys, a->x, a->y);
                keys->gesture_time = now;
                keys->gesture = GESTURE_TAP;
                keys->tap_state = 4;
            } else {
                keys->gesture = GESTURE_NONE;
                keys->tap_state = 1;
                keys->previous_gesture = GESTURE_NONE;
                keys->drag_dx = keys->drag_dy = 0;
                keys->v44 = keys->v48 = 0;
                keys->zoom = 0;
            }
            keys->drag_dx = keys->drag_dy = 0;
            keys->zoom = 0;
        } else if (a->phase == 2) {
            keys->gesture = GESTURE_DRAG;
            keys->tap_state = 1;
            keys->gesture_time = now;
            if (a->held >= 75 || Abs(a->dx) > 1 || Abs(a->dy) > 1) {
                SetDrag(keys, a->dx, a->dy);
                keys->touches[first]->dx = 0;
                keys->touches[first]->dy = 0;
                SetPoint(keys, keys->touches[first]->x, keys->touches[first]->y);
            }
            if (keys->previous_gesture != GESTURE_DRAG) {
                keys->drag_count++;
                SetStart(keys, keys->touches[first]->x - keys->touches[first]->dx,
                         keys->touches[first]->y - keys->touches[first]->dy);
            }
        } else {
            a->phase = 1;
            if (keys->tap_state == 1) {
                keys->gesture = GESTURE_NONE;
                keys->previous_gesture = GESTURE_NONE;
                keys->gesture_time = now;
                keys->drag_dx = keys->drag_dy = 0;
                keys->v44 = keys->v48 = 0;
                keys->zoom = 0;
            }
        }
    }
}

static inline s32 FreeSlot(CKeyController *keys)
{
    if (!keys->touches[0])
        return 0;
    if (!keys->touches[1])
        return 1;
    if (!keys->touches[2])
        return 2;
    return -1;
}

// into a free slot, or the one of the oldest finger
static inline __attribute__((always_inline)) void AddTouch(CKeyController *keys, Touch *t, s32 now)
{
    s32 to = FreeSlot(keys);
    if (to != -1) {
        keys->touches[to] = t;
        return;
    }
    s32 oldest = -1;
    s32 when = now;
    for (s32 i = 0; i < 3; i++)
        if (keys->touches[i]->time < when) {
            when = keys->touches[i]->time;
            oldest = i;
        }
    if (oldest != -1) {
        if (keys->touches[oldest])
            delete keys->touches[oldest];
        keys->touches[oldest] = t;
    } else {
        delete t;
    }
}

void Touch_HandleEvents(CKeyController *keys, u32 event, s32 x, s32 y, s32 now)
{
    u16 id = event >> 16, phase = event;
    if (g_Hud->mode == 4) {
        for (s32 i = 0; i < 3; i++)
            if (keys->touches[i]) {
                delete keys->touches[i];
                keys->touches[i] = 0;
            }
        keys->touches[0] = new Touch(id, phase, x, y, now);
    } else {
        s32 slot;
        Touch *old = keys->touches[0];
        if (old && old->id == id) {
            slot = 0;
        } else {
            old = keys->touches[1];
            if (old && old->id == id) {
                slot = 1;
            } else {
                old = keys->touches[2];
                if (old && old->id == id)
                    slot = 2;
                else
                    slot = -1;
            }
        }
        if (slot != -1) {
            if (phase == 0) {
                old->previous = old->phase;
                keys->touches[slot]->phase = phase;
            }
        }
        if (slot == -1) {
            if (phase != 0)
                AddTouch(keys, new Touch(id, phase, x, y, now), now);
        }
        if (phase == 0 && slot != -1) {
            if (keys->previous_gesture == GESTURE_THREE_FINGERS) {
                keys->gesture_time = now;
                keys->gesture = GESTURE_THREE_FINGERS_END;
                keys->tap_state = 1;
            } else if (keys->previous_gesture == GESTURE_DRAG) {
                keys->gesture = GESTURE_DRAG_END;
                keys->tap_state = 1;
                keys->gesture_time = now;
                keys->drop_x = keys->touches[slot]->x;
                keys->drop_y = keys->touches[slot]->y;
            } else if (keys->gesture != GESTURE_DRAG) {
                Touch_ClassifyGesture(keys, now);
            }
            if (keys->touches[slot]) {
                delete keys->touches[slot];
                keys->touches[slot] = 0;
            }
            return;
        }
    }
    Touch_ClassifyGesture(keys, now);
}

void CKeyController_SetDragTouchObject(CKeyController *keys, u32 event, s32 x, s32 y, s32 now)
{
    u16 id = event >> 16;
    for (s32 slot = 0; slot < 3; slot++) {
        Touch *t = keys->touches[slot];
        if (!t || t->id != id)
            continue;
        s32 dx = x - t->x, dy = y - t->y;
        if (Abs(dx) > 1 || Abs(dy) > 1) {
            s32 held = now - t->time;
            t->previous = t->phase;
            keys->touches[slot]->phase = event;
            keys->touches[slot]->held = held;
            keys->touches[slot]->time = now;
            keys->touches[slot]->x = x;
            keys->touches[slot]->y = y;
            keys->touches[slot]->dx = dx;
            keys->touches[slot]->dy = dy;
        }
        break;
    }
    Touch_ClassifyGesture(keys, now);
}

// every frame: remembers the gesture; with none for 300 ms the taps and fingers are forgotten
void Touch_GestureHandlerD(CKeyController *keys, u32 now)
{
    if (keys->gesture != GESTURE_NONE)
        keys->previous_gesture = keys->gesture;
    if (keys->gesture == GESTURE_NONE && now - keys->gesture_time > 300) {
        keys->gesture = GESTURE_NONE;
        keys->tap_state = 1;
        keys->previous_gesture = GESTURE_NONE;
        keys->drag_dy = 0;
        keys->drag_dx = 0;
        keys->v48 = 0;
        keys->v44 = 0;
        keys->zoom = 0;
        for (s32 i = 0; i < 3; i++)
            if (keys->touches[i]) {
                delete keys->touches[i];
                keys->touches[i] = 0;
            }
        keys->gesture_time = now;
    }
}
