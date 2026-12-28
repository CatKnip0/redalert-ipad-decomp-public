// CKeyController: what the fingers are doing.
#ifndef MATCHING_KEYS_H
#define MATCHING_KEYS_H
#include "types.h"

// One finger on the screen; the slot is freed when the finger lifts.
struct Touch {
    u16 id;
    s32 time;                           // 0x04: of the last change
    u16 phase;                          // 0x08: 1 down, 2 moving, 0 lifted
    u16 previous;                       // 0x0a
    s32 x, y;                           // 0x0c
    s32 dx, dy;                         // 0x14
    s32 held;                           // 0x1c
    __attribute__((always_inline)) Touch(u16 id, u16 phase, s32 x, s32 y, s32 now)
    {
        this->id = id;
        previous = 0x151;
        this->phase = phase;
        this->x = x;
        this->y = y;
        time = now;
        dx = 0;
        dy = 0;
        held = 0;
    }
};
enum Gesture {
    GESTURE_NONE = 1,
    GESTURE_TAP = 2,
    GESTURE_DOUBLE_TAP = 4,
    GESTURE_DRAG = 8,
    GESTURE_DRAG_END = 0x16,
    GESTURE_TWO_FINGER_TAP = 50,
    GESTURE_PINCH = 100,
    GESTURE_THREE_FINGERS = 598,
    GESTURE_THREE_FINGERS_END = 1298
};

class CKeyController {
public:
    CKeyController() throw();
    void SetTime(u32 ms);
    void UpdateEnd();
    void Reset();
    void ResetInline();                  // a second copy, called by the HUD
    virtual ~CKeyController();
    s32 FindTouchSlot(s16 not_a, s16 not_b);
    u32 last_time;                      // 0x04
    u32 time;                           // 0x08
    Touch *touches[3];                  // 0x0c
    s32 drag_dx, drag_dy;               // 0x18
    s32 start_x, start_y;               // 0x20: where the finger was before the move that began a drag
    s32 drop_x, drop_y;                 // 0x28: where a drag ended
    s32 drag_count;                     // 0x30
    s32 rect_x0, rect_y0, rect_x1, rect_y1;     // 0x34: around three fingers
    s32 v44, v48;                       // where the last tap or drag was
    s32 v4c, v50;
    s32 zoom;                           // 0x54: fixed
    s32 gesture;                        // 0x58
    s32 gesture_time;                   // 0x5c
    s32 tap_state;                      // 0x60: 4 after one tap
    s32 previous_gesture;               // 0x64
};
#endif
