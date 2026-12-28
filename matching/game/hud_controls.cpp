// The in-game controls (cHUDItem.c and the classes on top of it). One file, as the calls between the classes show;
// in the order of the original addresses.
#define HUD_INLINE_DTORS
#define HUD_LIST_DTORS
#include "sprites.h"
#include "game.h"

#define ABS(a) ((a) < 0 ? -(a) : (a))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

struct P3D;
class cHUD {                            // what the controls use of it; the whole class is in hud_main.h
public:
    virtual ~cHUD();
    u8 pad_4[0x2c - 4];
    struct TextStr *number;             // 0x2c: the pattern numbers are written with
    CAutoVec<cHUDItem *> message_list;  // 0x30
    cHUDItem *bubble;                   // 0x44: the frame of a speech bubble
    cHUDItem *tooltips[3];              // 0x48: the frames of a tooltip
    u8 pad_54[0x27c - 0x54];
    s32 structures_open;                // 0x27c
    u8 pad_280[0x298 - 0x280];
    s32 previous_state;                 // 0x298
};
extern cHUD *g_Hud;
struct Objective {                      // 0x30 bytes
    s32 id;
    s32 lines;                          // 0x04
    s32 kind;
    s32 text;                           // 0x0c
    s32 pad_10;
    s32 state;                          // 0x14
    s32 pad_18[6];
};
extern Objective g_Objectives[];
extern s32 g_ObjectiveCount;
void TextStr_Release(struct TextStr *text);
struct TextStr {
    TextStr(const char *from);
    TextStr(s32 number);
    ~TextStr() { TextStr_Release(this); }
    void *rep;
};
class CTextManager { public: static TextStr *getString(s32 id, TextStr *to); };
extern CTextManager *g_TextManager;
struct GraphicsOwner { u8 pad_0[0x40]; SDKGraphics *batch; };
struct App { u8 pad_0[0x10]; GraphicsOwner *data; };
extern App *g_App;
#define BATCH (g_App->data->batch)
struct GarrisonSlots {                  // an entity of kind 11 and those inside it
    u8 pad_0[8];
    s8 kind;                            // 0x08
    u8 pad_9[0x180 - 9];
    s16 places;                         // 0x180
    u8 pad_182[0x190 - 0x182];
    s32 slots[71];                      // 0x190
    s32 count;                          // 0x2ac
};
class CKeyController;
struct TouchState {
    u8 pad_0[0x18];
    s32 pad_18[2];                      // 0x18
    FingerPoint down;                         // 0x20
    u8 pad_28[0x44 - 0x28];
    FingerPoint now;                          // 0x44
    u8 pad_4c[0x54 - 0x4c];
    s32 v54, v58, pad_5c, v60, v64;
};
TouchState *CKeyController_GetInstance();
bool isIPad();
void HUD_DispatchAction(cHUD *hud, cHUDItem *item, s32 action, s32 arg);
bool cHUD_RadarActive(cHUD *hud);
void cHUD_SetState(cHUD *hud, s32 state);
s32 cHUD_AddSlowItem(cHUD *hud, cHUDItem *item);
cHUDItem *cHUD_CreateButtonHUDItem(cSprite *sprite, s32 frame, s32 alt_frame, s32 x, s32 y);
void cHUD_RenderMovieStripes(cHUD *hud, GLES *gl, SDKGraphics *batch);
void HUD_EndPlacementMode(cHUD *hud);
s32 CTextManager_DrawWrappedText(CTextManager *manager, s32 id, s32 x, s32 y, s32 width, s32 height, s32 flags);
void CTextManager_DrawText(CTextManager *manager, TextStr *text, s32 x, s32 y, s32 flags);
void CTextManager_DrawText(CTextManager *manager, s32 id, s32 x, s32 y, s32 flags);
void CTextManager_SetCurrentFont(CTextManager *manager, u32 style);
s32 SDKUtils_getCurrentLanguage();
s32 SDKUtils_getLineSize();
s16 *SDKUtils_wrapString(TextStr *text, s16 *lines, s32 width, u16 mark);
void DrawText(TextStr *text, s16 *lines, s32 from, s32 count, s32 x, s32 y, s32 flags);
TextStr *SDKString_replaceFirst(TextStr *text, s32 number);
TextStr *SDKString_concat(TextStr *a, TextStr *b);
TextStr *SDKString_concat(TextStr *a, const char *b);
TextStr *SDKString_replaceFirst(TextStr *text, TextStr *a);
extern "C" char *PItoa(char *to, s32 value, char fill, s32 width);
void Sprite_DrawMinimapPicture(cSprite *sprite, s32 frame, s32 x, s32 y, s32 a, s32 b);
s32 XSprite_GetFrameModule(cSprite *sprite, s32 frame, s32 n);    // cSprite::GetFrameModule, seen here with a wide result
void RenderLine(GLES *gl, const PVector3 *from, const PVector3 *to, s32 r, s32 g, s32 b, s32 a);
void SDKGraphics_ReInitGL(SDKGraphics *batch);
s32 GetUnitBuildDegrees(s32 job);
s32 GetProductionClockDegrees(s32 job);
void ProductionComplete(s32 job);
void RefundBuilding(s32 job, bool finished);
void *NetPacker_EncapsulatePacketCancelBuild(s32 job);
s32 Utils_GetBuildingName(s32 type, s32 faction);
s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 group);
void PlayEvaEvent(s32 event, s32 priority);
void *PMemCopy(void *to, const void *from, u32 size);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
extern HudRect g_FrameBounds;
extern cSprite **g_SpriteTable;
extern bool g_CinematicSkipFast;
extern s32 g_PlayerFaction, g_ScreenWidth, g_ScreenHeight;
extern s32 g_HudListRowPitch, g_HudListSnapHeight, g_Hud_4e1870, g_Hud_4e1874, g_Hud_4e1878, g_Hud_4e187c;
extern s32 g_Hud_4e1880, g_Hud_4e1884, g_Hud_4e1888, g_Hud_4e188c, g_Hud_4e1890, g_Hud_4e1894, g_Hud_4e1898;
extern s32 g_Hud_4e189c, g_Hud_4e18a0, g_Hud_4e18a4, g_Hud_4e18a8, g_Hud_4e18ac, g_Hud_4e18b0, g_Hud_4e18b4;
extern s32 g_Hud_4e18b8, g_Hud_4e18bc, g_Hud_4e18c0, g_Hud_4e18c4, g_Hud_4e18c8, g_Hud_4e18cc, g_Hud_4e18d0;
extern s32 g_Hud_4e18d4, g_Hud_4e18d8, g_Hud_4e18dc, g_Hud_4e18e0, g_Hud_4e18e4, g_Hud_4e18e8, g_Hud_4e18ec;
extern s32 g_Hud_4e18f0, g_Hud_4e18f4, g_Hud_4e18f8, g_Hud_4e18fc, g_Hud_4e1900, g_Hud_4e1904, g_Hud_4e19ac;
extern s32 g_Hud_4e19b0, g_Hud_4e19b4, g_Hud_4e19b8, g_Hud_4e19bc, g_Hud_4e19c0, g_Hud_4e19c4, g_Hud_4e19c8;
extern s32 g_Hud_4e19cc, g_Hud_4e1a14, g_Hud_4e1a38, g_Hud_4e1a48, g_Hud_4e1a58, g_Hud_4e1a5c, g_Hud_4e1a60;
extern s32 g_Hud_4e1a64, g_Hud_4e1a68, g_Hud_4e1a6c, g_Hud_4e1a70, g_Hud_4e1a74, g_Hud_4e1a78, g_Hud_4e1a7c;
extern s32 g_Hud_4e1a80, g_Hud_4e1a84, g_Hud_4e1a88, g_Hud_4e1a94, g_Hud_4e1a98, g_Hud_4e1a9c, g_Hud_4e1aa0;
extern s32 g_Hud_4e1aa4, g_Hud_4e1aa8, g_Hud_4e1aac, g_Hud_4e1ab0, g_Hud_4e1ab4, g_Hud_4e1ab8, g_Hud_4e1abc;
extern s32 g_Hud_f7134, g_Hud_f71a0, g_Hud_f71b8, g_Hud_f7234, g_Hud_f7240, g_MinimapViewportX;

// The veil behind a message and the bars above and below it, by the step of the opening animation.
static const fixed s_text_veil[] = { 0x8000, 0x6666, 0x4ccc, 0x3333, 0x1999 };
static const fixed s_open_veil[] = { 0xcccc, 0xb333, 0x9999, 0x8000, 0x8000 };
static const s32 s_top_bar[] = { 10, 50, 100, 140, 160 };
static const s32 s_bottom_bar[] = { 10, 50, 100, 140, 160 };

#ifndef V
#define V 0
#endif
static inline __attribute__((always_inline)) bool Inside(const HudRect &r, s32 x, s32 y)
{
    if (x < r.x0 || x > r.x1 || y < r.y0 || y > r.y1)
        return false;
    return true;
}

cHUDItem::cHUDItem()
{
    list_index = -1;
    sprite = 0;
    x = 0;
    y = 0;
    frame = 0;
    flags = 0;
    category = -1;
    text_height = 0;
}

void cHUDItem::MoveTo(s32 to_x, s32 to_y)
{
    x = to_x;
    y = to_y;
}

void cHUDGauge::SetParam(s32 which, s32 value)
{
    switch (which) {
    case 1:
        v24 = value;
        break;
    case 2:
        v28 = value;
        break;
    }
}

cHUDButton::cHUDButton()
{
    touch.x0 = 0;
    touch.x1 = 0;
    touch.y0 = 0;
    touch.y1 = 0;
    repeats = 0;
    alt_frame = 0;
    v3c = -1;
    prereq_mask = 0;
    state = 0;
    production_slot = -1;
    bubble = -1;
    bubble_step = 0;
    tooltip_title_id = -1;
    tooltip_ms = -1;
    tooltip_text_id = 0;
    tooltip_shape = 0;
    name_text_id = -1;
    action = -1;
    action_arg = -1;
    alt_action = -1;
    alt_action_arg = -1;
    state_anim = -1;
    state_anim_alt = -1;
    anim_step = 0;
    linked_building = 0;
}

void cHUDButton::SetInputRect(s32 x, s32 y, s32 w, s32 h)
{
    touch.Set(x, y, w, h);
}

void cHUDButton::SetClosedInputRect(s32 x, s32 y, s32 w, s32 h)
{
    alt_touch.Set(x, y, w, h);
}

bool cHUDAnimButton::CheckTap(s32 x, s32 y)
{
    const HudRect *r = state != 1 ? &touch : &alt_touch;
    return Inside(*r, x, y);
}

// Opens the panel, and the one that was closed for it.
void cHUDButton::Open()
{
    cHUDAnimButton *me = (cHUDAnimButton *)this;
    if (GetState()) {
        SetState(2);
        SetPendingState(0);
    }
    if (me->linked_widget && me->linked_state != 1)
        me->linked_widget->Open();
}

// Closes the panel; if another has to close first, this one waits for it in state 4.
void cHUDButton::Close()
{
    cHUDAnimButton *me = (cHUDAnimButton *)this;
    if (me->linked_widget) {
        me->linked_state = me->linked_widget->GetState();
        if (me->linked_widget && me->linked_state != 1) {
            me->linked_widget->Close();
            SetState(4);
            return;
        }
    }
    SetState(3);
    SetPendingState(1);
}

void cHUDList::Update(s32 ms)
{
    scroll += scroll_speed;
    if (scroll_speed)
        scroll_speed /= 2;
}

void cHUDList::SetClip(s32 x, s32 y, s32 w, s32 h)
{
    clip.Set(x, y, w, h);
}

void cHUDList::DoScroll(s32 by)
{
    scroll_speed += by;
    scrolled = true;
}

__attribute__((noinline)) cHUDItem::~cHUDItem()
{
}

// The minimap: the camera jumps to the touched point.
bool cHUDTouchSurface::DoDrag(FingerPoint at)
{
    fixed view_width, view_height;
    HudRect map;
    map.Set(g_Hud_f7134, g_MinimapViewportX, g_Hud_f71b8, g_Hud_f71a0);
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    fixed x0 = IntToFix(terrain->play_x0);
    fixed z0 = IntToFix(terrain->play_z0);
    fixed width = IntToFix(terrain->play_x1) - x0;
    fixed height = IntToFix(terrain->play_z1) - z0;
    fixed larger = height >= width ? height : width;
    fixed part_x = FixDiv(width, larger);
    view_width = IntToFix(g_Hud_f71b8);
    fixed map_width = FixMul(view_width, part_x);
    fixed part_z = FixDiv(height, larger);
    view_height = IntToFix(g_Hud_f71a0);
    fixed map_height = FixMul(view_height, part_z);
    if (at.x < map.x0)
        at.x = map.x0;
    fixed at_x = IntToFix(at.x - g_Hud_f7134);
    fixed at_y = IntToFix((map.y1 <= at.y ? map.y1 : at.y) - g_MinimapViewportX);
    CSceneManager::GetInstance()->camera->DoJump(
        x0 + FixMul(FixDiv(at_x - (view_width - map_width) / 2, map_width), width),
        z0 + FixMul(FixDiv(at_y - (view_height - map_height) / 2, map_height), height));
    return true;
}

bool cHUDTouchSurface::OnMinimap(s32 x, s32 y)
{
    if (cHUD_RadarActive(g_Hud) && g_Hud_f7134 <= x && g_MinimapViewportX + g_Hud_f71a0 >= y)
        return true;
    return false;
}

bool cHUDTouchSurface::OnTap(s32 x, s32 y, bool only_test)
{
    if (OnMinimap(x, y)) {
        FingerPoint at;
        at.x = x;
        at.y = y;
        DoDrag(at);
        return true;
    }
    return false;
}

// The title, the text and, when the text is higher than its box, the scroll bar.
void cHudMsg::DrawText(GLES *gl, SDKGraphics *batch)
{
    s32 ends;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 0x40);
    CTextManager_DrawText(g_TextManager, title_id, g_Hud_4e1a98, g_Hud_4e1a9c, 18);
    s32 left = g_Hud_4e1a80;
    s32 top = g_Hud_4e1a84;
    s32 width = g_Hud_4e1ab8;
    s32 height = g_Hud_4e1abc;
    if (portrait != -1) {
        if (portrait_side == 0) {
            left = g_Hud_4e1a78;
            top = g_Hud_4e1a7c;
        } else {
            left = g_Hud_4e1a88;
            top = g_Hud_4e1a94;
        }
        width = g_Hud_4e1ab4;
    }
    batch->setClip(0, 0, g_ScreenWidth, g_ScreenHeight);
    batch->setClip(left, top, width, height);
    CTextManager_SetCurrentFont(g_TextManager, 4);
    s32 tall = CTextManager_DrawWrappedText(g_TextManager, text_id, left, top + scroll, width, height, 0);
    batch->setClip(0, 0, g_ScreenWidth, g_ScreenHeight);
    if (tall > g_Hud_4e1abc) {
        scroll_range = tall - height;
        ends = g_Hud_4e1aa8 * 2;
        bar_height = ends + g_Hud_4e1aac * 3 + g_Hud_4e1ab0;
        knob_y = top - scroll * bar_height / scroll_range;
        g_SpriteTable[18]->DrawFrame(0, g_Hud_4e1aa0, top, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8 + g_Hud_4e1aac, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8 + g_Hud_4e1aac * 2, 0);
        g_SpriteTable[18]->DrawFrame(0, g_Hud_4e1aa0, top + ends + g_Hud_4e1aac * 3, 2);
        g_SpriteTable[18]->DrawFrame(1, g_Hud_4e1aa0, knob_y, 0);
    }
    batch->forced_mode = style;
}

// The list of objectives, each with a box that is empty, ticked or crossed.
void cHudMsg::WriteObjectiveMessage(GLES *gl, SDKGraphics *)
{
    SDKGraphics *batch = BATCH;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 4);
    s32 visible;
    if (isIPad()) {
        if (SDKUtils_getCurrentLanguage() == 5)
            visible = 5;
        else
            visible = 6;
    } else {
        if (SDKUtils_getCurrentLanguage() == 5)
            visible = 6;
        else
            visible = 7;
    }
    s32 line_height = SDKUtils_getLineSize();
    s32 top = g_Hud_4e1a84;
    s32 height = g_Hud_4e1aa4;
    lines = 0;
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        if (g_Objectives[i].text != -1) {
            TextStr *text = CTextManager::getString(g_Objectives[i].text, 0);
            s16 wrapped[256];
            if (text) {
                SDKUtils_wrapString(text, wrapped, g_Hud_4e1ab8, '|');
                delete text;
            }
            lines += wrapped[0];
            lines++;
        }
    }
    if (g_ObjectiveCount)
        lines--;
    s32 y = visible < lines ? top + scroll : top;
    s32 indent, box_offset;
    if (isIPad()) {
        indent = 50;
        box_offset = 10;
    } else {
        indent = 25;
        box_offset = 5;
    }
    batch->setClip(0, top, g_ScreenWidth, height + 10 - line_height);
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        if (g_Objectives[i].text != -1 && g_Objectives[i].lines > 0) {
            switch (g_Objectives[i].state) {
            case 0:
            case 1:
                g_SpriteTable[26 + g_PlayerFaction]->DrawFrame(30, g_Hud_4e1a80 - box_offset, y, 0);
                break;
            case 2:
                g_SpriteTable[26 + g_PlayerFaction]->DrawFrame(32, g_Hud_4e1a80 - box_offset, y, 0);
                break;
            case 3:
                g_SpriteTable[26 + g_PlayerFaction]->DrawFrame(31, g_Hud_4e1a80 - box_offset, y, 0);
                break;
            }
            y += line_height + CTextManager_DrawWrappedText(g_TextManager, g_Objectives[i].text, indent + g_Hud_4e1a80, y + 7,
                                                 g_Hud_4e1ab8, height, 1);
            if (SDKUtils_getCurrentLanguage() == 5)
                y += 10;
        }
    }
    batch->flush();
    batch->setClip(0, 0, g_ScreenWidth, g_ScreenHeight);
    CTextManager_SetCurrentFont(g_TextManager, 0x40);
    CTextManager_DrawText(g_TextManager, title_id, g_Hud_4e1a98, g_Hud_4e1a9c, 18);
    if (visible < lines) {
        scroll_range = (lines - visible) * line_height;
        bar_height = g_Hud_4e1ab0 + 23 + (g_Hud_4e1aa8 * 2 + g_Hud_4e1aac * 3);
        knob_y = top - scroll * bar_height / scroll_range;
        s32 ends = g_Hud_4e1aa8 * 2;
        g_SpriteTable[18]->DrawFrame(0, g_Hud_4e1aa0, top, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8 + g_Hud_4e1aac, 0);
        g_SpriteTable[18]->DrawFrame(79, g_Hud_4e1aa0, top + g_Hud_4e1aa8 + g_Hud_4e1aac * 2, 0);
        g_SpriteTable[18]->DrawFrame(0, g_Hud_4e1aa0, top + ends + g_Hud_4e1aac * 3, 2);
        g_SpriteTable[18]->DrawFrame(1, g_Hud_4e1aa0, knob_y, 0);
    }
    batch->forced_mode = style;
}

void cHudMsg::DrawBody(GLES *gl, SDKGraphics *batch)
{
    switch (kind) {
    case 0:
    case 4:
    case 5:
    case 6:
        DrawText(gl, batch);
        break;
    case 1:
        WriteObjectiveMessage(gl, batch);
        break;
    }
}

s32 cHUDAnimButton::GetCAnimLn()
{
    if (close_anim < 0)
        return 0;
    return XSprite_GetAnimLength(sprite, close_anim);
}

s32 cHUDAnimButton::GetOAnimLn()
{
    if (open_anim < 0)
        return 0;
    return XSprite_GetAnimLength(sprite, open_anim);
}

// The window of a message that is fully open. On the first step it also adds the button that closes it.
void cHudMsg::DrawGenericGraphics(GLES *gl, SDKGraphics *batch)
{
    if (step == 0) {
        cSprite *buttons = 0;
        switch (g_PlayerFaction) {
        case 0:
            buttons = g_SpriteTable[26];
            break;
        case 1:
            buttons = g_SpriteTable[27];
            break;
        case 2:
            buttons = g_SpriteTable[28];
            break;
        }
        if (!g_CinematicSkipFast) {
            s32 index = cHUD_AddSlowItem(g_Hud, cHUD_CreateButtonHUDItem(buttons, 29, 29, 0, 0));
            g_Hud->message_list[index]->SetInputable(12, -1, -1, -1);
        } else {
            cHUD_SetState(g_Hud, g_Hud->previous_state);
        }
        step++;
    }
    switch (g_Hud->previous_state) {
    case 5:
    case 8:
        cHUD_RenderMovieStripes(g_Hud, gl, batch);
        break;
    }
    {
        PVector3 zero(0, 0, 0);
        RenderLine(gl, &zero, &zero, 0, 0xff, 0, 0x7f);
    }
    SDKGraphics_ReInitGL(batch);
    gl->glEnable(0xbe2);
    gl->glBlendFunc(0x302, 0x303);
    gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
    gl->glColor4x(0, 0, 0, s_text_veil[step]);
    gl->glAlphaFuncx(0x204, 0);
    batch->fillRect(0, 0, g_ScreenWidth, g_ScreenHeight, true);
    batch->flush();
    s32 count = XSprite_GetAnimLength(sprite, 4);
    sprite->DrawAnimFrame(6, 2, x, y, 0);
    sprite->DrawAnimFrame(4, count - 1, x, y, 0);
    if (portrait >= 0) {
        if (portrait_side == 0)
            Sprite_DrawMinimapPicture(portraits, portrait, g_Hud_4e1a58, g_Hud_4e1a5c, 0, 0);
        else
            Sprite_DrawMinimapPicture(portraits, portrait, g_Hud_4e1a60, g_Hud_4e1a64, 0, 0);
        if (portrait >= 0 && portrait < 6) {
            CTextManager_SetCurrentFont(g_TextManager, 8);
            if (portrait == 4) {
                batch->forced_mode = 15;
                batch->setColor(0xffff0000);
            }
            if (portrait_side == 0)
                CTextManager_DrawText(g_TextManager, portrait + 419, g_Hud_4e1a68, g_Hud_4e1a6c, 9);
            else
                CTextManager_DrawText(g_TextManager, portrait + 419, g_Hud_4e1a70, g_Hud_4e1a74, 12);
            if (portrait == 4)
                batch->forced_mode = 0;
        }
    }
}

void cHudMsg::DrawGraphics(GLES *gl, SDKGraphics *batch)
{
    switch (kind) {
    case 0:
    case 1:
    case 5:
    case 6:
        DrawGenericGraphics(gl, batch);
        break;
    }
}

void cHUDAnimButton::RenderAt(GLES *gl, s32 steps, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    XSprite_SetGraphics(BATCH);
    s32 length = 0;
    switch (state) {
    case 1:
        if (state_anim_alt >= 0 && flags & HUD_ANIMATED) {
            sprite->DrawAnimFrame(state_anim_alt, anim_step, dx + x, dy + y, 0);
            length = XSprite_GetAnimLength(sprite, state_anim_alt);
        } else {
            s32 shown = alt_frame;
            if (shown >= 0) {
                if (shown == 54) {      // a speech bubble; the taller one for more than one line
                    if (text_height > 21)
                        sprite->DrawFrame(93, dx + x, dy + y, 0);
                    else
                    {
                        s32 shift = isIPad() ? -17 : 0;
                        sprite->DrawFrame(shown, dx + x + shift, dy + y, 0);
                    }
                } else {
                    sprite->DrawFrame(shown, dx + x, dy + y, 0);
                }
            }
        }
        break;
    case 2:
        if (open_anim >= 0) {
            sprite->DrawAnimFrame(open_anim, anim_step, dx + x, dy + y, 0);
            length = XSprite_GetAnimLength(sprite, open_anim);
        }
        break;
    case 3:
        if (close_anim >= 0) {
            sprite->DrawAnimFrame(close_anim, anim_step, dx + x, dy + y, 0);
            length = XSprite_GetAnimLength(sprite, close_anim);
        }
        break;
    case 4:
        if (linked_widget->GetState() != 3 && linked_widget->GetState() != 4) {
            SetState(3);
            SetPendingState(1);
            if (close_anim >= 0)
                length = XSprite_GetAnimLength(sprite, close_anim);
        }
    default:
        if (state_anim >= 0 && flags & HUD_ANIMATED) {
            sprite->DrawAnimFrame(state_anim, anim_step, dx + x, dy + y, 0);
            length = XSprite_GetAnimLength(sprite, state_anim);
        } else if (frame >= 0) {
            if (flags & HUD_DISABLED) {
                sprite->DrawFrame(frame + 1, dx + x, dy + y, 0);
            } else if (frame == 59) {   // a speech bubble that points the other way, by the height of its text
                if (text_height > 33)
                    sprite->DrawFrame(frame + 33, dx + x, dy + y, 0);
                else if (text_height > 21)
                    sprite->DrawFrame(91, dx + x, dy + y, 0);
                else
                    sprite->DrawFrame(frame, dx + x, dy + y, 0);
            } else {
                sprite->DrawFrame(frame, dx + x, dy + y, 0);
            }
        }
        break;
    }
    anim_step += steps;
    if (length <= anim_step) {
        anim_step = 0;
        SetAnimated(false);
        if (pending_state >= 0) {
            SetState(pending_state);
            pending_state = -1;
        }
    }
    if (flags & HUD_TOOLTIP)
        RenderToolTip(gl, dx + touch.x0, dy + touch.y0, tooltip_title_id, tooltip_shape, tooltip_text_id);
}

// The picture that follows the finger while a building is dragged onto the map.
void cHUDButton::RenderLitFrameAt(GLES *gl, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    XSprite_SetGraphics(BATCH);
    if (alt_frame >= 0)
        sprite->DrawFrame(alt_frame, dx + x, dy + y, 0);
}

void cHUDPosGauge::RenderAt(GLES *gl, s32 steps, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    XSprite_SetGraphics(BATCH);
    sprite->DrawFrame(frame, dx + x, (s32)((float)v2c * (float)v28 / (float)v24) + dy + y, 0);
}

void cHUDGauge::RenderAt(GLES *gl, s32 steps, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    s32 count = XSprite_GetAnimLength(sprite, frame);
    XSprite_SetGraphics(BATCH);
    sprite->DrawAnimFrame(frame, (s32)((float)count * (float)v28 / (float)v24), dx + x, dy + y, 0);
}

void cHUDItem::RenderAt(GLES *gl, s32 steps, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    XSprite_SetGraphics(BATCH);
    sprite->DrawFrame(frame, dx + x, dy + y, 0);
}

void cHUDButton::LoadButtonFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    PMemCopy(&repeats, buffer, 4);
    PMemCopy(&state, buffer + 4, 4);
    PMemCopy(&production_slot, buffer + 8, 4);
}

s32 cHUDContainer::AddItem(cHUDItem *child)
{
    if (!child)
        return -1;
    return children.Push(child);
}

u16 cHUDButton::SaveButtonToFile(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *to = buffer;
    to = (u8 *)PMemCopy(to, &repeats, 4);
    to = (u8 *)PMemCopy(to, &state, 4);
    to = (u8 *)PMemCopy(to, &production_slot, 4);
    s32 size = to - buffer;
    s32 stored = size;
    stream->Write(&stored, 4);
    crc = Crc16_Update(&stored, 4, crc);
    stream->Write(buffer, size);
    return Crc16_Update(buffer, size, crc);
}

void cHUDButton::SetInputable(s32 action, s32 arg, s32 alt_action, s32 alt_arg)
{
    this->action = action;
    action_arg = arg;
    this->alt_action = alt_action;
    alt_action_arg = alt_arg;
    if (frame >= 0)
        touch = sprite->RectFrame(frame, x, y, 0);
}

s32 cHUDList::AddItem(cHUDItem *item)
{
    if (!item)
        return -1;
    return items.Push(item);
}

void cHUDAnimButton::SetInputable(s32 action, s32 arg, s32 alt_action, s32 alt_arg)
{
    cHUDButton::SetInputable(action, arg, alt_action, alt_arg);
    alt_touch = touch;
}

void cHUDAnimButton::DoAction()
{
    switch (state) {
    case 1:
        if (alt_action < 0)
            Open();
        else
            HUD_DispatchAction(g_Hud, this, alt_action, alt_action_arg);
        break;
    case 2:
    case 3:
        break;
    default:
        if (action < 0)
            Close();
        else
            HUD_DispatchAction(g_Hud, this, action, action_arg);
        break;
    }
}

// A frame in one of six shapes beside the control, with a title and a text.
void cHUDButton::RenderToolTip(GLES *gl, s32 x, s32 y, s32 text, s32 shape, s32 title)
{
    if (text < 0)
        return;
    SDKGraphics *batch = BATCH;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 0x10);
    switch (shape) {
    case 0:
        g_Hud->tooltips[0]->SetState(0);
        g_Hud->tooltips[0]->RenderAt(gl, 0, x + g_Hud_4e1870, y + g_Hud_4e1874);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e1880, y + g_Hud_4e1884, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e1878, y + g_Hud_4e187c, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    case 1:
        g_Hud->tooltips[0]->SetState(1);
        g_Hud->tooltips[0]->RenderAt(gl, 0, x + g_Hud_4e1888, y + g_Hud_4e188c);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e1898, y + g_Hud_4e189c, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e1890, y + g_Hud_4e1894, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    case 2:
        g_Hud->tooltips[1]->SetState(0);
        g_Hud->tooltips[1]->RenderAt(gl, 0, x + g_Hud_4e18a0, y + g_Hud_4e18a4);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e18b0, y + g_Hud_4e18b4, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e18a8, y + g_Hud_4e18ac, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    case 3:
        g_Hud->tooltips[1]->SetState(1);
        g_Hud->tooltips[1]->RenderAt(gl, 0, x + g_Hud_4e18b8, y + g_Hud_4e18bc);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e18c8, y + g_Hud_4e18cc, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e18c0, y + g_Hud_4e18c4, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    case 4:
        g_Hud->tooltips[2]->SetState(0);
        g_Hud->tooltips[2]->RenderAt(gl, 0, x + g_Hud_4e18d0, y + g_Hud_4e18d4);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e18e0, y + g_Hud_4e18e4, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e18d8, y + g_Hud_4e18dc, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    case 5:
        g_Hud->tooltips[2]->SetState(1);
        g_Hud->tooltips[2]->RenderAt(gl, 0, x + g_Hud_4e18e8, y + g_Hud_4e18ec);
        CTextManager_DrawText(g_TextManager, title, x + g_Hud_4e18f8, y + g_Hud_4e18fc, 1);
        CTextManager_DrawWrappedText(g_TextManager, text, x + g_Hud_4e18f0, y + g_Hud_4e18f4, g_Hud_4e1900, g_Hud_4e1904, 1);
        break;
    }
    batch->forced_mode = style;
}

void cHUDButton::RenderAt(GLES *gl, s32 steps, s32 dx, s32 dy)
{
    if (flags & HUD_HIDDEN)
        return;
    XSprite_SetGraphics(BATCH);
    s32 length;
    if (state_anim >= 0 && flags & HUD_ANIMATED) {
        sprite->DrawAnimFrame(state_anim, anim_step, dx + x, dy + y, 0);
        length = XSprite_GetAnimLength(sprite, state_anim);
    } else if (state == 1) {
        if (alt_frame >= 0)
            Sprite_DrawMinimapPicture(sprite, alt_frame, dx + x, dy + y, 0, 0);
        length = 0;
    } else {
        length = 0;
        if (frame >= 0) {
            if (flags & HUD_DISABLED)
                Sprite_DrawMinimapPicture(sprite, frame + 1, dx + x, dy + y, 0, 0);
            else if (flags & HUD_SECOND_FRAME)
                Sprite_DrawMinimapPicture(sprite, frame + 2, dx + x, dy + y, 0, 0);
            else
                Sprite_DrawMinimapPicture(sprite, frame, dx + x, dy + y, 0, 0);
        }
    }

    if (production_slot >= 0 && v3c >= 0) {     // in production: a dark clock hand over the picture
        s32 degrees;
        if (flags & HUD_UNIT_ITEM)
            degrees = GetUnitBuildDegrees(production_slot);
        else
            degrees = GetProductionClockDegrees(production_slot);
        if (degrees < 0 || degrees > 360) {
            if (!(flags & HUD_UNIT_ITEM) && linked_building) {
                if (degrees > 0)
                    linked_building->BuildComplete(false);
                ProductionComplete(production_slot);
            }
            production_slot = -1;
        } else {
            if (linked_building && linked_building->GetLife() <= 0)
                DoAction();
            s32 module, top, left;
            module = XSprite_GetFrameModule(sprite, frame, 0);
            sprite->RectFrame(frame, 0, 0, 0);
            top = g_FrameBounds.y0;
            left = g_FrameBounds.x0;
            SDKGraphics *batch = BATCH;
            batch->forced_mode = 15;
            batch->color(0, 0, 0, 0xd0);
            sprite->DrawArcModule(module, left + x + dx, top + y + dy, 0, degrees);
            batch->forced_mode = 0;
        }
    }
    if (flags & HUD_BUBBLE)
        RenderMsg(gl, steps, touch.x0, y + g_Hud_4e19bc, touch.x0 + g_Hud_4e19c4 - g_Hud_f7240, y + g_Hud_4e19c0, false);
    if (flags & HUD_TOOLTIP)
        RenderToolTip(gl, dx + touch.x0, dy + touch.y0, tooltip_title_id, tooltip_shape, tooltip_text_id);
    anim_step += steps;
    if (length <= anim_step)
        anim_step = 0;
    RenderTitle(x, y - 7);
}

static inline bool InBox(s32 x, s32 y, s32 x0, s32 y0, s32 x1, s32 y1)
{
    return x > x0 && x < x1 && y > y0 && y < y1;
}

// Scrolls the text, by the finger's movement or, on the scroll bar, to the finger.
bool cHudMsg::DoDrag(FingerPoint by)
{
    TouchState *touch = CKeyController_GetInstance();
    FingerPoint down = touch->down;
    touch = CKeyController_GetInstance();
    FingerPoint now = touch->now;
    s32 width, left, top;
    if (portrait != -1) {
        left = g_Hud_4e1a78;
        top = g_Hud_4e1a7c;
        width = g_Hud_4e1ab4;
    } else {
        left = g_Hud_4e1a80;
        top = g_Hud_4e1a84;
        width = g_Hud_4e1ab8;
    }
    s32 height = kind == 1 ? g_Hud_4e1aa4 : g_Hud_4e1abc;
    s32 on_bar;
    if (g_Hud_4e1aa0 - 25 < now.x && g_Hud_4e1aa0 + 25 > now.x && g_Hud_4e1a84 < now.y
        && g_Hud_4e1aa8 * 2 + g_Hud_4e1aac * 3 + g_Hud_4e1a84 > now.y) {
        on_bar = 1;
    } else {
        if (left >= down.x)
            return false;
        if (left + width <= down.x)
            return false;
        if (top >= down.y)
            return false;
        if (height + top <= down.y)
            return false;
        on_bar = 0;
    }
    switch (kind) {
    case 0:
    case 1:
    case 5:
    case 6: {
        SDKGraphics *batch = BATCH;
        s32 style = batch->forced_mode;
        CTextManager_SetCurrentFont(g_TextManager, 4);
        s32 tall;
        if (kind == 1) {
            tall = (lines + 1) * SDKUtils_getLineSize();
        } else {
            TextStr *text = CTextManager::getString(text_id, 0);
            s16 wrapped[32];
            SDKUtils_wrapString(text, wrapped, width, '|');
            tall = wrapped[0] * SDKUtils_getLineSize();
            delete text;
        }
        if (on_bar == 1) {
            if (bar_height > 0)
                scroll = (31 - now.y + top) * scroll_range / bar_height;
        } else {
            scroll += by.y;
        }
        if (scroll > 0 || (scroll < 0 && tall < height))
            scroll = 0;
        if (scroll < height - tall && tall > height)
            scroll = height - tall;
        batch->forced_mode = style;
        break;
    }
    }
    return false;
}

// The name under a build button, twice so that it has a shadow; a name of two lines starts 20 pixels higher.
void cHUDButton::RenderTitle(s32 x, s32 y)
{
    if (name_text_id < 0)
        return;
    SDKGraphics *batch = BATCH;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 0x10);
    TextStr *text = CTextManager::getString(name_text_id, 0);
    s16 lines[64];
    SDKUtils_wrapString(text, lines, g_Hud_f7234, '|');
    delete text;
    s32 up = lines[0] >= 2 ? -20 : 0;
    caption_height = CTextManager_DrawWrappedText(g_TextManager, name_text_id, x + 1, y + 1 + up, g_Hud_f7234, 100, 10);
    caption_height = CTextManager_DrawWrappedText(g_TextManager, name_text_id, x, up + y, g_Hud_f7234, 100, 10) + up;
    batch->forced_mode = style;
}

void cHUDButton::RenderTextVal(s32 x, s32 y)
{
    SDKGraphics *batch = BATCH;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 0x10);
    if (cost > 0) {
        TextStr *price = SDKString_replaceFirst(g_Hud->number, cost);
        CTextManager_DrawText(g_TextManager, price, x, y + caption_height, 10);
        delete price;
    }
    batch->forced_mode = style;
}

void cHUDContainer::Update(s32 ms)
{
    s32 count = children.getLength();
    for (s32 i = 0; i < count; i++)
        children[i]->Update(ms);
}

// Why something cannot be built, or how many units are inside a garrison and how healthy they are.
void cHUDButton::RenderMsg(GLES *gl, s32 steps, s32 x, s32 y, s32 text_x, s32 text_y, bool in_list)
{
    if (bubble < 0)
        return;
    SDKGraphics *batch = BATCH;
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 0x10);
    s32 opening;
    if (in_list) {
        opening = g_Hud->bubble->GetOAnimLn();
        if (opening > bubble_step) {
            g_Hud->bubble->SetState(2);
            g_Hud->bubble->SetAnimStep(bubble_step);
        } else {
            g_Hud->bubble->SetState(0);
        }
    } else {
        opening = g_Hud->bubble->GetCAnimLn();
        if (opening > bubble_step) {
            g_Hud->bubble->SetState(3);
            g_Hud->bubble->SetAnimStep(bubble_step);
        } else {
            g_Hud->bubble->SetState(1);
        }
    }

    TextStr *text = 0;
    if (opening <= bubble_step) {
        switch (bubble) {
        case 0:
            text = CTextManager::getString(39, 0);
            break;
        case 9:
            text = CTextManager::getString(522, 0);
            break;
        case 1: {                       // needs another building first
            s32 mask = prereq_mask;
            if (mask > 0) {
                s32 first = 0, type = 0, second = 0;
                for (; mask > 0; type++) {
                    if (mask & 1) {
                        if (first)
                            second = type;
                        else
                            first = type;
                    }
                    if (first && second)
                        break;
                    mask >>= 1;
                }
                TextStr *name;
                if (EntityCount_Get(6, first, 0, 0))
                    name = CTextManager::getString(Utils_GetBuildingName(second, g_PlayerFaction), 0);
                else
                    name = CTextManager::getString(Utils_GetBuildingName(first, g_PlayerFaction), 0);
                TextStr *pattern = CTextManager::getString(40, 0);
                text = SDKString_replaceFirst(pattern, name);
                delete pattern;
                delete name;
            }
            break;
        }
        case 2:
            text = CTextManager::getString(cost + 8, 0);
            break;
        case 8:
            text = CTextManager::getString(cost, 0);
            break;
        case 5: {
            TextStr *words = CTextManager::getString(166, 0);
            switch (cost) {
            case -1: {
                TextStr *value = CTextManager::getString(167, 0);
                text = SDKString_concat(words, value);
                delete value;
                break;
            }
            case 0: {
                TextStr *value = CTextManager::getString(168, 0);
                text = SDKString_concat(words, value);
                delete value;
                break;
            }
            default: {
                char digits[20];
                PItoa(digits, cost, 0, 0);
                text = SDKString_concat(words, digits);
                break;
            }
            }
            delete words;
            break;
        }
        case 6: {
            TextStr *words = CTextManager::getString(9, 0);
            TextStr *line = SDKString_concat(words, "|");
            delete words;
            TextStr *more = CTextManager::getString(169, 0);
            TextStr *both = SDKString_concat(line, more);
            delete more;
            delete line;
            if (cost == -1) {
                TextStr *value = CTextManager::getString(167, 0);
                text = SDKString_concat(both, value);
                delete value;
            } else {
                char digits[20];
                PItoa(digits, cost, 0, 0);
                text = SDKString_concat(both, digits);
            }
            delete both;
            break;
        }
        case 3:
            text = CTextManager::getString(41, 0);
            break;
        case 4:
            text = CTextManager::getString(42, 0);
            break;
        }
    }
    s16 lines[8];
    if (text) {
        SDKUtils_wrapString(text, lines, g_Hud_4e1a38, '|');
        s32 tall = lines[0] * SDKUtils_getLineSize();
        g_Hud->bubble->text_height = tall;
        if (!in_list && ((cHUDButton *)g_Hud->bubble)->alt_frame == 54 && g_Hud->bubble->text_height > 22) {
            SDKUtils_wrapString(text, lines, g_Hud_4e1a48, '|');
            SDKUtils_getLineSize();
        }
    } else {
        g_Hud->bubble->text_height = 0;
    }
    g_Hud->bubble->RenderAt(gl, 0, x, y);

    if (opening <= bubble_step) {
        if (bubble == 7) {              // one figure per place in the garrison, filled from below by health
            GarrisonSlots *garrison = (GarrisonSlots *)linked_building;
            if (garrison && garrison->kind == 11) {
                if (isIPad())
                    batch->forced_mode = style;
                for (s32 i = 0; i < garrison->places; i++)
                    sprite->DrawFrame(76, (s32)((float)g_Hud_4e1a14 * ((float)i + (float)garrison->places * -0.5f)) + text_x,
                                      text_y, 0);
                if (isIPad())
                    style = batch->forced_mode;
                for (s32 i = 0; i < garrison->count; i++) {
                    CEntity *unit = Level_GetEntity(garrison->slots[i]);
                    if (unit) {
                        fixed part = FixDiv(IntToFix(unit->GetLife()),
                                            IntToFix(unit->GetInitialLife()));
                        if (part > 0x10000)
                            part = 0x10000;
                        s16 top, height;
                        height = sprite->module_h[79];
                        top = sprite->module_y[79];
                        fixed cut = IntToFix(height) - FixMul(part, IntToFix(height));
                        sprite->module_h[79] = height - FixToInt(cut);
                        sprite->module_y[79] += FixToInt(cut);
                        sprite->DrawFrame(77, (s32)((float)g_Hud_4e1a14 * ((float)i + (float)garrison->places * -0.5f))
                                                  + text_x, text_y + FixToInt(cut), 0);
                        sprite->module_h[79] = height;
                        sprite->module_y[79] = top;
                    }
                }
            }
        } else if (text) {
            if (in_list) {
                DrawText(text, lines, 1, lines[0], text_x + 5, y + 1, 18);
                DrawText(text, lines, 1, lines[0], text_x + 4, y, 18);
            } else {
                DrawText(text, lines, 1, lines[0], text_x + 15, y + 1, 18);
                DrawText(text, lines, 1, lines[0], text_x + 14, y, 18);
            }
        }
    }
    delete text;
    bubble_step += steps;
    if (bubble_step > 45) {             // a garrison's stays, the others go
        if (bubble == 7) {
            bubble_step = 45;
        } else {
            bubble = -1;
            flags &= ~HUD_BUBBLE;
        }
    }
    batch->forced_mode = style;
}

// A message opens in three stages: the bars and the window (0), the portrait and the name (1), the text (2).
void cHudMsg::Render(GLES *gl, s32 steps)
{
    SDKGraphics *batch = BATCH;
    {
        PVector3 zero(0, 0, 0);
        RenderLine(gl, &zero, &zero, 0, 0xff, 0, 0x7f);
    }
    SDKGraphics_ReInitGL(batch);
    XSprite_SetGraphics(batch);
    XSprite_SetGraphics(batch);
    s32 style = batch->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, 1);
    s32 count = 0;
    switch (stage) {
    case 0: {
        switch (g_Hud->previous_state) {
        case 5:
        case 8:
            cHUD_RenderMovieStripes(g_Hud, gl, batch);
            break;
        }
        gl->glEnable(0xbe2);
        gl->glBlendFunc(0x302, 0x303);
        gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
        gl->glColor4x(0, 0, 0, s_open_veil[step]);
        gl->glAlphaFuncx(0x204, 0);
        batch->fillRect(0, 0, g_ScreenWidth, s_top_bar[step], true);
        batch->fillRect(0, g_ScreenHeight - s_bottom_bar[step], g_ScreenWidth, s_bottom_bar[step], true);
        batch->flush();
        count = XSprite_GetAnimLength(sprite, 3);
        sprite->DrawAnimFrame(3, step, x, y, 0);
        if (step >= count - 1)
            sprite->DrawAnimFrame(6, 2, x, y, 0);
        break;
    }
    case 1: {
        switch (g_Hud->previous_state) {
        case 5:
        case 8:
            cHUD_RenderMovieStripes(g_Hud, gl, batch);
            break;
        }
        gl->glEnable(0xbe2);
        gl->glBlendFunc(0x302, 0x303);
        gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
        gl->glColor4x(0, 0, 0, s_text_veil[step]);
        gl->glAlphaFuncx(0x204, 0);
        batch->fillRect(0, 0, g_ScreenWidth, g_ScreenHeight, true);
        batch->flush();
        count = XSprite_GetAnimLength(sprite, 4);
        sprite->DrawAnimFrame(6, 2, x, y, 0);
        sprite->DrawAnimFrame(4, step, x, y, 0);
        if (step > 1) {
            if (portrait_side == 0) {
                Sprite_DrawMinimapPicture(portraits, portrait, g_Hud_4e1a58, g_Hud_4e1a5c, 0, 0);
                if (portrait != -1 && portrait_step < XSprite_GetAnimLength(sprite, 7))
                    sprite->DrawAnimFrame(7, portrait_step++, x, y, 0);
            } else {
                Sprite_DrawMinimapPicture(portraits, portrait, g_Hud_4e1a60, g_Hud_4e1a64, 0, 0);
                if (portrait != -1 && portrait_step < XSprite_GetAnimLength(sprite, 7))
                    sprite->DrawAnimFrame(7, portrait_step++, x, y, 0);
            }
        }
        if (step >= count - 2)
            sprite->DrawAnimFrame(5, 0, x, y, 0);
        if (portrait_step > XSprite_GetAnimLength(sprite, 7) && portrait >= 0) {
            CTextManager_SetCurrentFont(g_TextManager, 8);
            if (portrait == 4) {
                batch->forced_mode = 15;
                batch->setColor(0xffff0000);
            }
            if (portrait_side == 0)
                CTextManager_DrawText(g_TextManager, portrait + 419, g_Hud_4e1a68, g_Hud_4e1a6c, 10);
            else
                CTextManager_DrawText(g_TextManager, portrait + 419, g_Hud_4e1a70, g_Hud_4e1a74, 10);
            if (portrait == 4)
                batch->forced_mode = 0;
        }
        break;
    }
    case 2: {
        DrawGraphics(gl, batch);
        DrawBody(gl, batch);
        TouchState *touch = CKeyController_GetInstance();
        if (touch) {
            touch->pad_18[1] = 0;
            touch->v58 = 1;
            touch->v60 = 1;
            touch->v64 = 1;
            touch->pad_18[0] = 0;
            touch->now.y = 0;
            touch->now.x = 0;
            touch->v54 = 0;
        }
        break;
    }
    }
    if (step < count - 1) {
        step += steps;
        step = MIN(step, count - 1);
    } else if (stage <= 1) {
        stage++;
        step = 0;
    }
    batch->forced_mode = style;
}

void cHUDButton::SetParam(s32 which, s32 value)
{
    switch (which) {
    case 4:
        alt_action_arg = value;
        break;
    case 5:
        cost = value;
        break;
    case 6:
        name_text_id = value;
        break;
    case 7:
        prereq_mask = value;
        break;
    case 8:
        bubble = value;
        bubble_step = 0;
        break;
    case 11:
        list_index = value;
        break;
    case 12:
        category = value;
        break;
    case 13:
        tooltip_title_id = value;
        break;
    case 14:
        tooltip_text_id = value;
        break;
    case 15:
        tooltip_shape = value;
        break;
    }
}

void cHUDButton::MoveTo(s32 to_x, s32 to_y)
{
    s32 dx = to_x - x;
    s32 dy = to_y - y;
    x = to_x;
    y = to_y;
    touch.x0 += dx;
    touch.x1 += dx;
    touch.y0 += dy;
    touch.y1 += dy;
}

void cHUDPosGauge::SetParam(s32 which, s32 value)
{
    if (which == 3)
        v2c = value;
    else
        cHUDGauge::SetParam(which, value);
}

// A tap on a build button in production: one more of a unit (up to 9 waiting), or a building is cancelled.
void cHUDButton::DoAction()
{
    if (production_slot >= 0) {
        if (flags & HUD_UNIT_ITEM) {
            if (repeats <= 8)
                repeats++;
            return;
        }
        PlayEvaEvent(13, 2);
        if (linked_building)
            RefundBuilding(production_slot, linked_building->GetLife() > 0);
        else
            RefundBuilding(production_slot, false);
        if (g_RedAlert3->online == 1)
            g_RedAlert3->GetOpponent()->WriteCancelBuild(NetPacker_EncapsulatePacketCancelBuild(production_slot));
        HUD_EndPlacementMode(g_Hud);
        if (linked_building) {
            linked_building->SetBuildStatus(360, -1);
            linked_building->SellBuilding();
        }
        linked_building = 0;
        production_slot = -1;
    } else if (state_anim >= 0 && flags & HUD_ANIMATED) {
        if (alt_action >= 0)
            HUD_DispatchAction(g_Hud, this, alt_action, alt_action_arg);
    } else if (state == 1) {
        if (alt_action >= 0)
            HUD_DispatchAction(g_Hud, this, alt_action, alt_action_arg);
    } else {
        if (action >= 0)
            HUD_DispatchAction(g_Hud, this, action, action_arg);
    }
}

cHUDContainer::~cHUDContainer()
{
}

cHUDList::~cHUDList()
{
}

// The build list: a column of buttons that scrolls round and round when there are more than fit.
void cHUDList::Render(GLES *gl, s32 steps)
{
    RenderAt(gl, steps, 0, 0);
    SDKGraphics *batch = BATCH;
    batch->flush();
    s32 count = items.getLength();
    items_2.last = -1;
    if (state != 0 || count <= 0)
        return;
    batch->setClip(clip.x0, clip.y0, clip.x1 - clip.x0, clip.y1 - clip.y0);
    building_item = 0;
    building_kinds = 0;
    s32 i;
    s32 row, to, from, index;
    for (i = 0; i < count; i++) {
        items_2.Push(items[i]);
        if (items[i]->GetProductionSlot() >= 0) {
            building_item = items[i];
            building_kinds = building_kinds | items[i]->GetPrereqMask();
        }
    }
    count = items_2.getLength();

    // let go, the list glides on to the next whole row
    if (!scrolled && scroll) {
        s32 by = scroll < 0 ? -scroll : scroll;
        if (by > g_HudListSnapHeight / 2) {
            if (by > g_HudListSnapHeight - 4) {
                if (scroll > 0)
                    scroll = g_HudListSnapHeight;
                else
                    scroll = -g_HudListSnapHeight;
            } else if (scroll > 0) {
                scroll += (g_HudListSnapHeight - scroll) / 2;
            } else {
                scroll += (-g_HudListSnapHeight - scroll) / 2;
            }
        } else {
            scroll /= 2;
        }
    }
    scrolled = false;
    to = columns;
    if (count <= to) {
        to = count - 1;
        scroll = 0;
        first = 0;
        from = 0;
        row = 0;
    } else {
        s32 rows = scroll / g_HudListSnapHeight;
        scroll -= rows * g_HudListSnapHeight;
        first = (first - rows) % count;
        while (first < 0 && count > 0)
            first += count;
        from = -1;
        row = -1;
    }
    s32 first_row = row;

    for (i = from; i <= to; i++) {
        if (i < 0)
            index = (count + first + i) % count;
        else
            index = (first + i) % count;
        // one building at a time, and one unit at a time in each building that makes them
        if (!items_2[index]->IsAvailable())
            items_2[index]->SetDisabled(true);
        else if ((is_structures && building_item && building_item != items_2[index])
                 || (!is_structures && building_kinds & items_2[index]->GetPrereqMask()
                     && items_2[index]->GetProductionSlot() < 0))
            items_2[index]->SetDisabled(true);
        else
            items_2[index]->SetDisabled(false);
        items_2[index]->RenderAt(gl, steps, (g_Hud_f7234 >> 1) + x,
                             y + scroll + (g_Hud_f7234 >> 1) + g_HudListRowPitch * row);
        row++;
    }
    batch->flush();
    batch->setClip(0, clip.y0, g_ScreenWidth, clip.y1 - clip.y0);

    for (i = from, row = first_row; i <= to; i++) {
        if (i < 0)
            index = (count + first + i) % count;
        else
            index = (first + i) % count;
        if (items_2[index]->GetProductionSlot() < 0) {
            items_2[index]->RenderTitle(g_Hud_4e19ac + x, y + scroll - 10 + g_Hud_4e19b0 + g_HudListRowPitch * row);
            items_2[index]->RenderTextVal(g_Hud_4e19ac + x, y + scroll - 10 + g_Hud_4e19b0 + g_HudListRowPitch * row);
        } else {
            SDKGraphics *text_batch = BATCH;
            s32 style = text_batch->forced_mode;
            CTextManager_SetCurrentFont(g_TextManager, 0x10);
            if (items_2[index]->HasFlags(HUD_UNIT_ITEM)) {
                s32 shift = isIPad() ? 10 : -10;
                CTextManager_DrawWrappedText(g_TextManager, 51, g_Hud_4e19ac + x,
                                  y + scroll + g_Hud_4e19b0 + g_HudListRowPitch * row + shift,
                                  g_Hud_f7234, 100, 10);
                if (((cHUDButton *)items_2[index])->repeats) {
                    TextStr *number = new TextStr(((cHUDButton *)items_2[index])->repeats);
                    TextStr *times = SDKString_concat(number, "x");
                    s32 lower = SDKUtils_getCurrentLanguage() == 5 ? 10 : 0;
                    CTextManager_DrawText(g_TextManager, times, x + g_Hud_4e19c8 - 3,
                                   y + scroll - 8 + g_Hud_4e19cc + g_HudListRowPitch * row
                                       + lower, 10);
                    delete number;
                    delete times;
                }
            } else {
                s32 shift = isIPad() ? -10 : 0;
                CTextManager_DrawText(g_TextManager, 50, g_Hud_4e19ac + x,
                                 y + scroll + g_Hud_4e19b0 + g_HudListRowPitch * row + shift, 10);
            }
            text_batch->forced_mode = style;
        }
        row++;
    }
    batch->flush();
    batch->setClip(0, 0, g_ScreenWidth, g_ScreenHeight);

    for (i = from, row = first_row; i <= to; i++) {
        if (i < 0)
            index = (count + first + i) % count;
        else
            index = (first + i) % count;
        s32 row_y = y + scroll + g_HudListRowPitch * row;
        if (row_y + g_Hud_4e19b4 > clip.y0 && row_y + g_Hud_4e19b4 < clip.y1)
            items_2[index]->RenderMsg(gl, steps, x + g_Hud_f7240, row_y + g_Hud_4e19b4, x + g_Hud_4e19c4,
                                       row_y + g_Hud_4e19b8, true);
        row++;
    }
}

void cHUDContainer::Render(GLES *gl, s32 steps)
{
    s32 count = children.getLength();
    s32 step = anim_step;
    s32 dx = 0, dy = 0;
    switch (state) {
    case 2:
        if (open_anim >= 0) {
            dx = sprite->GetAnimFrameXOff(open_anim, step);
            dy = sprite->GetAnimFrameYOff(open_anim, step);
        }
        break;
    case 3:
        if (close_anim >= 0) {
            dx = sprite->GetAnimFrameXOff(close_anim, step);
            dy = sprite->GetAnimFrameYOff(close_anim, step);
        }
        break;
    }
    if (state != 1) {
        for (s32 i = 0; i < count; i++)
            children[i]->RenderAt(gl, steps, dx + x, dy + y);
    }
    RenderAt(gl, steps, 0, 0);
}

bool cHUDButton::OnTap(s32 x, s32 y, bool only_test)
{
    if (flags & HUD_HIDDEN)
        return false;
    if (Inside(touch, x, y)) {
        if (!only_test)
            DoAction();
        return true;
    }
    return false;
}

// Lifted off the build list after a movement: a long one across, more than up or down, takes a building to the map.
bool cHUDList::OnRelease(s32 x, s32 y, s32 dx, s32 dy)
{
    if (state != 0)
        return false;
    if (Inside(touch, x, y)) {
        s32 down = ABS(dy), across = ABS(dx);
        if (down > across)
            return true;
        if (g_Hud->structures_open == 1) {
            if (across + down > 9)
            {
                s32 count = items_2.getLength();
                if (count > 0) {
                    s32 row = (y - touch.y0) / g_HudListSnapHeight;
                    s32 index = (first + MIN(row, columns - 1)) % count;
                    if (index >= 0 && index < count && items_2[index]->IsAvailable()) {
                        if ((is_structures && (!building_item || building_item == items_2[index]))
                            || (!is_structures
                                && ((!(building_kinds & items_2[index]->GetPrereqMask())
                                     && items_2[index]->GetProductionSlot() < 0)
                                    || (building_kinds & items_2[index]->GetPrereqMask()
                                        && items_2[index]->GetProductionSlot() >= 0)))) {
                            items_2[index]->DoAction();
                            return false;
                        }
                    }
                }
            }
        } else {
          switch (g_Hud->structures_open) {
          case 0:
          case 2: {
            s32 count = items_2.getLength();
            if (count > 0) {
                s32 row = (y - touch.y0) / g_HudListSnapHeight;
                s32 index = (first + MIN(row, columns - 1)) % count;
                if (index >= 0 && index < count && items_2[index]->GetProductionSlot() != -1)
                    HUD_DispatchAction(g_Hud, items_2[index], 16, 16);
            }
            break;
          }
          }
        }
        return true;
    }
    return false;
}

bool cHUDAnimButton::OnTap(s32 x, s32 y, bool only_test)
{
    if (!(flags & HUD_HIDDEN)) {
        const HudRect *r = state != 1 ? &touch : &alt_touch;
        if (Inside(*r, x, y)) {
            if (!only_test)
                DoAction();
            return true;
        }
    }
    return false;
}

bool cHUDContainer::OnTap(s32 x, s32 y, bool only_test)
{
    if (state != 0)
        return false;
    if (cHUDAnimButton::OnTap(x, y, only_test))
        return true;
    s32 count = children.getLength();
    for (s32 i = 0; i < count; i++) {
        if (children[i]->DoTap(x, y, only_test))
            return true;
    }
    return false;
}

bool cHUDButton::CheckTap(s32 x, s32 y)
{
    if (flags & HUD_HIDDEN)
        return false;
    if (Inside(touch, x, y))
        return true;
    return false;
}

// Starts what was tapped; if it cannot start now a bubble says why.
bool cHUDList::OnTap(s32 x, s32 y, bool only_test)
{
    if (state != 0)
        return false;
    if (Inside(touch, x, y)) {
        s32 count = items_2.getLength();
        if (count > 0) {
            s32 row = (y - clip.y0) / g_HudListSnapHeight;
            s32 lowest = columns - 1;
            row = first + MIN(row, lowest);
            if (count <= row && count < columns - 1)
                return false;
            s32 index = row % count;
            if (index >= 0 && index < count) {
                if (items_2[index]->IsAvailable()) {
                    if ((is_structures && (!building_item || building_item == items_2[index]))
                        || (!is_structures
                            && ((!(building_kinds & items_2[index]->GetPrereqMask())
                                 && items_2[index]->GetProductionSlot() < 0)
                                || (building_kinds & items_2[index]->GetPrereqMask()
                                    && items_2[index]->GetProductionSlot() >= 0)))) {
                        items_2[index]->DoAction();
                    } else {
                        if (!items_2[index]->HasFlags(HUD_NO_VOICE))
                            PlayEvaEvent(3, 5);
                        items_2[index]->SetParam(8, items_2[index]->HasFlags(HUD_NO_VOICE) ? 4 : 3);
                    }
                } else {
                    items_2[index]->SetParam(8, 1);
                }
            }
            return true;
        }
    }
    return false;
}

// The mask names buildings; the selection manager holds those the player owns.
bool cHUDButton::IsAvailable()
{
    return prereq_mask == (prereq_mask & g_SelectionManager->owner_flags[0]) || (s32)prereq_mask < 0;
}
