// The in-game controls: the HUD, the selection manager and the level's objectives, waypoints and trigger areas.
#ifndef MATCHING_HUD_MAIN_H
#define MATCHING_HUD_MAIN_H
#include "game.h"

struct P3D;

struct Area {                           // 0x48 bytes
    fixed x0, z0, x1, z1;
    s32 id;                             // 0x10
    s32 state;                          // 0x14
    s32 inside;                         // 0x18: entities counted in it
    s32 repeat;                         // 0x1c
    s32 owner, kind, type;              // 0x20: filters
    s32 needed;                         // 0x2c
    s32 script, args[4];                // 0x30
    s32 group;                          // 0x44: given to the first unit found
};
struct MapWaypoint {                    // 0x18 bytes
    s32 id;
    s32 x, z;
    s32 angle;                          // 0x0c
    s32 a, b;
};
struct Objective {                      // 0x30 bytes
    s32 id;
    s32 lines;                          // 0x04: of the wrapped text
    s32 kind;                           // 0x08
    s32 text;                           // 0x0c
    s32 pad_10;
    s32 state;                          // 0x14
    s32 marker;                         // 0x18
    PVector3 at;                        // 0x1c
    s32 pad_28[2];
};
// The widgets are written elsewhere; only what the HUD calls is declared. The numbers are offsets in the vtable.
class cHUDItem {
public:
    cHUDItem();
    virtual ~cHUDItem();
    virtual void Render(P3D *gl, s32 steps);              // 0x08
    virtual void v0c(); virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void RenderToolTip(P3D *gl, s32 x, s32 y, s32 title, s32 faction, s32 type);     // 0x20
    virtual void v24();
    virtual void SetPosition(s32 x, s32 y);                     // 0x28
    virtual s32 v2c(s32 x, s32 y, s32 a);                     // a tap
    virtual void Drag();                                        // 0x30
    virtual bool v34(s32 x, s32 y);                              // contains the point
    virtual void DoAction();                                    // 0x38
    virtual void Open();                                        // 0x3c
    virtual void Close();                                       // 0x40
    virtual void SetParam(s32 property, s32 value);          // 0x44
    virtual void SetArea(s32 a, s32 b, s32 c, s32 d);           // 0x48
    virtual void v4c(); virtual void v50();
    virtual void SetAction(s32 action, s32 arg, s32 action2, s32 arg2);     // 0x54
    virtual void v58(s32 on);
    virtual void SetProductionSlot(s32 slot);                   // 0x5c
    virtual void SetState(s32 state);                           // 0x60
    virtual s32 GetState();                                     // 0x64
    virtual void v68();
    virtual s32 GetBuildType();                                 // 0x6c
    virtual void v70(); virtual s32 GetItemType();                                  // 0x74
    virtual void Attach(cHUDItem *other);                       // 0x78
    virtual u32 GetRequirements();                              // 0x7c
    virtual u32 GetFlags();                                     // 0x80
    virtual void v84();
    virtual void ClearRepeats();                                // 0x88
    virtual void SetEnabled(bool on);                           // 0x8c: despite the name, true greys it out (SetDisabled in hud.h)
    virtual void v90();
    virtual void SetPressed(bool on);                           // 0x94
    virtual void SetVisible(bool on);                           // 0x98
    virtual void SetAvailable(bool on);                         // 0x9c
    virtual void va0(s32 flags); virtual void va4();
    virtual void Refresh();                                     // 0xa8
    virtual void SetIcons(s32 a, s32 b);                        // 0xac
    virtual s32 GetKind();                                      // 0xb0
    virtual void SetKind(s32 kind);                             // 0xb4
    virtual void SetPlacedSlot(s32 slot);                       // 0xb8
    virtual void SetItemType(s32 type);                         // 0xbc
    virtual void vc0(); virtual s32 vc4(s32 squad);
    virtual void RenderLitFrameAt(P3D *gl, s32 x, s32 y);           // 0xc8
    virtual u16 Save(CStream *stream, u16 crc);                 // 0xcc
    virtual void Load(CStream *stream);                         // 0xd0

    void *sprite;                       // 0x04
    s32 x, y;                           // 0x08
    s32 frame;                          // 0x10
    u32 flags;                          // 0x14
    s32 pad_18[3];
    // the extra words of the simpler widgets start at 0x24
};
class cHUDTouchSurface : public cHUDItem {
public:
    virtual void Render(P3D *gl, s32 steps);
    s32 width, height;                  // 0x24
};
class cHUDGauge : public cHUDItem {
public:
    cHUDGauge() : value(1), maximum(1) {}
    virtual void Render(P3D *gl, s32 steps);
    s32 value, maximum;                 // 0x24
};
class cHUDPosGauge : public cHUDGauge {
public:
    cHUDPosGauge() : position(1) {}
    virtual void Render(P3D *gl, s32 steps);
    s32 position;                       // 0x2c
};
class cHUDButton : public cHUDItem {    // 0x90 bytes
public:
    cHUDButton();
    s32 pad_24[3];
    s32 pad_30[2];
    s32 alt_frame;                      // 0x38
    void SetInputRect(s32 x, s32 y, s32 width, s32 height);
    void SetClosedInputRect(s32 x, s32 y, s32 width, s32 height);
    u8 pad_3c[0x90 - 0x3c];
};
class cHUDAnimButton : public cHUDButton {          // 0xb4 bytes
public:
    cHUDAnimButton();
    s32 alt_touch[4];                   // 0x90
    s32 open_anim, close_anim;          // 0xa0
    void *linked;                       // 0xa8
    u8 pad_ac[0xb4 - 0xac];
};
class cHUDContainer : public cHUDAnimButton { public: cHUDContainer(); void AddItem(cHUDItem *child); u8 pad_b4[200 - 0xb4]; };
class cHUDList : public cHUDAnimButton {
public:
    cHUDList();
    s32 OnRelease(s32 a, s32 b, s32 c, s32 d);
    void DoScroll(s32 by);
    void AddItem(cHUDItem *item);
    u8 pad_b4[0x10c - 0xb4];
};
class cHudMsg : public cHUDItem {       // 100 bytes
public:
    cHudMsg();
    void OnTouch();
    s32 text, title;                    // 0x24
    s32 pad_2c;                         // 0x2c
    s32 style;                          // 0x30
    s32 v34, step, v3c;                 // 0x34
    s32 portrait, side;                 // 0x40
    void *avatars;                      // 0x48
    u8 pad_4c[100 - 0x4c];
};

#ifndef MATCHING_FINGER_POINT
#define MATCHING_FINGER_POINT
struct FingerPoint { s32 x, y; };
#endif
class cSprite;
void XSprite_SetGraphics(void *batch);
void XSprite_DrawFrame(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags);
void XSprite_DrawAnimFrame(cSprite *sprite, s32 animation, s32 step, s32 x, s32 y, s32 flags);
struct HudPoint { s32 x, y, z; };
class cHUD {                            // 0x2a8 bytes
public:
    cHUD();
    virtual ~cHUD();
    static void Create();
    s32 Render(P3D *gl);
    void UnselectButtons();
    void FocusSelection();
    void ResetForLevelEnd();
    cHUDItem *GetHUDItem(s32 list, s32 index);
    u16 SaveHUDMembersToFile(CStream *stream, u16 crc);
    void LoadHUDMembersFromFile(CStream *stream);
    void StartLevel();
    s32 WantDrag(s32 a, s32 b, s32 c, s32 d);

    union { u8 pad_4[2]; struct { bool v04, v05; }; };          // 0x04
    bool drag_rect_shown;               // 0x06
    bool finger_dropped;                // 0x07
    s32 pad_8;
    bool pad_c;
    u8 pad_d[0x10 - 0xd];
    CMeshKeyFrameAnimation *markers[3]; // 0x10
    PVector3 pad_1c;
    s32 pad_28;
    void *text;                         // 0x2c
    CAutoVec<cHUDItem *> message_list;  // 0x30
    union {                             // 0x44
        cHUDAnimButton *order_buttons[4];
        struct { cHUDAnimButton *order_button_0, *order_button_1, *order_button_2, *order_button_3; };
    };
    s32 letterbox_progress;             // 0x54
    s32 letterbox_mode;                 // 0x58
    s32 letterbox_speed;                // 0x5c
    PVector3 retreat_point;             // 0x60
    bool has_retreat_point;             // 0x6c
    CAutoVec<cHUDItem *> widgets;       // 0x70
    CAutoVec<cHUDItem *> category_buttons;              // 0x84
    CAutoVec<cHUDItem *> structures_items;              // 0x98
    CAutoVec<cHUDItem *> infantry_items;                // 0xac
    CAutoVec<cHUDItem *> mechanized_items;              // 0xc0
    union { cHUDButton *squad_tabs[3]; cHUDAnimButton *squad_anim_tabs[3]; };           // 0xd4
    u32 squad_flash_mask[3];            // 0xe0
    s32 squad_flash_step[3];            // 0xec
    cHUDButton *minimap_border;         // 0xf8
    cHUDItem *minimap_surface;          // 0xfc
    cHUDButton *drag_select_button;     // 0x100
    cHUDButton *add_to_squad_button, *select_all_button, *retreat_button;       // 0x104
    cHUDItem *power_meter, *power_arrow;                // 0x110
    cHUDButton *repair_button;          // 0x118
    s32 pad_11c;
    cHUDButton *menu_button;            // 0x120
    cHUDItem *skip_button;              // 0x124
    cHUDButton *marker_buttons[5];      // 0x128
    cHUDButton *sell_button;            // 0x13c
    cHUDItem *hint_widget, *countdown_widget;           // 0x140
    cHUDButton *mechanized_tab;         // 0x148
    cHUDItem *widget_14c;               // 0x14c
    s32 anim_ms, message_ms;            // 0x150: time not yet turned into animation steps of 50 ms
    s32 billboard[16];                  // 0x158: the matrix that lays a sprite on the ground
    s32 pad_198;
    bool billboard_ready;               // 0x19c
    union { struct { s32 marker_x, marker_y, marker_z; }; HudPoint marker; };   // 0x1a0: where the order marker shows
    union { struct { s32 drop_x, drop_y, drop_z; }; HudPoint drop; };           // 0x1ac
    s32 marker_frame, marker_animation, marker_time;    // 0x1b8
    bool mode_armed;                    // 0x1c4
    s32 mode;                           // 0x1c8
    s32 mode_arg;
    cHUDItem *placement;                // 0x1d0: the build button being dragged onto the map
    s32 drop_time;                      // 0x1d4
    s32 power_scale;                    // 0x1d8
    cHUDItem *tutorial_target;          // 0x1dc
    s32 target_x, target_y;             // 0x1e0
    s32 tutorial_step;                  // 0x1e8
    s32 point_x, point_y;               // 0x1ec
    s32 hand_x, hand_y;                 // 0x1f4
    s32 pad_1fc[2];
    bool hand_shown;                    // 0x204
    s32 hand_anim;                      // 0x208
    s32 step_count;                     // 0x20c
    s32 tutorial_mode;                  // 0x210
    s32 tutorial_scroll;                // 0x214
    s32 state;                          // 0x218
    FingerPoint drag_start, drag_end;   // 0x21c
    FingerPoint fingers[3];             // 0x22c
    FingerPoint finger_from[3];         // 0x244
    s32 finger_a[3], finger_b[3];       // 0x25c
    s32 build_list;                     // 0x274: index in widgets
    s32 category_strip;                 // 0x278
    s32 structures_open;                // 0x27c
    s32 hide_arrow;                     // 0x280
    s32 unused_284[5];                  // 0x284: set to -1 and never read here
    s32 previous_state;                 // 0x298
    bool strip_hidden;                  // 0x29c
    bool skip_draw;                     // 0x29d: draw nothing once
    s32 skip_countdown;                 // 0x2a0
    s32 v2a4;                           // set to 0 and never read here
};
extern cHUD *g_Hud;

struct HudSelectionList {               // the start of cHUDData
    u8 pad_0[4];
    s32 count;                          // 0x04
};
struct HudBeam { s32 pad_0[4]; s32 age; s32 pad_14[4]; };
struct RadarPing { PVector3 at; s32 age; s32 animation; };
struct AttachedMesh {                   // 0x10 bytes
    s32 from, target;                   // 0x00: entity slots, from may be -1
    CMeshKeyFrameAnimation *model;      // 0x08
    s32 slot;                           // 0x0c: the mesh, -1 free
};
struct HudPower {                       // a power's button: 0x2c bytes
    HudPower() : x0(0), x1(0), y0(0), y1(0) {}
    s32 id;
    s32 charge;                         // 0x04
    s32 wait;                           // 0x08: a super weapon's whole charging time
    s32 title;                          // 0x0c
    s32 tooltip_ms;                     // 0x10
    s32 tooltip_type, tooltip_faction;  // 0x14
    s32 x0, x1, y0, y1;                 // 0x1c
};
struct TickerEntry { s32 pad_0[2]; s32 age; s32 animation; s32 pad_10; };
struct EventRing;
void cFastCQueue_tHUDText_Release(EventRing *ring) throw();
void InitMessageRing(EventRing *ring, s32 size);
struct EventRing {                      // the on-screen messages
    EventRing(s32 size) { InitMessageRing(this, size); }
    ~EventRing() { cFastCQueue_tHUDText_Release(this); }
    u8 *data;
    s32 v04, v08, v0c, v10;
};
class cHUDData {                        // 0x1a58 bytes; g_SelectionManager
public:
    cHUDData();
    virtual ~cHUDData();
    s32 count;                          // 0x04: selected
    s32 on_screen_count;                // 0x08
    s32 pad_c;
    s32 pickable_count;                 // 0x10
    union { u8 pad_14[0x20 - 0x14]; u32 owner_flags[3]; };      // 0x14
    union { struct { s32 v20, v24; u8 pad_28[4]; }; u32 old_owner_flags[3]; };
    bool fog;                           // 0x2c
    s32 countdown;                      // 0x30
    CEntity *units[(0x134 - 0x34) / 4]; // 0x34: the selected ones
    CEntity *on_screen[256];            // 0x134
    u8 pad_534[0x1134 - 0x534];
    HudPower super_weapon_slots[3];     // 0x1134
    HudPower powers[5];                 // 0x11b8
    HudBeam beams[48];                  // 0x1294
    AttachedMesh attached_meshes[8];    // 0x1954
    RadarPing radar_pings[4];           // 0x19d4
    s32 saved_1a24[4];                  // each super weapon's charging time, ms
    u32 powers_shown;                   // 0x1a34: one bit for each of powers
    PVector3 camera_offset;             // 0x1a38
    EventRing event_ring;               // 0x1a44
};
#endif
