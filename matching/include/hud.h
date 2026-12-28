// The in-game controls: cHUDItem and the classes on top of it. Virtual functions are in vtable order.
#ifndef MATCHING_HUD_H
#define MATCHING_HUD_H
#include "autovec.h"

class GLES;
class cSprite;
class cHUDItem;
class CStream;
class SDKGraphics;
s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation);

enum HudItemFlag {
    HUD_DISABLED = 1,
    HUD_ANIMATED = 2,
    HUD_HIDDEN = 4,
    HUD_UNIT_ITEM = 8,
    HUD_BUBBLE = 0x10,
    HUD_NO_VOICE = 0x20,
    HUD_SECOND_FRAME = 0x40,
    HUD_TOOLTIP = 0x80
};
// The constructors in hud_ctors.cpp were built where these destructors are inline: there the vtables are not
// defined, which shows in how they are addressed.
#ifdef HUD_INLINE_DTORS
#define HUD_DTOR(name) virtual ~name() {}
#else
#define HUD_DTOR(name) virtual ~name();
#endif
#ifdef HUD_LIST_DTORS                   // hud_controls.cpp has these two written out
#define HUD_LIST_DTOR(name) virtual ~name();
#else
#define HUD_LIST_DTOR(name) HUD_DTOR(name)
#endif
#define HUD_SET(bit, on) do { if (on) flags |= (bit); else flags &= ~(bit); } while (0)

#ifndef MATCHING_FINGER_POINT
#define MATCHING_FINGER_POINT
struct FingerPoint { s32 x, y; };
#endif
struct HudRect {
    void Set(s32 x, s32 y, s32 w, s32 h) { x0 = x; y0 = y; x1 = x + w; y1 = y + h; }
    s32 x0, x1, y0, y1;
};

class cHUDItem {
public:
    cHUDItem();
    __attribute__((noinline)) virtual ~cHUDItem();
    virtual void Render(GLES *gl, s32 a) { RenderAt(gl, a, 0, 0); }               // vt+0x08
    virtual void RenderAt(GLES *gl, s32 a, s32 dx, s32 dy);
    virtual void Update(s32 ms) {}                                                  // vt+0x10
    virtual void Reset() { SetLinkedBuilding(0); ClearRepeats(); }
    virtual void RenderTextVal(s32 x, s32 y) {}
    virtual void RenderTitle(s32 x, s32 y) {}
    virtual void RenderToolTip(GLES *gl, s32 x, s32 y, s32 text, s32 shape, s32 title) {}                                                   // vt+0x20
    virtual void RenderMsg(GLES *gl, s32 steps, s32 x, s32 y, s32 text_x, s32 text_y, bool in_list) {}
    virtual void MoveTo(s32 to_x, s32 to_y);
    virtual bool DoTap(s32 x, s32 y, bool only_test) { return false; }
    virtual bool DoDrag(FingerPoint by) { return false; }                              // vt+0x30
    virtual bool CheckTap(s32 x, s32 y) { return false; }
    virtual void DoAction() {}
    virtual void Open() {}
    virtual void Close() {}                                                         // vt+0x40
    virtual void SetParam(s32 which, s32 value) {}
    virtual void SetClip(s32 x, s32 y, s32 w, s32 h) {}
    virtual s32 GetOAnimLn() { return 0; }
    virtual s32 GetCAnimLn() { return 0; }                                   // vt+0x50
    virtual void SetInputable(s32 action, s32 arg, s32 alt_action, s32 alt_arg) {}
    virtual void SetPendingState(s32 to) {}
    virtual void SetProductionSlot(s32 to) {}
    virtual void SetState(s32 to) {}                                                // vt+0x60
    virtual s32 GetState() { return 0; }
    virtual s32 GetNameTextId() { return -1; }
    virtual s32 GetActionArg() { return -1; }
    virtual void SetAnimStep(s32 to) {}                                             // vt+0x70
    virtual s32 GetProductionSlot() { return -1; }
    virtual void SetLinkedWidget(cHUDItem *other) {}
    virtual u32 GetPrereqMask() { return 0; }
    virtual u32 GetFlags() { return flags; }                                        // vt+0x80
    virtual void ShowTooltip() {}
    virtual void ClearRepeats() {}
    virtual void SetDisabled(bool on) { HUD_SET(HUD_DISABLED, on); }
    virtual void SetSecondFrame(bool on) { HUD_SET(HUD_SECOND_FRAME, on); }         // vt+0x90
    virtual void SetAnimated(bool on) { HUD_SET(HUD_ANIMATED, on); }
    virtual void SetVisible(bool on) { HUD_SET(HUD_HIDDEN, !on); }
    virtual void SetIsUnit(bool on) { HUD_SET(HUD_UNIT_ITEM, on); }
    virtual void ClearFlags(u32 which) { flags &= ~which; }                         // vt+0xa0
    virtual void ShowBubble() { flags |= HUD_BUBBLE; }
    virtual void SetNoVoice() { flags |= HUD_NO_VOICE; }
    virtual void SetStateAnims(s32 a, s32 b) {}
    virtual s32 GetKind() { return -1; }                                            // vt+0xb0
    virtual void SetKind(s32 to) {}
    virtual void SetLinkedBuilding(class CEntity *to) {}
    virtual void SetField3C(s32 to) {}
    virtual bool IsAvailable() { return true; }                                     // vt+0xc0
    virtual bool HasFlags(u32 which) { return (flags & which) == which; }

    cSprite *sprite;                    // 0x04
    s32 x, y;                           // 0x08
    s32 frame;                          // 0x10
    u32 flags;                          // 0x14: HudItemFlag
    s32 list_index;                     // 0x18
    s32 category;                       // 0x1c
    s32 text_height;                    // 0x20: of the speech bubble's text
};

class cHUDButton : public cHUDItem {
public:
    cHUDButton();
    HUD_DTOR(cHUDButton)
    virtual void Render(GLES *gl, s32 a) { RenderAt(gl, a, 0, 0); }
    virtual void RenderAt(GLES *gl, s32 a, s32 dx, s32 dy);
    virtual void Update(s32 ms)
    {
        if (tooltip_ms >= 0) {
            tooltip_ms -= ms;
            if (tooltip_ms < 0)
                flags &= ~HUD_TOOLTIP;
        }
    }
    virtual void RenderTextVal(s32 x, s32 y);
    virtual void RenderTitle(s32 x, s32 y);
    virtual void RenderToolTip(GLES *gl, s32 x, s32 y, s32 text, s32 shape, s32 title);
    virtual void RenderMsg(GLES *gl, s32 steps, s32 x, s32 y, s32 text_x, s32 text_y, bool in_list);
    virtual void MoveTo(s32 to_x, s32 to_y);
    virtual bool OnTap(s32 x, s32 y, bool only_test);
    virtual bool CheckTap(s32 x, s32 y);
    virtual void DoAction();
    virtual void Open();
    virtual void Close();
    virtual void SetParam(s32 which, s32 value);
    virtual void SetInputable(s32 action, s32 arg, s32 alt_action, s32 alt_arg);
    virtual void SetProductionSlot(s32 to) { production_slot = to; SetAnimated(false); }
    virtual void SetState(s32 to) { state = to; anim_step = 0; }
    virtual s32 GetState() { return state; }
    virtual s32 GetNameTextId() { return name_text_id; }
    virtual s32 GetActionArg() { return action_arg; }
    virtual void SetAnimStep(s32 to) { anim_step = to; }
    virtual s32 GetProductionSlot() { return production_slot; }
    virtual u32 GetPrereqMask() { return prereq_mask; }
    virtual void ShowTooltip() { flags |= HUD_TOOLTIP; tooltip_ms = 3000; }
    virtual void ClearRepeats() { repeats = 0; }
    virtual void SetStateAnims(s32 a, s32 b) { state_anim = a; state_anim_alt = b; anim_step = 0; }
    virtual void SetLinkedBuilding(class CEntity *to) { linked_building = to; }
    virtual void SetField3C(s32 to) { v3c = to; }
    virtual bool IsAvailable();
    virtual void RenderLitFrameAt(GLES *gl, s32 x, s32 y);                               // vt+0xc8
    virtual u16 SaveButtonToFile(CStream *stream, u16 crc);
    virtual void LoadButtonFromFile(CStream *stream);

    void SetInputRect(s32 x, s32 y, s32 w, s32 h);
    void SetClosedInputRect(s32 x, s32 y, s32 w, s32 h);

    HudRect touch;                      // 0x24
    s32 repeats;                        // 0x34: queued repeat orders
    s32 alt_frame;                      // 0x38
    s32 v3c;                            // negative: no clock over the picture
    u32 prereq_mask;                    // 0x40: buildings the player must own; negative: none
    s32 state;                          // 0x44: 0 normal, 1 alternate, 2 opening, 3 closing, 4 waits for linked_widget
    s32 production_slot;                // 0x48
    s32 cost;                           // 0x4c
    s32 bubble, bubble_step;            // 0x50: which text the speech bubble shows, negative: none
    s32 tooltip_title_id;               // 0x58
    s32 tooltip_ms;                     // 0x5c, negative: none
    s32 tooltip_text_id;                // 0x60
    s32 tooltip_shape;                  // 0x64
    s32 name_text_id;                   // 0x68
    s32 action, action_arg;             // 0x6c
    s32 alt_action, alt_action_arg;     // 0x74
    s32 state_anim, state_anim_alt;     // 0x7c
    s32 anim_step;                      // 0x84
    s32 caption_height;                 // 0x88
    class CEntity *linked_building;     // 0x8c: being built
    HudRect alt_touch;                  // 0x90: used in state 1
    s32 open_anim, close_anim;          // 0xa0
};

class cHUDAnimButton : public cHUDButton {
public:
    cHUDAnimButton();
    HUD_DTOR(cHUDAnimButton)
    virtual void Render(GLES *gl, s32 a) { RenderAt(gl, a, 0, 0); }
    virtual void RenderAt(GLES *gl, s32 a, s32 dx, s32 dy);
    virtual bool OnTap(s32 x, s32 y, bool only_test);
    virtual bool CheckTap(s32 x, s32 y);
    virtual void DoAction();
    virtual s32 GetOAnimLn();
    virtual s32 GetCAnimLn();
    virtual void SetInputable(s32 action, s32 arg, s32 alt_action, s32 alt_arg);
    virtual void SetPendingState(s32 to) { pending_state = to; }
    virtual void SetLinkedWidget(cHUDItem *other) { linked_widget = other; }

    cHUDItem *linked_widget;            // 0xa8
    s32 linked_state;                   // 0xac: of linked_widget when this one closed
    s32 pending_state;                  // 0xb0
};

class cHUDContainer : public cHUDAnimButton {
public:
    cHUDContainer();
    HUD_LIST_DTOR(cHUDContainer)
    virtual void Render(GLES *gl, s32 a);
    virtual void Update(s32 ms);
    virtual bool OnTap(s32 x, s32 y, bool only_test);
    s32 AddItem(cHUDItem *child);

    CAutoVec<cHUDItem *> children;      // 0xb4
};

class cHUDList : public cHUDAnimButton {
public:
    cHUDList();
    HUD_LIST_DTOR(cHUDList)
    virtual void Render(GLES *gl, s32 a);
    virtual void Update(s32 ms);
    virtual void Reset() { cHUDItem::Reset(); items.last = -1; first = 0; }
    virtual bool OnTap(s32 x, s32 y, bool only_test);
    virtual void SetClip(s32 x, s32 y, s32 w, s32 h);
    s32 AddItem(cHUDItem *item);
    void DoScroll(s32 by);
    bool OnRelease(s32 x, s32 y, s32 dx, s32 dy);

    bool is_structures;                 // 0xb4
    CAutoVec<cHUDItem *> items;         // 0xb8
    CAutoVec<cHUDItem *> items_2;       // 0xcc
    s32 first;                          // 0xe0: the item shown at the top
    s32 columns;                        // 0xe4: 4 on the iPad, else 3
    s32 scroll;                         // 0xe8
    s32 scroll_speed;                   // 0xec
    bool scrolled;                      // 0xf0
    HudRect clip;                       // 0xf4
    cHUDItem *building_item;            // 0x104: the item being built
    u32 building_kinds;                 // 0x108: the prerequisites of all items being built
};

class cHUDTouchSurface : public cHUDItem {
public:
    HUD_DTOR(cHUDTouchSurface)
    virtual void Render(GLES *gl, s32 a) {}
    virtual bool OnTap(s32 x, s32 y, bool only_test);
    virtual bool DoDrag(FingerPoint by);
    bool OnMinimap(s32 x, s32 y);      // src/ calls it cHudMsg::OnTouch
};

class cHUDGauge : public cHUDItem {
public:
    HUD_DTOR(cHUDGauge)
    virtual void RenderAt(GLES *gl, s32 a, s32 dx, s32 dy);
    virtual void SetParam(s32 which, s32 value);

    s32 v24, v28;                       // 0x24: properties 1 and 2
};

class cHUDPosGauge : public cHUDGauge {
public:
    HUD_DTOR(cHUDPosGauge)
    virtual void RenderAt(GLES *gl, s32 a, s32 dx, s32 dy);
    virtual void SetParam(s32 which, s32 value);

    s32 v2c;                            // 0x2c: property 3
};

class cHudMsg : public cHUDItem {       // the message panel: text and objectives
public:
    cHudMsg();
    HUD_DTOR(cHudMsg)
    virtual void Render(GLES *gl, s32 a);
    virtual bool DoDrag(FingerPoint by);
    virtual s32 GetKind() { return kind; }
    virtual void SetKind(s32 to) { kind = to; }
    void DrawBody(GLES *gl, SDKGraphics *batch);
    void DrawText(GLES *gl, SDKGraphics *batch);
    void WriteObjectiveMessage(GLES *gl, SDKGraphics *batch);
    void DrawGraphics(GLES *gl, SDKGraphics *batch);
    void DrawGenericGraphics(GLES *gl, SDKGraphics *batch);

    s32 text_id, title_id;              // 0x24
    s32 v2c;
    s32 stage;                          // 0x30: 0 opens, 1 shows the portrait, 2 shows the text
    s32 v34;
    s32 step, portrait_step;            // 0x38
    s32 portrait, portrait_side;        // 0x40: negative: no portrait
    cSprite *portraits;                 // 0x48
    s32 scroll;                         // 0x4c: of the text, negative
    s32 lines;                          // 0x50: of all the objectives
    s32 knob_y;                         // 0x54: of the scroll bar
    s32 bar_height, scroll_range;       // 0x58
    s32 kind;                           // 0x60
};
#endif
