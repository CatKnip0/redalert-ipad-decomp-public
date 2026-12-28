// The in-game controls: orders from the HUD, hints, messages, the end of a mission and the widgets.
#include "hud_main.h"
#include "path.h"
void TextStr_Release(struct TextStr *text);
struct TextStr { TextStr(const char *from); ~TextStr() { TextStr_Release(this); } void *rep; };
extern s32 g_MinimapViewportX, g_Hud_f7134, g_Hud_f71a0, g_Hud_f71b8;
#include "pmath.h"
PVector3 Vec16_16_Scale(const PVector3 &v, fixed by);

struct GLES {                           // OpenGL ES by its fixed point calls; P3D adds the engine's own
    void glDepthMask(bool on);
    void glPushMatrix();
    void glGetFixedv(u32 name, fixed *out);
    void glPopMatrix();
    void glTranslatex(s32 x, s32 y, s32 z);
    void glRotatex(s32 angle, s32 x, s32 y, s32 z);
    void glScalex(s32 x, s32 y, s32 z);
    void glMultMatrixx(const s32 *matrix);
    void glMatrixMode(u32 mode);
    void glLoadIdentity();
    void glFrontFace(u32 mode);
    void glShadeModel(u32 mode);
    void glEnableClientState(u32 what);
    void glEnable(u32 what);
    void glBlendFunc(u32 source, u32 destination);
    void glTexEnvx(u32 target, u32 name, s32 value);
    void glCullFace(u32 mode);
    void glVertexPointer(s32 size, u32 type, s32 stride, const void *at);
    void glColorPointer(s32 size, u32 type, s32 stride, const void *at);
    void glViewport(s32 x, s32 y, s32 width, s32 height);
    void gluLookAtx(s32 ex, s32 ey, s32 ez, s32 cx, s32 cy, s32 cz, s32 ux, s32 uy, s32 uz);
    void glDrawElements(u32 mode, s32 count, u32 type, const void *indices);
    void glDisable(u32 what);
    void glDepthFunc(u32 function);
    void glDisableClientState(u32 what);
    void glColor4x(s32 r, s32 g, s32 b, s32 a);
};
struct P3D : GLES {
    void Rectangle(s32 x, s32 y, s32 width, s32 height, u32 colour, s32 a);
};
struct OpponentInfo { u8 pad_0[0x450]; s32 kind; };
class HudOpponent {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual OpponentInfo *Info();                               // 0x30
    virtual void v34(); virtual void v38(); virtual void v3c(); virtual void v40(); virtual void v44(); virtual void v48();
    virtual void WriteSellBuilding(void *message);                       // 0x4c
    virtual void v50(); virtual void v54(); virtual void v58(); virtual void v5c(); virtual void v60();
    virtual void v64(); virtual void v68(); virtual void v6c(); virtual void v70(); virtual void v74(); virtual void v78();
    virtual void v7c(); virtual void v80(); virtual void v84(); virtual void v88(); virtual void v8c(); virtual void v90();
    virtual void v94(); virtual void v98(); virtual void v9c(); virtual void va0(); virtual void va4();
    virtual void Send(void *message);                           // 0xa8
};

class MenuManager;
class CBaseMenuItem {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual void v30(); virtual void v34(); virtual void v38(); virtual void v3c(); virtual void v40(); virtual void v44();
    virtual void v48(); virtual void v4c(); virtual void v50(); virtual void v54();
    virtual void Show();                                        // 0x58
    virtual void Hide();                                        // 0x5c
    virtual void Enable();                                      // 0x60
    virtual void Disable();                                     // 0x64
};
class CBaseMenu { public: CBaseMenuItem *FindComponent(s32 id); };
class MenuManager {
public:
    void ShowScreen(s32 screen, s32 a);
    void ScheduleScreenSwitch(s32 screen);
    void SelectComponent(s32 id);
    CBaseMenu *FindById(s32 id);
    u8 pad_0[0x8c];
    CBaseMenu *menu;                    // 0x8c
};
extern MenuManager *g_MenuManager;
class CLevelStore { public: void SaveToLevelStore(); s32 pad_0; u8 save_allowed; };
extern CLevelStore *g_LevelStoreObject;
extern bool g_CinematicSkipFast;
extern s32 g_DebugDtMs;
extern s32 g_ActiveSquad, g_LevelIndex, g_ScreenWidth, g_ScreenHeight, g_UsageTrackingOn;
extern bool g_GameOverSent, g_ShowNewGame;
struct PFile { static void Delete(const char *name, s32 a); };
class AudioMessageQuerry { public: void Enqueue(s32 sound, s32 a, s32 b); };
AudioMessageQuerry *AudioMessageQuerry_instance();
extern s32 *g_EvaVoiceTable;
void MenuManager_RefreshContinue(MenuManager *manager);
void Event_win();
void *NetPacker_EncapsulatePacketGameOver(s32 won);
void EA_SdkTrackingCall(s32 event);
bool isIPad();
extern s32 g_SkipButtonX, g_SkipButtonCutsceneY, g_SkipButtonY, g_LetterboxBarHeight;

void Level_Group_Select(s32 squad);
void Squad_RemoveUnit(CEntity *unit);
void Level_Group_Add(CEntity *unit, s32 group);
bool cHUDData_ComputeGravity(cHUDData *selection);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
extern "C" void *memcpy(void *to, const void *from, u32 size);
void HUD_HandleModeTap(cHUD *hud, s32 a, s32 b, s32 c, s32 d, s32 e);
void cHUD_SetState(cHUD *hud, s32 state);
void cHUD_InitSkipCutScene(cHUD *hud);
void cHUDData_RemBlip(cHUDData *data, s32 index);
void cHUDData_SelectByGroup(cHUDData *selection, s32 squad);
void cHUD_GoDefeat(cHUD *hud, bool quit);
void cHUD_GoVictory(cHUD *hud, bool quit);
cHudMsg *cHUD_CreateMsgBoxItem(void *sprite, void *avatars, s32 x, s32 y, s32 style, s32 text, s32 title, s32 portrait,
                               s32 side, s32 phase, s32 kind);
struct HudMessage { s32 text, name, ms; };
void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message);
void PlayEvaEvent(s32 event, s32 priority);
void RefundBuilding(s32 type, s32 owner);
void SDKGraphics_ReInitGL(void *batch);
void RenderLine(P3D *gl, const PVector3 *from, const PVector3 *to, s32 r, s32 g, s32 b, s32 a);
struct SpriteBatch {
    void *vtable;
    s32 scale;
    s32 origin_x, origin_y;             // 0x08
    s32 saved_origin_x, saved_origin_y; // 0x10
    s32 saved_scale_x;                  // 0x18
    bool screen_mode;                   // 0x1c
    u8 pad_1d[0x28 - 0x1d];
    s32 scale_x;                        // 0x28
    u8 pad_2c[0x5038 - 0x2c];
    s32 text_style;                     // 0x5038
    s32 mode;                           // 0x503c
    u8 pad_5040[0x5054 - 0x5040];
    u32 colour;                         // 0x5054
    u8 pad_5058[0x5084 - 0x5058];
    s32 drawn;                          // 0x5084
};
void SpriteBatch_AddRect(void *batch, s32 x0, s32 y0, s32 x1, s32 y1);
struct HudAppData { u8 pad_0[0x40]; void *batch; };
struct HudApp { u8 pad_0[0x10]; HudAppData *data; };
extern HudApp *g_App;
extern void **g_SpriteTable;
extern u8 g_DbgTerrainShadeMode;
struct HudCamera { u8 pad_0[4]; fixed height; u8 pad_8[0x1c - 8]; PVector3 target; u8 pad_28[0x58 - 0x28]; PVector3 seen_from, seen_to; u8 pad_70[0x88 - 0x70]; PVector3 direction;
    u8 pad_94[0xac - 0x94]; bool moved; };
#define SELECTION ((cHUDData *)g_SelectionManager)
class CAutoVecGroup;
void SDKGraphics_fillRect(void *batch, s32 x, s32 y, s32 width, s32 height, s32 a);
void SDKGraphics_flush(void *batch);

CSelectionManager *g_SelectionManager;
cHUD *g_Hud;

void HUD_DestroyAll()
{
    if (g_Hud) {
        delete g_Hud;
        g_Hud = 0;
    }
    if (g_SelectionManager) {
        delete (cHUDData *)g_SelectionManager;
        g_SelectionManager = 0;
    }
}

// no orders and no selecting in these states
static inline bool IsBusy(cHUD *hud)
{
    if (hud->state == 5)
        return true;
    if (hud->state == 8)
        return true;
    return false;
}

void cHUDData_AddBlip(cHUDData *data, const PVector3 *at, s32 animation)
{
    for (s32 i = 0; i < 4; i++) {
        RadarPing *ping = &data->radar_pings[i];
        if (ping->age < 0) {
            ping->age = 0;
            ping->at = *at;
            ping->animation = animation;
            return;
        }
    }
}

void cHUDData_MarkUnSelectAll(cHUDData *selection)
{
    for (s32 i = 0; i < selection->count; i++)
        selection->units[i]->SetSelected(false);
    g_ActiveSquad = 0;
    selection->powers_shown = 0;
    selection->count = 0;
    selection->old_owner_flags[0] = selection->owner_flags[0];
    selection->owner_flags[0] = 0;
    selection->old_owner_flags[1] = selection->owner_flags[1];
    selection->owner_flags[1] = 0;
    selection->old_owner_flags[2] = selection->owner_flags[2];
    selection->owner_flags[2] = 0;
}

void cHUDData_MoveTo(cHUDData *selection, fixed x, fixed y, fixed z, s32 layer)
{
    if (g_Hud->state == 5)
        return;
    if (g_Hud->state == 8)
        return;
        for (s32 i = 0; i < selection->count; i++) {
            CEntity *unit = selection->units[i];
            if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80)) {
                unit->flags &= ~FLAG_FIRE_ON_MOVE;
                unit->DoAction(2, -1, x, y, z, layer, 0);
            }
        }
}

void cHUDData_MoveTo(void *selection, const PVector3 &at, s32 a)
{
    cHUDData_MoveTo((cHUDData *)selection, at.x, at.y, at.z, a);
}

void cHUDData_DeployTo(cHUDData *selection, fixed x, fixed y, fixed z, s32 quiet)
{
    if (g_Hud->state == 5)
        return;
    if (g_Hud->state == 8)
        return;
        for (s32 i = 0; i < selection->count; i++) {
            CEntity *unit = selection->units[i];
            if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80)) {
                unit->flags &= ~FLAG_FIRE_ON_MOVE;
                if (!quiet)
                    unit->DoAction(9, -1, x, y, z, 0, 0);
            }
        }
}

void cHUDData_ExitGarrison(cHUDData *selection)
{
    if (g_Hud->state == 5)
        return;
    if (g_Hud->state == 8)
        return;
    if (selection->count == 1)
        selection->units[0]->GarrisonBld_Evacuate(false);
}

void cHUDData_AddSWeapon(cHUDData *selection, s32 type)
{
    if (selection->super_weapon_slots[0].id == type || selection->super_weapon_slots[1].id == type)
        return;
    if (selection->super_weapon_slots[2].id == type)
        return;
    for (s32 i = 0; i < 3; i++) {
        HudPower *slot = &selection->super_weapon_slots[i];
        if (slot->id < 0) {
            slot->charge = 0;
            slot->id = type;
            slot->wait = selection->saved_1a24[type];
        }
        if (slot->id == type)
            return;
    }
}

void cHUDData_RemSWeapon(cHUDData *selection, s32 index)
{
    if (selection->super_weapon_slots[0].id < 0)
        return;
    if (index < 3)
        selection->super_weapon_slots[index].id = -1;
    for (s32 i = index; i < 2; i++) {
        selection->super_weapon_slots[i].charge = selection->super_weapon_slots[i + 1].charge;
        selection->super_weapon_slots[i].wait = selection->super_weapon_slots[i + 1].wait;
        selection->super_weapon_slots[i].id = selection->super_weapon_slots[i + 1].id;
    }
}

void HUD_RemoveAttachedMesh(cHUDData *data, s32 index)
{
    if (index < 8) {
        if (data->attached_meshes[index].model) {
            delete data->attached_meshes[index].model;
            data->attached_meshes[index].model = 0;
        }
        data->attached_meshes[index].slot = -1;
    }
    AttachedMesh *next = &data->attached_meshes[index + 1];
    for (; index < 7; index++, next++)
        memcpy(next - 1, next, sizeof(AttachedMesh));
}

void cHUDData_RemBlip(cHUDData *data, s32 index)
{
    RadarPing *next = &data->radar_pings[index + 1];
    for (; index < 4; index++, next++)          // the last step reads one entry past the four
        memcpy(next - 1, next, sizeof(RadarPing));
    data->radar_pings[3].age = -1;
    data->radar_pings[3].animation = -1;
}

void cHUD_SkipCutSceneFadeOut(cHUD *hud, s32 ms)
{
    if (!hud->skip_countdown)
        return;
    hud->skip_countdown -= ms;
    if (hud->skip_countdown < 0)
        hud->skip_countdown = 0;
    else if (hud->skip_countdown != 0)
        return;
    hud->skip_button->SetEnabled(true);
    hud->skip_button->SetVisible(false);
    g_LevelStoreObject->save_allowed = 1;
    hud->letterbox_speed = 0x10;
    hud->letterbox_mode = -1;
    hud->letterbox_progress = 0;
    g_CinematicSkipFast = false;
    g_DebugDtMs = 0;
}

void cHUD::UnselectButtons()
{
    s32 count = category_buttons.getLength();
    for (s32 i = 0; i < count; i++)
        category_buttons[i]->SetState(0);
}

void cHUD_ShowRightMenu(cHUD *hud, bool show)
{
    hud->widgets[hud->category_strip]->SetVisible(show);
    s32 count = hud->category_buttons.getLength();
    for (s32 i = 0; i < count; i++)
        hud->category_buttons[i]->SetVisible(show);
    hud->widgets[hud->hide_arrow]->SetVisible(show);
    if (!show) {
        hud->UnselectButtons();
        hud->structures_open = 0;
        if (hud->build_list >= 0) {
            hud->widgets[hud->build_list]->Close();
            *(s32 *)((cHUDList *)hud->widgets[hud->build_list])->pad_ac = 0;
        }
    }
}

void cHUD_SetCursor(cHUD *hud, fixed x, fixed y, fixed z, s32 kind)
{
    hud->marker_x = x;
    hud->marker_y = y;
    hud->marker_z = z;
    switch (kind) {
    case 2:
        hud->marker_animation = 9;
        hud->marker_frame = 3;
        break;
    case 0:
        hud->marker_animation = 7;
        hud->marker_frame = 1;
        break;
    case 3:
        hud->marker_animation = 7;
        hud->marker_frame = 3;
        break;
    case 1:
        hud->marker_animation = 0;
        hud->marker_frame = 2;
        break;
    }
    hud->marker_time = 0;
}

bool cHUD_RadarActive(cHUD *hud)
{
    return !hud->minimap_border->GetState();
}

void cHUD_RadarScroll(cHUD *hud)
{
    hud->minimap_surface->Drag();
}

void cHUD_HandSetPosTo(cHUD *hud, s32 x, s32 y)
{
    hud->hand_x = x;
    hud->hand_y = y;
    hud->target_x = x;
    hud->target_y = y;
}

void cHUD_MoveHandTo(cHUD *hud, s32 x, s32 y)
{
    hud->tutorial_target = 0;
    hud->target_x = x;
    hud->target_y = y;
    hud->point_x = x;
    hud->point_y = y;
}

void cHUD_SelectButton(cHUD *hud, s32 keep)
{
    if (keep)
        return;
    hud->tutorial_step = 0;
    hud->hand_anim = 0;
    hud->tutorial_mode = 0;
    hud->tutorial_target = hud->drag_select_button;
    hud->step_count = 5;
}

void HUD_SetFinger(cHUD *hud, s32 finger, s32 x, s32 y, s32 a, s32 b)
{
    hud->fingers[finger].x = x;
    hud->fingers[finger].y = y;
    hud->finger_from[finger].x = x;
    hud->finger_from[finger].y = y;
    hud->finger_a[finger] = a;
    hud->finger_b[finger] = b;
    hud->tutorial_mode = 7;
}

void HUD_LerpFinger(cHUD *hud, s32 finger, s32 x, s32 y, float t)
{
    hud->fingers[finger].x = (s32)((float)hud->finger_from[finger].x + (float)(x - hud->finger_from[finger].x) * t);
    hud->fingers[finger].y = (s32)((float)hud->finger_from[finger].y + (float)(y - hud->finger_from[finger].y) * t);
}

void ScriptHUD_FingerLerp(cHUD *hud, s32 finger)
{
    if (hud->finger_from[finger].x == -1)
        hud->finger_from[finger].x = hud->fingers[finger].x;
    if (hud->finger_from[finger].y == -1)
        hud->finger_from[finger].y = hud->fingers[finger].y;
}

void HUD_FingersMove3Step(cHUD *hud, s32 a, s32 ax, s32 ay, s32 b, s32 bx, s32 by, s32 c, s32 cx, s32 cy, s32 duration,
                          s32 elapsed)
{
    float t = (float)elapsed / (float)duration;
    ScriptHUD_FingerLerp(hud, a);
    ScriptHUD_FingerLerp(hud, b);
    ScriptHUD_FingerLerp(hud, c);
    HUD_LerpFinger(hud, a, ax, ay, t);
    HUD_LerpFinger(hud, b, bx, by, t);
    HUD_LerpFinger(hud, c, cx, cy, t);
    hud->tutorial_mode = 7;
}

void HUD_FingersMoveEnd(cHUD *hud, s32 finger)
{
    hud->finger_from[finger].x = hud->fingers[finger].x;
    hud->finger_from[finger].y = hud->fingers[finger].y;
}

void HUD_FingersMoveStep(cHUD *hud, s32 a, s32 b, s32 c, s32 dx, s32 dy, s32 duration, s32 elapsed)
{
    float t = (float)elapsed / (float)duration;
    ScriptHUD_FingerLerp(hud, a);
    ScriptHUD_FingerLerp(hud, b);
    ScriptHUD_FingerLerp(hud, c);
    HUD_LerpFinger(hud, a, dx + hud->finger_from[a].x, dy + hud->finger_from[a].y, t);
    HUD_LerpFinger(hud, b, dx + hud->finger_from[b].x, dy + hud->finger_from[b].y, t);
    HUD_LerpFinger(hud, c, dx + hud->finger_from[c].x, dy + hud->finger_from[c].y, t);
    hud->tutorial_mode = 7;
}

void cHUD_InitSkipCutScene(cHUD *hud)
{
    hud->skip_countdown = 0;
    hud->skip_button->SetEnabled(true);
    hud->skip_button->SetVisible(false);
    g_LevelStoreObject->save_allowed = 1;
    hud->letterbox_mode = -2;
    g_CinematicSkipFast = false;
    g_DebugDtMs = 0;
}

void cHUDData_LoadHUDDataMembersFromFile(cHUDData *data, CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    PMemCopy(&data->countdown, buffer, 4);
    PMemCopy(data->super_weapon_slots, buffer + 4, sizeof(data->super_weapon_slots));
    PMemCopy(data->beams, buffer + 4 + 0x84, sizeof(data->beams));
    PMemCopy(data->saved_1a24, buffer + 4 + 0x84 + 0x6c0, 0x10);
}

u16 cHUDData_SaveHUDDataMembersToFile(cHUDData *data, CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *p = (u8 *)PMemCopy(buffer, &data->countdown, 4);
    p = (u8 *)PMemCopy(p, data->super_weapon_slots, sizeof(data->super_weapon_slots));
    p = (u8 *)PMemCopy(p, data->beams, sizeof(data->beams));
    p = (u8 *)PMemCopy(p, data->saved_1a24, 0x10);
    s32 length = p - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

void cHUD_Scroll(cHUD *hud, FingerPoint by)
{
    if (hud->state == 5)
        return;
    if (hud->state == 8)
        return;
    ((cHUDList *)hud->widgets[hud->build_list])->DoScroll(by.y);
}

void cHUD_RadarSelected(cHUD *hud)
{
    ((cHudMsg *)hud->minimap_surface)->OnTouch();
}

extern s32 g_HudAnchorOffsetY, g_BracketFrame;
struct ScreenPoint { s32 x, y; };               // set by CalcScreenPos
#define SCREEN(entity) ((ScreenPoint *)(entity)->pad_14)
struct HudModel { u8 pad_0[0x64]; s32 id; };
struct HudShadow {
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual void Draw(P3D *gl, s32 a, s32 b);                  // vt+0x0c
};
extern HudShadow *g_ShadowModels[];                 // 17 a faction, then by unit type
struct HudFogMesh {
    u8 pad_0[0x14];
    s32 cells_x, cells_z;               // 0x14
    u8 pad_1c[0x2c - 0x1c];
    s32 cell_size;                      // 0x2c
    u8 pad_30[0x90 - 0x30];
    const void *vertices, *colours;     // 0x90
    s32 pad_98;
    const void *indices;                // 0x9c
    u8 pad_a0[0xc0 - 0xa0];
    s32 index_count;                    // 0xc0
};
struct HudCameraAngle {
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24(); virtual void v28(); 
    virtual fixed GetFar();                                     // vt+0x2c
    virtual fixed GetFov();                              // vt+0x30
};
extern const PVector3 AXIS_Y;
s32 GetSuperWeaponStat(s32 weapon, s32 stat);
void cHUD_InitBuildingItems(cHUD *hud);
void HUD_DispatchAction(cHUD *hud, cHUDButton *button, s32 action, s32 arg);
fixed PTan(fixed angle);
s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation);
void CBuilding_StopLowPowerFlicker(CBuilding *building);

// The units and buildings on the minimap. One side at a time, or all of them with owner -1.
void HUD_DrawMinimapBlips(cHUD *hud, s32 owner, bool moved, fixed width, fixed height, fixed left, fixed top,
                          fixed map_width, fixed map_height)
{
    void *batch = g_App->data->batch;
    s32 colour = owner;
    switch (colour) {
    case 0: colour = 0xff15; break;
    case 1: colour = 0xff0000; break;
    case 2: colour = 0x190d0; break;
    default: colour = 0;
    }
    ((Graphics *)batch)->setColor(colour);
    fixed margin_x = (IntToFix(g_Hud_f71b8) - map_width) / 2;
    fixed margin_y = (IntToFix(g_Hud_f71a0) - map_height) / 2;
    for (s32 i = 0; i < g_SelectionManager->pickable_count; i++) {
        CEntity *entity = g_SelectionManager->pickable[i].entity;
        fixed x, y;
        if (moved) {
            PVector3 at = entity->position;
            
            x = margin_x + IntToFix(g_Hud_f7134) + FixMul(map_width, FixDiv(at.x - left, width));
            g_SelectionManager->pickable[i].a = x;
            
            y = margin_y + IntToFix(g_MinimapViewportX) + FixMul(map_height, FixDiv(at.z - top, height));
            g_SelectionManager->pickable[i].b = y;
        } else {
            x = g_SelectionManager->pickable[i].a;
            y = g_SelectionManager->pickable[i].b;
        }
        s32 scale = isIPad() ? 2 : 1;
        if (owner == -1) {
            if (entity->kind == CLASS_UNIT)
                SDKGraphics_fillRect(batch, FixToInt(x), FixToInt(y), scale * 2, scale * 2, 0);
            else
                SDKGraphics_fillRect(batch, FixToInt(x) - scale, FixToInt(y) - scale, scale * 4, scale * 4, 0);
        } else if (entity->GetAllegiance() == owner) {
            if (entity->kind == CLASS_UNIT)
                SDKGraphics_fillRect(batch, FixToInt(x) - scale, FixToInt(y) - scale, scale * 2, scale * 2, 0);
            else
                SDKGraphics_fillRect(batch, FixToInt(x) - scale * 2, FixToInt(y) - scale * 2, scale * 4,
                                     scale * 4, 0);
        }
    }
}

void cHUD_RenderRadarBlip(cHUD *hud, fixed width, fixed height, const PVector3 *at, s32 step, s32 animation)
{
    cSprite *sprite = (cSprite *)g_SpriteTable[10];
    XSprite_DrawAnimFrame(sprite, animation, step, g_Hud_f7134 + FixToInt(g_Hud_f71b8 * FixDiv(at->x, width)),
                        g_MinimapViewportX + FixToInt(g_Hud_f71a0 * FixDiv(at->z, height)), 0);
}

s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *model, P3D *gl);
void CMeshKeyFrameAnimation_Update(CMeshKeyFrameAnimation *model, s32 ms);
void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a);

void UpdateAttachedMeshes(cHUD *hud, P3D *gl)
{
    for (s32 i = 0; i < 8; i++) {
        if (SELECTION->attached_meshes[i].model && SELECTION->attached_meshes[i].slot >= 0) {
            CEntity *target = Level_GetEntity(SELECTION->attached_meshes[i].target);
            if (!target) {
                HUD_RemoveAttachedMesh(SELECTION, i);
                i--;
                continue;
            }
            if (SELECTION->attached_meshes[i].from >= 0) {
                if (!Level_GetEntity(SELECTION->attached_meshes[i].from)) {
                    HUD_RemoveAttachedMesh(SELECTION, i);
                    i--;
                    continue;
                }
            }
            if (SELECTION->attached_meshes[i].model->EndedAnimation()) {
                HUD_RemoveAttachedMesh(SELECTION, i);
                i--;
                continue;
            }
            PVector3 at = target->position;
            at.y += FIXED(1);
            gl->glPushMatrix();
            gl->glTranslatex(at.x, at.y, at.z);
            CMeshKeyFrameAnimation_Render(SELECTION->attached_meshes[i].model, gl);
            gl->glPopMatrix();
            CMeshKeyFrameAnimation_Update(SELECTION->attached_meshes[i].model, 30);
        }
    }
}

void cHUD_RenderMovieStripes(cHUD *hud, P3D *gl, void *batch)
{
    gl->glDisable(0xde1);
    gl->glDisableClientState(0x8076);
    gl->glColor4x(0, 0, 0, 0x10000);
    SDKGraphics_fillRect(batch, 0, 0, g_ScreenWidth, g_LetterboxBarHeight, 0);
    SDKGraphics_fillRect(batch, 0, g_ScreenHeight - g_LetterboxBarHeight, g_ScreenWidth, g_LetterboxBarHeight, 0);
    SDKGraphics_flush(batch);
}

// The building overlays: the sell mark, and the blinking no-power icon.
inline s32 Min(s32 a, s32 b) { return b < a ? b : a; }
inline s32 Max(s32 a, s32 b) { return b < a ? a : b; }
void cHUDData_SelectByScreen(cHUDData *selection, s32 x0, s32 y0, s32 x1, s32 y1)
{
    if (IsBusy(g_Hud))
        return;
    s32 left = x0, right = x1, top = y0, bottom = y1;
    if (left > right) { s32 t = left; left = right; right = t; }
    if (top > bottom) { s32 t = top; top = bottom; bottom = t; }
    g_ActiveSquad = 0;
    cHUDData_MarkUnSelectAll(selection);
    for (s32 i = 0; i < selection->on_screen_count; i++) {
        CEntity *unit = selection->on_screen[i];
        if (unit->GetAllegiance() != 0 || unit->kind == CLASS_BUILDING)
            continue;
        unit->CalcScreenPos();
        s32 x = unit->screen_x, y = unit->screen_y;
        if (left < x) if (right > x) if (top < y) if (bottom > y) {
            if (!unit->IsSelected())
                unit->GetSubType();
            unit->SetSelected(true);
        }
    }
}

s32 cHUD_RenderPower(cHUD *hud, P3D *gl, s32 ms)
{
    cSprite *sprite = (cSprite *)g_SpriteTable[7];
    XSprite_SetGraphics(g_App->data->batch);
    s32 steps = XSprite_GetAnimLength(sprite, 8);
    for (s32 i = 0; i < g_SelectionManager->on_screen_count; i++) {
        CBuilding *building = (CBuilding *)g_SelectionManager->on_screen[i];
        if ((!(building->flags & FLAG_FOGGED) || !g_SelectionManager->fog) && building->kind == CLASS_BUILDING) {
            if (building->status == 4) {
                building->CalcScreenPos2(FIXED(5));
                XSprite_DrawFrame(sprite, 0x4b, SCREEN(building)->x, SCREEN(building)->y, 0);
            } else if (building->offline && building->GetSubType() != 0 && building->GetSubType() != 15 &&
                       building->GetSubType() != 8 && building->GetSubType() != 16 && building->GetSubType() != 1) {
                building->CalcScreenPos();
                s32 y = SCREEN(building)->y;
                s32 x = SCREEN(building)->x;
                if (building->blink)
                    building->v1b0 += ms;
                if (building->v1b0 >= steps) {
                    building->v1b0 = 0;
                    CBuilding_StopLowPowerFlicker(building);
                }
                XSprite_DrawAnimFrame(sprite, 8, building->v1b0, x, y + g_HudAnchorOffsetY, 0);
            }
        }
    }
    return 0;
}

// Still a site: not yet built.
static inline bool IsSite(CEntity *entity)
{
    return entity->status == 0 || entity->status == 5;
}

// The ring under a selected entity. Returns the sprites it drew.
s32 cHUD_RenderEntSel(cHUD *hud, P3D *gl, void *batch, CEntity *entity)
{
    if (!entity->IsVisible() || entity->GetSelFrame() >= g_BracketFrame)
        return 0;
    entity->SetSelFrame(g_BracketFrame);
    fixed z = entity->position.z;
    fixed y = entity->position.y;
    fixed x = entity->position.x;
    if (entity->kind == CLASS_BUILDING && IsSite(entity)) {
        x = ((CBuilding *)entity)->crane_pos.x;
        y = ((CBuilding *)entity)->crane_pos.y;
        z = ((CBuilding *)entity)->crane_pos.z;
    }
    gl->glPushMatrix();
    gl->glTranslatex(x, y, z);
    gl->glRotatex(IntToFix(entity->body_angle), 0, FIXED(1), 0);
    s32 frame;
    if (entity->kind == CLASS_UNIT) {
        gl->glMultMatrixx(hud->billboard);
        frame = Level_GetUnitStats(entity->GetSubType(), 0x2c);
        s32 width = Level_GetUnitStats(entity->GetSubType(), 0x1d);
        s32 depth = Level_GetUnitStats(entity->GetSubType(), 0x1e);
        gl->glScalex(IntToFix(width), IntToFix(depth), 0);
    } else {
        if (entity->kind != CLASS_BUILDING) {
            if (entity->kind == 11) {
                switch (((HudModel *)entity->body)->id) {
                case 6:
                case 67:
                case 68:
                case 69:
                case 70:
                case 71:
                    gl->glRotatex(FIXED(45), 0, FIXED(1), 0);
                    break;
                }
            }
            gl->glRotatex(entity->prop_angle, 0, FIXED(1), 0);
        } else {
            gl->glRotatex(((CBuilding *)entity)->facing_yaw, 0, FIXED(1), 0);
        }
        gl->glMultMatrixx(hud->billboard);
        switch (entity->kind) {
        case 0:
        case 2:
            frame = -1;
            break;
        case 11:
            frame = 34;
            break;
        case 10:
            frame = 0;
            break;
        default:
            frame = GetBuildingStat(entity->GetFaction(), entity->GetSubType(), 0x1f);
            break;
        }
        gl->glScalex(0x163332, 0x163332, 0);
    }
    if (frame >= 0) {
        if (entity->GetAllegiance() != 0 && entity->kind != 10)
            frame++;
        XSprite_DrawFrame((cSprite *)g_SpriteTable[7], frame, 0, 0, 0);
    }
    SDKGraphics_flush(batch);
    gl->glPopMatrix();
    s32 drawn = ((SpriteBatch *)batch)->drawn;
    ((SpriteBatch *)batch)->drawn = 0;
    return drawn;
}

bool cHUDData_CanGarrison(cHUDData *selection)
{
    for (s32 i = 0; i < selection->count; i++) {
        CEntity *unit = selection->units[i];
        if (unit->GetAllegiance() == 0 && !(unit->flags & 0x80)) {
            if (Level_GetUnitStats(unit->GetSubType(), 0x1a) & 0x40)
                return true;
        }
    }
    return false;
}

void cHUD_SetState(cHUD *hud, s32 state)
{
    s32 old = hud->state;
    if (old == state)
        return;
    hud->previous_state = old;
    hud->state = state;
    if (old == 5 || old == 6) {
        if (g_CinematicSkipFast) {
            hud->skip_countdown = 32000;
        } else {
            hud->skip_button->SetEnabled(true);
            hud->skip_button->SetVisible(false);
        }
    }
    if (hud->state == 5 || hud->state == 6) {
        if (isIPad())
            hud->skip_button->SetPosition(g_SkipButtonX, hud->state == 5 ? g_SkipButtonCutsceneY : g_SkipButtonY);
        if (!g_RedAlert3->online) {
            hud->skip_button->SetEnabled(true);
            hud->skip_button->SetVisible(true);
        }
        if ((u32)hud->previous_state <= 1 && hud->state == 5)
            g_LevelStoreObject->SaveToLevelStore();
        g_LevelStoreObject->save_allowed = 0;
    } else if ((u32)hud->state <= 1) {
        if (!g_CinematicSkipFast)
            g_LevelStoreObject->save_allowed = 1;
    } else {
        g_LevelStoreObject->save_allowed = 0;
    }
    if (hud->state == 8 || hud->state == 4 || hud->state == 5 || hud->state == 6 || hud->state == 7) {
        hud->menu_button->SetVisible(false);
    } else {
        if (CSceneManager::GetInstance()->camera)
            CSceneManager::GetInstance()->camera->SetState(0);
        hud->menu_button->SetVisible(true);
    }
}

s32 cHUD_AddSlowItem(cHUD *hud, cHUDItem *item)
{
    if (!item)
        return -1;
    return hud->message_list.Push(item);
}

s32 cHUD_AddItem(cHUD *hud, cHUDItem *item)
{
    if (!item)
        return -1;
    return hud->widgets.Push(item);
}

void cHUD_GoDefeat(cHUD *hud, bool quit)
{
    if (g_RedAlert3->online == 1) {
        g_MenuManager->ShowScreen(0, 0);
        g_MenuManager->ShowScreen(0x14, 0);
        g_MenuManager->menu->FindComponent(0x7d1)->Hide();
        if (g_MultiplayerFlag == 1) {
            if (!g_GameOverSent) {
                g_GameOverSent = true;
                if (g_UsageTrackingOn) {
                    if (((HudOpponent *)g_RedAlert3->GetOpponent())->Info()->kind == 1)
                        EA_SdkTrackingCall(0xc35a);
                    else
                        EA_SdkTrackingCall(0xc357);
                }
            }
            ((HudOpponent *)g_RedAlert3->GetOpponent())->Send(NetPacker_EncapsulatePacketGameOver(0));
        } else if (!quit) {
            return;
        }
    }
    if (!g_RedAlert3->online)
        PFile::Delete("level_store.sav", 0);
    MenuManager_RefreshContinue(g_MenuManager);
    cHUD_InitSkipCutScene(hud);
    AudioMessageQuerry_instance()->Enqueue(g_EvaVoiceTable[0x1e], 1, 1);
    s32 count = hud->message_list.getLength();
    for (s32 i = 0; i < count; i++) {
        if (hud->message_list[i]) {
            delete hud->message_list[i];
            hud->message_list[i] = 0;
        }
    }
    g_MenuManager->ShowScreen(0, 0);
    g_MenuManager->ShowScreen(0x14, 0);
    if (g_RedAlert3->online == 1) {
        g_MenuManager->menu->FindComponent(0x7d1)->Hide();
    } else {
        CBaseMenuItem *item = g_MenuManager->menu->FindComponent(0x7d1);
        if (g_ShowNewGame) {
            g_ShowNewGame = false;
            item->Hide();
        } else {
            item->Show();
        }
    }
    g_RedAlert3->SetAppState(5);
}

void cHUD_GoVictory(cHUD *hud, bool quit)
{
    if (g_RedAlert3->online == 1) {
        if (g_MultiplayerFlag == 1) {
            if (!g_GameOverSent) {
                g_GameOverSent = true;
                if (g_UsageTrackingOn) {
                    if (((HudOpponent *)g_RedAlert3->GetOpponent())->Info()->kind == 1)
                        EA_SdkTrackingCall(0xc35a);
                    else
                        EA_SdkTrackingCall(0xc357);
                }
            }
            ((HudOpponent *)g_RedAlert3->GetOpponent())->Send(NetPacker_EncapsulatePacketGameOver(1));
        } else if (!quit) {
            return;
        }
    }
    if (!g_RedAlert3->online)
        PFile::Delete("level_store.sav", 0);
    MenuManager_RefreshContinue(g_MenuManager);
    cHUD_InitSkipCutScene(hud);
    Event_win();
    s32 count = hud->message_list.getLength();
    for (s32 i = 0; i < count; i++) {
        if (hud->message_list[i]) {
            delete hud->message_list[i];
            hud->message_list[i] = 0;
        }
    }
    g_MenuManager->ShowScreen(0, 0);
    switch (g_PlayerFaction) {
    case 1:
        g_MenuManager->ShowScreen(0x18, 0);
        break;
    case 2:
        g_MenuManager->ShowScreen(0x1f, 0);
        break;
    case 0:
        g_MenuManager->ShowScreen(0x13, 0);
        break;
    }
    if (g_RedAlert3->online == 1) {
        g_MenuManager->menu->FindComponent(0x76e)->Disable();
        g_MenuManager->menu->FindComponent(0x76e)->Hide();
        g_MenuManager->menu->FindComponent(0x7d3)->Enable();
        g_MenuManager->menu->FindComponent(0x7d3)->Show();
        g_MenuManager->menu->FindComponent(0x76d)->Hide();
    } else {
        g_MenuManager->menu->FindComponent(0x76d)->Show();
        if (g_LevelIndex == 0xd || g_LevelIndex == 0x12 || g_LevelIndex == 0x17) {
            g_MenuManager->menu->FindComponent(0x76e)->Enable();
            g_MenuManager->menu->FindComponent(0x76e)->Show();
            g_MenuManager->menu->FindComponent(0x7d3)->Enable();
            g_MenuManager->menu->FindComponent(0x7d3)->Show();
        } else {
            g_MenuManager->menu->FindComponent(0x76e)->Disable();
            g_MenuManager->menu->FindComponent(0x76e)->Hide();
            g_MenuManager->menu->FindComponent(0x7d3)->Disable();
            g_MenuManager->menu->FindComponent(0x7d3)->Hide();
        }
    }
    g_RedAlert3->SetAppState(5);
}



cHUDAnimButton *cHUD_CreateAnimButtonHUDItem(void *sprite, s32 frame, s32 alt_frame, s32 open_anim, s32 close_anim, s32 x, s32 y)
{
    cHUDAnimButton *item = new cHUDAnimButton;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->alt_frame = alt_frame;
    item->open_anim = open_anim;
    item->close_anim = close_anim;
    item->sprite = sprite;
    return item;
}

cHUDTouchSurface *cHUD_CreateTouchSurface(s32 x, s32 y, s32 width, s32 height)
{
    cHUDTouchSurface *item = new cHUDTouchSurface;
    item->width = width;
    item->height = height;
    item->x = x;
    item->y = y;
    return item;
}

cHudMsg *cHUD_CreateMsgBoxItem(void *sprite, void *avatars, s32 x, s32 y, s32 style, s32 text, s32 title, s32 portrait,
                               s32 side, s32 phase, s32 kind)
{
    cHudMsg *item = new cHudMsg;
    item->x = x;
    item->y = y;
    item->sprite = sprite;
    item->pad_2c = style;
    item->text = text;
    item->title = title;
    item->style = phase;
    item->v34 = 0;
    item->step = 0;
    item->avatars = avatars;
    item->portrait = portrait;
    item->side = side;
    item->SetKind(kind);
    return item;
}

cHUDPosGauge *cHUD_CreatePosGaugeHUDItem(void *sprite, s32 frame, s32 x, s32 y)
{
    cHUDPosGauge *item = new cHUDPosGauge;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->sprite = sprite;
    return item;
}

cHUDButton *cHUD_CreateButtonHUDItem(void *sprite, s32 frame, s32 alt_frame, s32 x, s32 y)
{
    cHUDButton *item = new cHUDButton;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->alt_frame = alt_frame;
    item->sprite = sprite;
    return item;
}

cHUDItem *cHUD_CreateBasicHUDItem(void *sprite, s32 frame, s32 x, s32 y)
{
    cHUDItem *item = new cHUDItem;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->sprite = sprite;
    return item;
}



PVector3 Utils_ComputeGroupCenter(CEntity **units, s32 count, fixed radius, fixed reach);

bool cHUDData_ComputeGravity(cHUDData *selection)
{
    if (IsBusy(g_Hud))
        return false;
    if (selection->count > 0) {
        selection->camera_offset =
            Utils_ComputeGroupCenter(selection->units, selection->count, FIXED(100), FIXED(256));
        return true;
    }
    return false;
}

// a model that plays once on top of the target; the last of the eight places is never used
void AttachMeshToTarget(cHUDData *data, s32 target, s32 from, s32 mesh)
{
    if (!Level_GetEntity(target))
        return;
    for (s32 i = 0; i < 7; i++) {
        if (data->attached_meshes[i].slot < 0) {
            data->attached_meshes[i].slot = mesh;
            data->attached_meshes[i].target = target;
            data->attached_meshes[i].from = from;
            if (data->attached_meshes[i].model) {
                delete data->attached_meshes[i].model;
                data->attached_meshes[i].model = 0;
            }
            data->attached_meshes[i].model = new CMeshKeyFrameAnimation;
            Instance_SetMesh(data->attached_meshes[i].model, mesh, -1, -1);
            data->attached_meshes[i].model->PlayOnce();
            return;
        }
    }
}

cHUDData::~cHUDData()
{
    for (s32 i = 0; i < 8; i++) {
        if (attached_meshes[i].model) {
            delete attached_meshes[i].model;
            attached_meshes[i].model = 0;
        }
    }
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// a rectangle around three fingers of a scripted demonstration
void Selection_ThreeFingerRect(cHUD *hud, s32 a, s32 b, s32 c)
{
    s32 px = hud->fingers[a].x;
    s32 qx = hud->fingers[b].x;
    s32 rx = hud->fingers[c].x;
    s32 py = hud->fingers[a].y;
    s32 qy = hud->fingers[b].y;
    s32 ry = hud->fingers[c].y;
    cHUDData_SelectByScreen(SELECTION, MIN(MIN(px, qx), rx), MIN(MIN(py, qy), ry),
                                 MAX(MAX(px, qx), rx), MAX(MAX(py, qy), ry));
}

cHUDItem *cHUD::GetHUDItem(s32 list, s32 index)
{
    switch (list) {
    case 0:
        return structures_items[index];
    case 1:
        return infantry_items[index];
    case 2:
        return mechanized_items[index];
    }
    return 0;
}

u16 cHUD::SaveHUDMembersToFile(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *p = (u8 *)PMemCopy(buffer, &pad_4[0], 1);
    p = (u8 *)PMemCopy(p, &pad_4[1], 1);
    p = (u8 *)PMemCopy(p, &drag_rect_shown, 1);
    p = (u8 *)PMemCopy(p, &finger_dropped, 1);
    p = (u8 *)PMemCopy(p, &pad_8, 4);
    p = (u8 *)PMemCopy(p, &pad_c, 1);
    p = (u8 *)PMemCopy(p, &pad_1c, 0xc);
    p = (u8 *)PMemCopy(p, &pad_28, 4);
    p = (u8 *)PMemCopy(p, &letterbox_progress, 4);
    p = (u8 *)PMemCopy(p, &letterbox_mode, 4);
    p = (u8 *)PMemCopy(p, &letterbox_speed, 4);
    p = (u8 *)PMemCopy(p, &retreat_point, 0xc);
    p = (u8 *)PMemCopy(p, &has_retreat_point, 1);
    p = (u8 *)PMemCopy(p, &anim_ms, 4);
    p = (u8 *)PMemCopy(p, &message_ms, 4);
    p = (u8 *)PMemCopy(p, &marker_x, 0xc);
    p = (u8 *)PMemCopy(p, &drop_x, 0xc);
    p = (u8 *)PMemCopy(p, &marker_frame, 4);
    p = (u8 *)PMemCopy(p, &marker_animation, 4);
    p = (u8 *)PMemCopy(p, &marker_time, 4);
    p = (u8 *)PMemCopy(p, &drop_time, 4);
    p = (u8 *)PMemCopy(p, &power_scale, 4);
    p = (u8 *)PMemCopy(p, &hide_arrow, 4);
    p = (u8 *)PMemCopy(p, &unused_284[0], 0x10);
    p = (u8 *)PMemCopy(p, &unused_284[4], 4);
    p = (u8 *)PMemCopy(p, &state, 4);
    p = (u8 *)PMemCopy(p, &drag_start, 8);
    p = (u8 *)PMemCopy(p, &drag_end, 8);
    p = (u8 *)PMemCopy(p, &previous_state, 4);
    u32 hidden = widgets[category_strip]->GetFlags() & 4;
    p = (u8 *)PMemCopy(p, &hidden, 4);
    p = (u8 *)PMemCopy(p, (u8 *)this + 0x2a4, 4);
    s32 length = p - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    crc = Crc16_Update(buffer, length, crc);
    for (s32 i = 0; i < structures_items.getLength(); i++)
        crc = structures_items[i]->Save(stream, crc);
    for (s32 i = 0; i < infantry_items.getLength(); i++)
        crc = infantry_items[i]->Save(stream, crc);
    for (s32 i = 0; i < mechanized_items.getLength(); i++)
        crc = mechanized_items[i]->Save(stream, crc);
    return crc;
}


// no touches on the build strip in these states
static inline bool IsLocked(cHUD *hud)
{
    if (hud->state == 5)
        return true;
    if (hud->state == 8)
        return true;
    if (hud->state == 6)
        return true;
    return false;
}

s32 cHUD::WantDrag(s32 a, s32 b, s32 c, s32 d)
{
    if (IsLocked(this))
        return 0;
    return ((cHUDList *)widgets[build_list])->OnRelease(a, b, c, d);
}

// a double tap: everything of the same kind that is on the screen
void Selection_SelectSameTypeOnScreen(cHUDData *selection, CEntity *like)
{
    if (IsBusy(g_Hud))
        return;
    if (!like->IsVisible())
        return;
    g_ActiveSquad = 0;
    cHUDData_MarkUnSelectAll(selection);
    for (s32 i = 0; i < selection->on_screen_count; i++) {
        CEntity *unit = selection->on_screen[i];
        if (unit->GetAllegiance() == 0 && unit->GetSubType() == like->GetSubType() && unit->kind == like->kind) {
            if (!unit->IsSelected())
                unit->GetSubType();
            unit->SetSelected(true);
        }
    }
}

void HUD_ShowMessage(cHUD *hud, s32 x, s32 y, s32 style, s32 text, s32 title, s32 portrait, s32 side, s32 phase, s32 kind)
{
    void *sprite;
    switch (kind) {
    case 2:
        cHUD_GoVictory(hud, false);
        return;
    case 3:
        cHUD_GoDefeat(hud, false);
        return;
    case 6:
        g_RedAlert3->SetAppState(1);
    case 5:
        for (s32 i = 0; i < hud->message_list.getLength(); i++) {
            if (hud->message_list[i]) {
                delete hud->message_list[i];
                hud->message_list[i] = 0;
            }
        }
    case 0:
    case 1:
        switch (g_PlayerFaction) {
        case 1:
            sprite = g_SpriteTable[0x1b];
            break;
        case 2:
            sprite = g_SpriteTable[0x1c];
            break;
        case 0:
            sprite = g_SpriteTable[0x1a];
            break;
        }
        break;
    case 4:
        sprite = g_SpriteTable[g_PlayerFaction + 0x1a];
        break;
    default:
        sprite = 0;
        break;
    }
    if (g_CinematicSkipFast)
        return;
    if (g_RedAlert3->online == 1) {
        for (s32 i = 0; i < hud->message_list.getLength(); i++) {
            if (hud->message_list[i]) {
                if (hud->message_list[i]->GetKind() == 6)
                    return;
                if (hud->message_list[i]->GetKind() == 5)
                    return;
            }
        }
    }
    cHudMsg *window = cHUD_CreateMsgBoxItem(sprite, g_SpriteTable[1], x, y, style, text, title, portrait, side, phase, kind);
    hud->message_list.Push(window);
    cHUD_SetState(hud, 4);
}

s32 cHUD_RenderLines(cHUD *hud, P3D *gl)
{
    void *batch = g_App->data->batch;
    gl->glDepthMask(false);
    SDKGraphics_ReInitGL(batch);
    if (hud->state != 5 && hud->state != 8) {
        s32 count = SELECTION->count;
        for (s32 i = 0; i < count; i++) {
            CEntity *unit = SELECTION->units[i];
            if (unit->GetAllegiance() != 0)
                continue;
            if (unit->GetTarget() < 0) {
                if (unit->kind == CLASS_UNIT) {
                    if (unit->status == STATUS_MOVE)
                        RenderLine(gl, &unit->position, &unit->move_start, 0, 0xff, 0, 0x7f);
                } else if (unit->kind == CLASS_BUILDING && unit->status != 5) {
                    PVector3 rally = *((CBuilding *)unit)->GetRallyPos();
                    PVector3 away = rally - unit->position;
                    if (away.LengthSqrSafe() > IntToFix(5))
                        RenderLine(gl, &unit->position, &rally, 0, 0xff, 0xff, 0x7f);
                }
            } else {
                CEntity *target = Level_GetEntity(unit->GetTarget());
                if (target) {
                    if (unit->GetAction() == ORDER_ENTER_GARRISON)
                        RenderLine(gl, &unit->position, &target->position, 0, 0xff, 0, 0x7f);
                    else
                        RenderLine(gl, &unit->position, &target->position, 0xff, 0, 0, 0x7f);
                }
            }
        }
    }
    gl->glDepthMask(true);
    return 0;
}

// The baked shadows of everything on the screen and everything remembered under the fog, one layer at a time.
void DrawEntityShadows(cHUD *hud, P3D *gl, bool ground)
{
    for (s32 i = 0; i < g_SelectionManager->on_screen_count; i++) {
        CEntity *entity = g_SelectionManager->on_screen[i];
        if ((ground && entity->layer == 0) || (!ground && entity->layer != 0)) {
            if (entity->kind == CLASS_BUILDING) {
                if (!IsSite(entity)) {
                    HudShadow *shadow = g_ShadowModels[entity->faction * 17 + entity->type];
                    if (shadow) {
                        gl->glPushMatrix();
                        gl->glTranslatex(entity->position.x, entity->position.y, entity->position.z);
                        gl->glRotatex(IntToFix(entity->body_angle), 0, FIXED(1), 0);
                        shadow->Draw(gl, 0, 1);
                        gl->glPopMatrix();
                    }
                }
            } else if (entity->kind == CLASS_UNIT) {
                HudShadow *shadow = g_ShadowModels[51 + entity->GetSubType()];
                if (shadow) {
                    gl->glPushMatrix();
                    fixed x = entity->position.x;
                    fixed y = entity->position.y;
                    fixed z = entity->position.z;
                    if (entity->IsAirUnit())
                        y -= IntToFix(Level_GetUnitStats(entity->GetSubType(), 0x29));
                    gl->glTranslatex(x, y, z);
                    gl->glRotatex(IntToFix(entity->body_angle), 0, FIXED(1), 0);
                    shadow->Draw(gl, 0, 1);
                    gl->glPopMatrix();
                }
            }
        }
    }
    for (s32 i = 0; i < g_SelectionManager->remembered_count; i++) {
        CEntity *entity = g_SelectionManager->on_screen[128 + i];
        if ((ground && entity->layer == 0) || (!ground && entity->layer != 0)) {
            if (entity->kind == CLASS_BUILDING) {
                if (!IsSite(entity)) {
                    HudShadow *shadow = g_ShadowModels[entity->faction * 17 + entity->type];
                    if (shadow) {
                        gl->glPushMatrix();
                        gl->glTranslatex(entity->position.x, entity->position.y, entity->position.z);
                        gl->glRotatex(IntToFix(entity->body_angle), 0, FIXED(1), 0);
                        shadow->Draw(gl, 0, 1);
                        gl->glPopMatrix();
                    }
                }
            } else if (entity->kind == CLASS_UNIT) {
                HudShadow *shadow = g_ShadowModels[51 + entity->type];
                if (shadow) {
                    gl->glPushMatrix();
                    fixed x = entity->position.x;
                    fixed y = entity->position.y;
                    fixed z = entity->position.z;
                    if (entity->IsAirUnit())
                        y -= IntToFix(Level_GetUnitStats(entity->GetSubType(), 0x29));
                    gl->glTranslatex(x, y, z);
                    gl->glRotatex(IntToFix(entity->body_angle), 0, FIXED(1), 0);
                    shadow->Draw(gl, 0, 1);
                    gl->glPopMatrix();
                }
            }
        }
    }
}

void cHUD_EnterTutorial(cHUD *hud, bool shown)
{
    if (hud->state == 6) {
        cHUD_SetState(hud, 1);
        return;
    }
    cHUD_SetState(hud, 6);
    hud->hand_shown = shown;
    hud->hand_x = g_ScreenWidth >> 1;
    hud->hand_y = g_ScreenHeight >> 1;
    hud->structures_open = 0;
    if (hud->category_strip >= 0)
        hud->widgets[hud->category_strip]->Open();
    if (hud->build_list >= 0)
        hud->widgets[hud->build_list]->Close();
}

void HUD_EndPlacementMode(cHUD *hud)
{
    CSceneManager::GetInstance()->world->terrain->show_footprints = 0;
    g_DbgTerrainShadeMode = 0;
    hud->mode = 0;
    hud->mode_armed = false;
}

void cHUD::ResetForLevelEnd()
{
    if (build_list >= 0)
        widgets[build_list]->Close();
    for (s32 i = 0; i < 48; i++)
        SELECTION->beams[i].age = -1;
    for (s32 i = 0; i < 4; i++) {
        SELECTION->radar_pings[i].age = -1;
        SELECTION->radar_pings[i].animation = -1;
    }
    for (s32 i = 0; i < 3; i++)
        SELECTION->super_weapon_slots[i].id = -1;
    mode = -1;
    g_DbgTerrainShadeMode = 0;
}

void HUD_PlacementAbort(cHUD *hud)
{
    if (hud->mode != 8)
        return;
    if (!CSceneManager::GetInstance()->world)
        return;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (!terrain)
        return;
    RefundBuilding(hud->placement->GetItemType(), 0);
    hud->mode = -1;
    g_DbgTerrainShadeMode = 0;
    terrain->show_footprints = 0;
}

void cHUD_SelectRegion(cHUD *hud, s32 x0, s32 y0, s32 x1, s32 y1)
{
    hud->tutorial_step = 0;
    if (!hud->drag_rect_shown) {
        hud->drag_rect_shown = true;
        hud->drag_start.x = x0;
        hud->drag_start.y = y0;
    }
    hud->drag_end.x = x0;
    hud->drag_end.y = y0;
    hud->point_x = x1;
    hud->point_y = y1;
    hud->tutorial_mode = 1;
    hud->hand_anim = 1;
    hud->step_count = 0x14;
    hud->target_x = x1;
    hud->target_y = y1;
}

void HUD_HintOff(cHUD *hud)
{
    HUD_HandleModeTap(hud, 0, 0, 0, 0, 0);
    hud->tutorial_mode = -1;
}

// Both this and cHUDData_SelectByGroup are called on the selection manager, not on the HUD.
static inline void LookFrom(CCamera *camera, PVector3 eye) { camera->eye = eye; camera->dirty = true; }

void cHUD::FocusSelection()
{
    if (!cHUDData_ComputeGravity((cHUDData *)this))
        return;
    CCamera *camera = CSceneManager::GetInstance()->camera;
    PVector3 along = camera->forward;
    LookFrom(camera, ((cHUDData *)this)->camera_offset - Vec16_16_Scale(along, FixDiv(camera->zoom_height, Abs(along.y))));
}

void cHUDData_SelectByGroup(cHUDData *selection, s32 squad)
{
    if (g_Hud->state == 5)
        return;
    if (g_Hud->state == 8)
        return;
    if (g_ActiveSquad != squad) {
        cHUDData_MarkUnSelectAll(selection);
        Level_Group_Select(squad);
    } else {
        Level_Group_Select(g_ActiveSquad);
        ((cHUD *)selection)->FocusSelection();
    }
}

PVector3 Vec16_16_Negate(const PVector3 &v);
void PVector3_Cross(PVector3 *result, const PVector3 *a, const PVector3 *b);
void Utils_GetTM(const PVector3 *direction, const PVector3 *up, PMatrix3D *matrix);
void SDKGraphics_SetOffsets(void *batch, s32 width, s32 height, s32 x, s32 y);
void SDKGraphics_ResetOffsets(void *batch);
struct WidgetRect { s32 x0, x1, y0, y1; };
WidgetRect XSprite_RectFrame(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags);

// Stretches a sprite of the beam sheet from one point to the other, facing the camera. Returns the triangles drawn.
s32 cHUD_LineSprite(cHUD *hud, P3D *gl, SpriteBatch *batch, const PVector3 *from, const PVector3 *to, fixed width, s32 step,
              s32 animation, s32 frame)
{
    WidgetRect bounds = XSprite_RectFrame((cSprite *)g_SpriteTable[9], frame, 0, 0, 0);
    PVector3 along = *from - *to;
    fixed length = along.LengthSafe();
    along /= length;
    PVector3 view = CSceneManager::GetInstance()->camera->forward;
    view.Normalize2();
    PVector3 side;
    PVector3_Cross(&side, &along, &view);
    side.Normalize2();
    PVector3 up;
    PVector3_Cross(&up, &side, &along);
    SDKGraphics_SetOffsets(batch, bounds.x1 - bounds.x0, bounds.y1 - bounds.y0, 0, 0);
    gl->glPushMatrix();
    gl->glTranslatex(from->x, from->y, from->z);
    PMatrix3D matrix;
    matrix.SetIdentity();
    side = Vec16_16_Negate(side);
    Utils_GetTM(&side, &up, &matrix);
    matrix.MultiplyGL(gl);
    gl->glScalex(FixDiv(length, FIXED(2)), width, FIXED(1));
    XSprite_DrawAnimFrame((cSprite *)g_SpriteTable[9], animation, step, 0, 0, 0);
    SDKGraphics_flush(batch);
    gl->glPopMatrix();
    SDKGraphics_ResetOffsets(batch);
    s32 drawn = batch->drawn;
    batch->drawn = 0;
    return drawn;
}

cHUDGauge *cHUD_CreateGaugeHUDItem(void *sprite, s32 frame, s32 x, s32 y)
{
    cHUDGauge *item = new cHUDGauge;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->sprite = sprite;
    return item;
}

static inline bool Inside(const WidgetRect *rect, s32 x, s32 y)
{
    if (x < rect->x0)
        return false;
    if (x > rect->x1)
        return false;
    if (y < rect->y0)
        return false;
    if (y > rect->y1)
        return false;
    return true;
}
void cHUD_DoDrop(cHUD *hud, s32 x, s32 y)
{
    for (s32 group = 0; group < 3; group++) {
        cHUDButton *tab = hud->squad_tabs[group];
        s32 state = tab->GetState();
        s32 left = hud->marker_x - 0x28;
        const WidgetRect *rect = state != 1 ? (WidgetRect *)((u8 *)tab + 0x24)
                                            : (WidgetRect *)hud->squad_anim_tabs[group]->alt_touch;
        if (left < 5)
            left = 5;
        if (Inside(rect, left, y - 0x23)) {
            hud->squad_tabs[group]->SetPressed(true);
            s32 count = SELECTION->count;
            for (s32 i = 0; i < count; i++) {
                CEntity *unit = SELECTION->units[i];
                if (unit->kind == CLASS_UNIT) {
                    Squad_RemoveUnit(unit);
                    Level_Group_Add(unit, group + 1);
                    cHUDData_SelectByGroup(SELECTION, group + 1);
                    hud->drop = hud->marker;
                    hud->finger_dropped = true;
                    hud->drop_time = 0;
                    hud->pad_4[0] = 0;
                }
            }
            return;
        }
    }
}

// Which things the level has switched off, one bit per building, unit or super weapon.
struct LevelLimits { u8 pad_0[0xd8]; u32 buildings_off; u32 units_off[2]; s32 weapons_off; };
extern LevelLimits *g_CurrentLevelInfo;
struct HudAnimState {                   // how far a button's opening or closing animation is
    u8 pad_0[0x84];
    s32 step;                           // 0x84
    u8 pad_88[0xa0 - 0x88];
    s32 open_anim, close_anim;          // 0xa0
};
class CTextManager { public: static TextStr *getString(s32 id, TextStr *to); };
extern CTextManager *g_TextManager;
extern WidgetRect g_FrameBounds;
extern s32 g_PlayerEconomy, g_PlayerPowerUsed, g_ScriptCameraSpeed;
extern Objective g_Objectives[];
extern s32 g_ObjectiveCount;
extern u32 g_SquadCounters[];           // which kinds of unit a squad holds, one bit each; then how many of each
extern s32 g_SquadCounts1[], g_SquadCounts2[], g_SquadCounts3[];
extern s32 g_EjectSlotLayoutA, g_Hud_f712c, g_SuperWeaponButtonLayoutX, g_SuperWeaponButtonLayoutY, g_Hud_4e186c;
extern s32 g_Hud_4e1a20, g_Hud_4e1a24, g_Hud_4e1a28, g_Hud_4e1918, g_Hud_4e1914, g_Hud_4e1a3c, g_Hud_4e1a40, g_Hud_4e1a44;
extern s32 g_Hud_4e1a30, g_Hud_4e1a34, g_Hud_4e1a4c, g_Hud_4e1a50, g_Hud_4e1a54;
extern const FingerPoint ZERO2;
extern "C" int sprintf(char *to, const char *format, ...);
extern "C" double sqrt(double v);
void SDKUtils_setGraphics(void *batch);
void CTextManager_SetCurrentFont(CTextManager *manager, u32 style);
s32 SDKUtils_getCurrentLanguage();
s32 SDKUtils_getLineSize();
TextStr *SDKString_replaceFirst(TextStr *text, s32 number);
TextStr *SDKString_concat(TextStr *a, TextStr *b);
void SDKUtils_wrapString(TextStr *text, s16 *lines, s32 width, u16 mark);
void SDKUtils_drawSubString(TextStr *text, s32 from, s32 count, s32 x, s32 y, s32 flags);
void CTextManager_DrawText(CTextManager *manager, TextStr *text, s32 x, s32 y, s32 flags);
void CTextManager_DrawText(CTextManager *manager, s32 id, s32 x, s32 y, s32 flags);
void SpriteBatch_ResetMode(void *batch);
void SDKGraphics_drawLine(void *batch, s32 x0, s32 y0, s32 x1, s32 y1, s32 blend);
s32 XSprite_GetAnimLength(void *sprite, s32 animation);
void XSprite_DrawArcModule(cSprite *sprite, s32 module, s32 x, s32 y, s32 transform, s32 degrees);
void Sprite_DrawMinimapPicture(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags, s32 a);
s32 XSprite_GetAnimFrameXOff(void *sprite, s32 animation, s32 step);
s32 XSprite_GetAnimFrameYOff(void *sprite, s32 animation, s32 step);
WidgetRect XSprite_RectFrame(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags);
void Beam_Update(cHUD *hud, P3D *gl, void *batch, s32 steps);
void UpdateAttachedMeshes(cHUD *hud, P3D *gl);
void cHUDData_AddSWeapon(cHUDData *selection, s32 type);
void cHUDData_RemSWeapon(cHUDData *selection, s32 slot);
void CTerrainEOS_PutBuildingBlueprintOnConstructionMap(Terrain *terrain, const PVector3 &at, s32 a);
void CCamera_GetRayPoint(CCamera *camera, s32 x, s32 y, PVector3 *at);
bool CSceneManager_RayHit(CSceneManager *scene, const PVector3 &from, const PVector3 &direction, fixed range, u32 mask, PickHit *hit);
s32 CTerrainEOS_RenderHUDFOW(HudFogMesh *fog, P3D *gl, s32 a, s32 b);
void cHUD_RenderEntBar(cHUD *hud, P3D *gl, CEntity *entity, bool target);
void HUD_DrawObjectiveMarkers(cHUD *hud, P3D *gl, Objective *objective);
void SDKGraphics_fill_rect(void *batch, s32 x, s32 y, s32 width, s32 height);
void cHUD_RenderFadeInOut(cHUD *hud, P3D *gl, void *batch, s32 ms);
void cHUDData_UpdateBlips(cHUDData *data, s32 ms, void *sprite);

#define ABS(a) ((a) < 0 ? -(a) : (a))

static inline __attribute__((always_inline)) void Batch_SetScreenMode(SpriteBatch *batch)
{
    if (!batch->screen_mode) {
        s32 x = batch->saved_origin_x;
        batch->origin_y = batch->saved_origin_y;
        batch->origin_x = x;
        batch->scale_x = batch->saved_scale_x;
        batch->screen_mode = true;
    }
}
static inline s32 Batch_TakeDrawn(SpriteBatch *batch)
{
    s32 drawn = batch->drawn;
    batch->drawn = 0;
    return drawn;
}
static inline __attribute__((always_inline)) void Batch_SetColour(SpriteBatch *batch, u8 r, u8 g, u8 b, u8 a)
{
    u32 wanted = b | g << 8 | r << 16 | a << 24;
    if (batch->colour != wanted) {
        SDKGraphics_flush(batch);
        batch->colour = wanted;
    }
}

struct MapPoint {
    s32 x, y;
    MapPoint() {}
    MapPoint(s32 x_, s32 y_) : x(x_), y(y_) {}
};
static inline MapPoint operator-(const MapPoint &a, const MapPoint &b)
{
    return MapPoint(a.x - b.x, a.y - b.y);
}
static inline s32 HandSpeed(s32 steps) { return steps * 2; }
static inline s32 length(const MapPoint &v) { return ABS(v.x) + ABS(v.y); }
#define Offset(a, b, c, d) MapPoint(a, b) - MapPoint(c, d)

static inline void LimitTo(s32 &value, s32 most)
{
    if (value > most)
        value = most;
}

// The whole in-game screen, once a frame. Returns the triangles drawn.
s32 cHUD::Render(P3D *gl)
{
    static s32 s_idle_step, s_page_step;
    if (skip_draw) {
        skip_draw = false;
        return 0;
    }
    cSprite *sprite = (cSprite *)g_SpriteTable[7];
    cSprite *hand_sprite = (cSprite *)g_SpriteTable[10];

    // the scale of the power meter grows and shrinks in steps of a quarter
    s32 most = MAX(g_PlayerEconomy, g_PlayerPowerUsed);
    if (power_scale <= most)
        power_scale = (s32)(power_scale * 1.25f);
    else if (most > 0 && (float)most < power_scale * 0.75f && power_scale > 1000)
        power_scale = (s32)(power_scale * 0.75f);
    power_meter->SetParam(1, power_scale);
    power_meter->SetParam(2, g_PlayerEconomy);
    power_arrow->SetParam(1, power_scale);
    power_arrow->SetParam(2, g_PlayerPowerUsed);
    repair_button->SetVisible(false);
    sell_button->SetVisible(false);
    hint_widget->SetVisible(false);

    SpriteBatch *batch = (SpriteBatch *)g_App->data->batch;
    gl->glDepthMask(false);
    SDKUtils_setGraphics(batch);
    Batch_SetScreenMode(batch);
    SDKGraphics_ReInitGL(batch);
    s32 steps = anim_ms / 50;
    anim_ms %= 50;
    LimitTo(steps, 5);
    cHUDData_UpdateBlips(SELECTION, steps, hand_sprite);
    s_idle_step += steps;
    if (XSprite_GetAnimLength(sprite, 0) <= s_idle_step)
        s_idle_step = 0;
    s32 now = state;
    gl->glDepthMask(true);
    gl->glEnable(0xb71);
    gl->glDepthFunc(0x203);
    Beam_Update(this, gl, batch, steps);
    UpdateAttachedMeshes(this, gl);
    gl->glDisable(0xb71);
    gl->glDepthMask(false);
    SDKGraphics_ReInitGL(batch);
    gl->glMatrixMode(0x1701);
    gl->glLoadIdentity();
    gl->glMatrixMode(0x1700);
    gl->glLoadIdentity();

    switch (now) {
    case 7:
        cHUD_RenderPower(this, gl, steps);
        break;
    case 4: {                           // a message window
        s32 count = message_list.getLength();
        s32 message_steps = message_ms / 50;
        message_ms %= 50;
        for (s32 i = 0; i < count; i++) {
            if (message_list[i])
                message_list[i]->Render(gl, message_steps);
        }
        break;
    }
    case 5:                             // a cutscene
    case 8:
        cHUD_RenderPower(this, gl, steps);
        cHUD_RenderMovieStripes(this, gl, batch);
        break;
    default: {
        if (g_RedAlert3->screen == 3) {
            return Batch_TakeDrawn(batch);
        }
        s32 i, count;
        cSprite *power_sprite, *weapon_sprite;
        s32 shown;
        // the power meter shows only while the minimap is open
        if (minimap_border->GetState() == 0) {
            power_meter->SetVisible(true);
            power_arrow->SetVisible(true);
        } else {
            power_meter->SetVisible(false);
            power_arrow->SetVisible(false);
        }
        if (drag_rect_shown) {
            s32 swap, left, top, right, bottom;
            left = drag_start.x;
            right = drag_end.x;
            top = drag_start.y;
            bottom = drag_end.y;
            if (left > right) {
                swap = left;
                left = right;
                right = swap;
            }
            if (top > bottom) {
                swap = top;
                top = bottom;
                bottom = swap;
            }
            gl->glColor4x(0x10000, 0, 0, 0x10000);
            {
                PVector3 zero(0, 0, 0);
                RenderLine(gl, &zero, &zero, 0, 0xff, 0, 0x7f);
            }
            SDKGraphics_ReInitGL(batch);
            SpriteBatch_ResetMode(batch);
            Batch_SetColour(batch, 0, 0xff, 0, 0xff);
            SDKGraphics_drawLine(batch, left, top, right, top, 0);
            SDKGraphics_drawLine(batch, right, top, right, bottom, 0);
            SDKGraphics_drawLine(batch, right, bottom, left, bottom, 0);
            SDKGraphics_drawLine(batch, left, bottom, left, top, 0);
            left--;
            top--;
            right++;
            bottom++;
            SDKGraphics_drawLine(batch, left, top, right, top, 0);
            SDKGraphics_drawLine(batch, right, top, right, bottom, 0);
            SDKGraphics_drawLine(batch, right, bottom, left, bottom, 0);
            SDKGraphics_drawLine(batch, left, bottom, left, top, 0);
            SDKGraphics_flush(batch);
            gl->glEnable(0xde1);
        }
        for (i = 0; i < g_ObjectiveCount; i++) {
            if (g_Objectives[i].state == 1)
                HUD_DrawObjectiveMarkers(this, gl, &g_Objectives[i]);
        }

        // the bars over what is selected, and over the targets of the player's units
        count = SELECTION->count;
        XSprite_SetGraphics(batch);
        for (i = 0; i < count; i++) {
            CEntity *unit = SELECTION->units[i];
            if (unit->kind != CLASS_UNIT && unit->kind != CLASS_BUILDING && unit->kind != 10 && unit->kind != 9
                && unit->kind != 11)
                continue;
            if (unit->kind == CLASS_BUILDING && unit->status == 5)
                continue;
            {
                cHUD_RenderEntBar(this, gl, unit, false);
                if (unit->GetAllegiance() == 0) {
                    s32 slot = unit->GetTarget();
                    if (slot >= 0) {
                        CEntity *target = Level_GetEntity(slot);
                        if (target)
                            cHUD_RenderEntBar(this, gl, target, true);
                    }
                }
            }
        }
        cHUD_RenderPower(this, gl, steps);
        SDKGraphics_flush(batch);

        // the controls; a build list that is open comes last
        count = widgets.getLength();
        for (i = 0; i < count; i++) {
            if (build_list == i && widgets[i]->GetState() == 0)
                continue;
            widgets[i]->Render(gl, steps);
            if (i == count - 1 && widgets[build_list]->GetState() == 0)
                widgets[build_list]->Render(gl, steps);
        }

        // the squad buttons: which kinds of unit are in the squad and how many of each
        for (s32 i = 0; i < 3; i++) {
            s32 squad = i + 1;
            if (g_SquadCounters[squad] && (squad_tabs[i]->GetState() == 0 || squad_tabs[i]->GetState() == 1)) {
                s32 shift;
                if (g_ActiveSquad == squad) {
                    if (g_SquadCounters[squad] & 1)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 60, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    if (g_SquadCounters[squad] & 2)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 61, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    if (g_SquadCounters[squad] & 4)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 62, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    if (squad_flash_mask[i]) {
                        if (squad_flash_mask[i] & 1)
                            XSprite_DrawAnimFrame((cSprite *)squad_tabs[i]->sprite, 26, squad_flash_step[i],
                                                squad_tabs[i]->x, squad_tabs[i]->y, 0);
                        if (squad_flash_mask[i] & 2)
                            XSprite_DrawAnimFrame((cSprite *)squad_tabs[i]->sprite, 27, squad_flash_step[i],
                                                squad_tabs[i]->x, squad_tabs[i]->y, 0);
                        if (squad_flash_mask[i] & 4)
                            XSprite_DrawAnimFrame((cSprite *)squad_tabs[i]->sprite, 28, squad_flash_step[i],
                                                squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    }
                    shift = 0;
                } else {
                    if (g_SquadCounters[i + 1] & 1)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 57, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    if (g_SquadCounters[i + 1] & 2)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 58, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    if (g_SquadCounters[i + 1] & 4)
                        XSprite_DrawFrame((cSprite *)squad_tabs[i]->sprite, 59, squad_tabs[i]->x, squad_tabs[i]->y, 0);
                    shift = -4;
                }
                s32 x1, y1, x2, y2, x3, y3;
                if (isIPad()) {
                    x1 = 82;
                    y1 = 20;
                    x2 = 56;
                    y2 = 50;
                    x3 = 28;
                    y3 = 20;
                } else {
                    x1 = 41;
                    y1 = 10;
                    x2 = 28;
                    y2 = 25;
                    x3 = 14;
                    y3 = 10;
                }
                if (g_SquadCounters[i + 1] & 1) {
                    s32 style = batch->text_style;
                    CTextManager_SetCurrentFont(g_TextManager, 0x10);
                    char digits[8];
                    sprintf(digits, "%ix", g_SquadCounts2[i + 1]);
                    TextStr number(digits);
                    CTextManager_DrawText(g_TextManager, &number, shift + squad_tabs[i]->x + x1, y1 + squad_tabs[i]->y, 10);
                    batch->text_style = style;
                }
                if (g_SquadCounters[i + 1] & 2) {
                    s32 style = batch->text_style;
                    CTextManager_SetCurrentFont(g_TextManager, 0x10);
                    char digits[8];
                    sprintf(digits, "%ix", g_SquadCounts3[i + 1]);
                    TextStr number(digits);
                    CTextManager_DrawText(g_TextManager, &number, shift + squad_tabs[i]->x + x2, y2 + squad_tabs[i]->y, 10);
                    batch->text_style = style;
                }
                if (g_SquadCounters[i + 1] & 4) {
                    s32 style = batch->text_style;
                    CTextManager_SetCurrentFont(g_TextManager, 0x10);
                    char digits[8];
                    sprintf(digits, "%ix", g_SquadCounts1[i + 1]);
                    TextStr number(digits);
                    CTextManager_DrawText(g_TextManager, &number, shift + squad_tabs[i]->x + x3, y3 + squad_tabs[i]->y, 10);
                    batch->text_style = style;
                }
            }
            if (squad_flash_mask[i]) {
                squad_flash_step[i] += steps;
                if (squad_flash_step[i] > 7) {
                    squad_flash_mask[i] = 0;
                    squad_flash_step[i] = 0;
                }
            }
        }

        // the powers of the selected units
        select_all_button->SetState(0);
        power_sprite = (cSprite *)g_SpriteTable[11];
        XSprite_SetGraphics(batch);
        if (SELECTION->count > 0 && SELECTION->units[0]->GetAllegiance() == 0) {
            s32 offset = retreat_button->vc4(4) ? -g_EjectSlotLayoutA : 0;
            for (i = 0; i < 5; i++) {
                s32 frame = SELECTION->powers[i].id;
                if (!((s32)SELECTION->powers_shown >> i & 1)) {
                    offset -= g_EjectSlotLayoutA;
                } else {
                    if (mode == 5 && mode_arg == frame)
                        frame++;
                    s32 x, y, inset;
                    if (isIPad()) {
                        x = SELECTION->powers[i].x0;
                        y = SELECTION->powers[i].y0;
                        inset = 2;
                    } else {
                        x = SELECTION->powers[i].x0 + 8 + offset;
                        y = g_Hud_f712c;
                        inset = 0;
                    }
                    if (SELECTION->powers[i].id == 75) {
                        if (SELECTION->powers[i].wait > 0) {
                            float part = (10000 - SELECTION->powers[i].wait) / 10000.0f;
                            part *= 360.0f;
                            XSprite_DrawFrame(power_sprite, frame, x, y, 0);
                            s32 margin = isIPad() ? 6 : 3;
                            XSprite_DrawArcModule(power_sprite, 45, inset + x + margin, margin + y, 0, (s32)part);
                        } else {
                            XSprite_DrawFrame(power_sprite, frame + 1, x, y, 0);
                        }
                    } else {
                        XSprite_DrawFrame(power_sprite, frame, x, g_Hud_f712c, 0);
                    }
                    if (SELECTION->powers[i].tooltip_ms > 0)
                        order_buttons[1]->RenderToolTip(gl, SELECTION->powers[i].x0 + 8 + offset, SELECTION->powers[i].y0,
                                                      SELECTION->powers[i].title, SELECTION->powers[i].tooltip_faction,
                                                      SELECTION->powers[i].tooltip_type);
                }
            }
        }

        // what follows the finger: the marker, the selection dragged to a squad, a building not yet on the map
        if (marker_frame == 2)
            XSprite_DrawAnimFrame(sprite, marker_animation, marker_time, marker_x, marker_y, 0);
        if (pad_4[0]) {
            s32 i, animation = 1;
            s32 x = marker_x - 40;
            s32 y = marker_y - 35;
            if (x < 5)
                x = 5;
            for (i = 0; i < 3; i++) {
                const WidgetRect *r = (WidgetRect *)((u8 *)squad_tabs[i] + 0x24);
                if (squad_tabs[i]->GetState() == 1)
                    r = (WidgetRect *)squad_anim_tabs[i]->alt_touch;
                if (Inside(r, x, y)) {
                    animation = 2;
                    break;
                }
            }
            drop_time += steps;
            if (XSprite_GetAnimLength(sprite, animation) <= drop_time)
                drop_time = 0;
            XSprite_DrawAnimFrame(sprite, animation, drop_time, x, y, 0);
        }
        if (pad_4[1]) {
            if (placement) {
                s32 x = marker_x - 40;
                s32 y = marker_y - 35;
                if (x < 5)
                    x = 5;
                placement->RenderLitFrameAt(gl, x, y);
            }
        } else if (finger_dropped) {
            drop_time += steps;
            if (XSprite_GetAnimLength(sprite, 3) <= drop_time) {
                finger_dropped = false;
            } else {
                s32 x = drop_x - 40;
                s32 y = drop_y - 35;
                if (x < 5)
                    x = 5;
                XSprite_DrawAnimFrame(sprite, 3, drop_time, x, y, 0);
            }
        }
        if (marker_frame) {
            marker_time += steps;
            if (XSprite_GetAnimLength(sprite, marker_animation) <= marker_time) {
                marker_frame = 0;
                marker_time = 0;
            }
        }

        // the super weapons
        weapon_sprite = (cSprite *)g_SpriteTable[12];
        XSprite_SetGraphics(batch);
        shown = 3;
        for (i = 0; i < 3; i++)
            if (SELECTION->super_weapon_slots[i].id < 0) {
                shown = i;
                break;
            }
        if (shown) {
            s32 left = g_ScreenWidth / 2 - g_SuperWeaponButtonLayoutY * shown / 2;
            for (i = 0; i < shown; i++) {
                if (SELECTION->super_weapon_slots[i].id < 0)
                    break;
                s32 x = left + g_SuperWeaponButtonLayoutY * i;
                s32 ready_steps = XSprite_GetAnimLength(weapon_sprite, SELECTION->super_weapon_slots[i].id);
                SELECTION->super_weapon_slots[i].x0 = x;
                SELECTION->super_weapon_slots[i].x1 = x + g_Hud_4e186c;
                if (SELECTION->super_weapon_slots[i].charge < SELECTION->super_weapon_slots[i].wait) {
                    XSprite_DrawFrame(weapon_sprite, SELECTION->super_weapon_slots[i].id, x, g_SuperWeaponButtonLayoutX, 0);
                    s32 dx, dy;
                    if (!isIPad())
                        dx = dy = 0;
                    else {
                        dx = g_PlayerFaction == 1 ? 2 : 4;
                        dy = g_PlayerFaction == 1 ? 0 : 2;
                    }
                    XSprite_DrawArcModule(weapon_sprite, 4, x - dx, g_SuperWeaponButtonLayoutX - dy, 0,
                                         (s32)((float)SELECTION->super_weapon_slots[i].charge / (float)SELECTION->super_weapon_slots[i].wait
                                               * 360.0f));
                } else {
                    if (SELECTION->super_weapon_slots[i].charge < ready_steps + SELECTION->super_weapon_slots[i].wait)
                        SELECTION->super_weapon_slots[i].charge += steps;
                    s32 step = SELECTION->super_weapon_slots[i].charge - SELECTION->super_weapon_slots[i].wait;
                    if (step < ready_steps)
                        XSprite_DrawAnimFrame(weapon_sprite, SELECTION->super_weapon_slots[i].id, step, x,
                                            g_SuperWeaponButtonLayoutX, 0);
                    else if (mode == 4)
                        XSprite_DrawFrame(weapon_sprite, SELECTION->super_weapon_slots[i].id + 3, x, g_SuperWeaponButtonLayoutX, 0);
                    else
                        XSprite_DrawFrame(weapon_sprite, SELECTION->super_weapon_slots[i].id, x, g_SuperWeaponButtonLayoutX, 0);
                }
                if (SELECTION->super_weapon_slots[i].tooltip_ms > 0)
                    order_buttons[1]->RenderToolTip(gl, x, g_SuperWeaponButtonLayoutX, SELECTION->super_weapon_slots[i].title,
                                                  SELECTION->super_weapon_slots[i].tooltip_faction,
                                                  SELECTION->super_weapon_slots[i].tooltip_type);
            }
            if (!(g_SelectionManager->owner_flags[0] & 0x80) || g_CurrentLevelInfo->weapons_off >> g_PlayerFaction & 1) {
                cHUDData_RemSWeapon(SELECTION, 0);
                if (mode == 4) {
                    g_Hud->mode = -1;
                    g_DbgTerrainShadeMode = 0;
                    marker_frame = 0;
                }
            }
        } else {
            bool on = SELECTION->owner_flags[0] & 0x80 && !(g_CurrentLevelInfo->weapons_off >> g_PlayerFaction & 1);
            if (on)
                cHUDData_AddSWeapon(SELECTION, g_PlayerFaction);
        }

        if (SELECTION->countdown > 0) {
            SpriteBatch *text_batch = (SpriteBatch *)g_App->data->batch;
            s32 style = text_batch->text_style;
            CTextManager_SetCurrentFont(g_TextManager, 0x80);
            s32 seconds = SELECTION->countdown / 1000;
            char clock[128];
            sprintf(clock, "%02i : %02i", seconds / 60, seconds % 60);
            TextStr *time = new TextStr(clock);
            s32 up;
            if (isIPad())
                up = SDKUtils_getCurrentLanguage() == 5 ? -15 : -28;
            else
                up = -15;
            CTextManager_DrawText(g_TextManager, time, g_ScreenWidth / 2, up + g_Hud_4e1a20, 0x12);
            delete time;
            text_batch->text_style = style;
        }
        SDKGraphics_flush(batch);

        // the minimap: covered by black while it opens and closes
        if (minimap_border->GetState() == 2) {
            s32 animation = ((HudAnimState *)minimap_border)->open_anim;
            s32 step = ((HudAnimState *)minimap_border)->step;
            s32 dx = XSprite_GetAnimFrameXOff(minimap_border->sprite, animation, step);
            s32 dy = XSprite_GetAnimFrameYOff(minimap_border->sprite, animation, step);
            if (g_SpriteTable[29])
                Sprite_DrawMinimapPicture((cSprite *)g_SpriteTable[29], 0, dx + g_Hud_f7134, dy + g_MinimapViewportX, 0, 0);
            XSprite_RectFrame((cSprite *)g_SpriteTable[29], 0, dx + g_Hud_f7134, dy + g_MinimapViewportX, 0);
            batch->text_style = 9;
            ((Graphics *)batch)->setColor(0xae000000);
            SDKGraphics_fill_rect(batch, g_FrameBounds.x0, g_FrameBounds.y0, g_FrameBounds.x1 - g_FrameBounds.x0,
                               g_FrameBounds.y1 - g_FrameBounds.y0);
            batch->text_style = 0;
        } else if (minimap_border->GetState() == 3) {
            s32 animation = ((HudAnimState *)minimap_border)->close_anim;
            s32 step = ((HudAnimState *)minimap_border)->step;
            s32 dx = XSprite_GetAnimFrameXOff(minimap_border->sprite, animation, step);
            s32 dy = XSprite_GetAnimFrameYOff(minimap_border->sprite, animation, step);
            if (g_SpriteTable[29])
                Sprite_DrawMinimapPicture((cSprite *)g_SpriteTable[29], 0, dx + g_Hud_f7134, dy + g_MinimapViewportX, 0, 0);
            XSprite_RectFrame((cSprite *)g_SpriteTable[29], 0, dx + g_Hud_f7134, dy + g_MinimapViewportX, 0);
            batch->text_style = 9;
            ((Graphics *)batch)->setColor(0xae000000);
            SDKGraphics_fill_rect(batch, g_FrameBounds.x0, g_FrameBounds.y0, g_FrameBounds.x1 - g_FrameBounds.x0,
                               g_FrameBounds.y1 - g_FrameBounds.y0);
            batch->text_style = 0;
        } else if (minimap_border->GetState() == 0) {
            Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
            CCamera *camera = CSceneManager::GetInstance()->camera;
            if (g_SpriteTable[29])
                Sprite_DrawMinimapPicture((cSprite *)g_SpriteTable[29], 0, g_Hud_f7134, g_MinimapViewportX, 0, 0);
            SDKGraphics_flush(batch);
            if (SELECTION->fog)
                CTerrainEOS_RenderHUDFOW((HudFogMesh *)terrain, gl, 0, 0);
            camera->SetFrustum(((HudCameraAngle *)camera)->GetFar(), 0);
            gl->glViewport(0, 0, g_ScreenWidth, g_ScreenHeight);
            SDKGraphics_ReInitGL(batch);
            gl->glMatrixMode(0x1701);
            gl->glLoadIdentity();
            gl->glMatrixMode(0x1700);
            gl->glLoadIdentity();
                fixed left = IntToFix(terrain->play_x0);
                fixed top = IntToFix(terrain->play_z0);
                fixed width = IntToFix(terrain->play_x1) - left;
                fixed height = IntToFix(terrain->play_z1) - top;
                fixed larger = MAX(width, height);
                fixed map_width = FixMul(FixDiv(width, larger), IntToFix(g_Hud_f71b8));
                fixed map_height = FixMul(FixDiv(height, larger), IntToFix(g_Hud_f71a0));
                PVector3 from = ((HudCamera *)camera)->seen_from;
                PVector3 to = ((HudCamera *)camera)->seen_to;
                {
                    PVector3 zero(0, 0, 0);
                    RenderLine(gl, &zero, &zero, 0, 0xff, 0, 0x7f);
                }
                SDKGraphics_ReInitGL(batch);
                if (width && height) {
                    HUD_DrawMinimapBlips(this, -1, true, width, height, left, top, map_width, map_height);
                    HUD_DrawMinimapBlips(this, 1, false, width, height, left, top, map_width, map_height);
                    HUD_DrawMinimapBlips(this, 0, false, width, height, left, top, map_width, map_height);
                    HUD_DrawMinimapBlips(this, 2, false, width, height, left, top, map_width, map_height);
                    s32 i;
                    for (i = 0; i < 4; i++) {
                        if (SELECTION->radar_pings[i].age < 0)
                            break;
                        cHUD_RenderRadarBlip(this, width, height, &SELECTION->radar_pings[i].at, SELECTION->radar_pings[i].age,
                                           SELECTION->radar_pings[i].animation);
                    }
                    // what the camera sees, at least 5 pixels wide and high and never past the right or lower edge
                    ((Graphics *)batch)->setColor(0xffff00);
                    s32 x0, y0;
                    fixed margin_x = (IntToFix(g_Hud_f71b8) - map_width) / 2;
                    fixed margin_y = (IntToFix(g_Hud_f71a0) - map_height) / 2;
                    fixed ax = margin_x + FixMul(map_width, FixDiv(from.x - left, width));
                    fixed ay = margin_y + FixMul(map_height, FixDiv(from.z - top, height));
                    x0 = FixToInt(ax);
                    x0 += g_Hud_f7134;
                    y0 = FixToInt(ay);
                    y0 += g_MinimapViewportX;
                    s32 w = FixToInt(margin_x + FixMul(map_width, FixDiv(to.x - left, width))) + g_Hud_f7134 - x0;
                    w = MAX(w, 5);
                    s32 over = x0 - g_Hud_f7134 - g_Hud_f71b8 + w;
                    if (over > 0)
                        x0 -= over;
                    s32 h = FixToInt(margin_y + FixMul(map_height, FixDiv(to.z - top, height))) + g_MinimapViewportX - y0;
                    h = MAX(h, 5);
                    over = y0 - g_MinimapViewportX - g_Hud_f71a0 + h;
                    if (over > 0)
                        y0 -= over;
                    SDKGraphics_flush(batch);
                    gl->Rectangle(x0, y0, w, h, 0xffff00, 0);
                    SDKGraphics_flush(batch);
                    SDKGraphics_ReInitGL(batch);
                    s32 frame = minimap_border->frame;
                    minimap_border->frame = 48;
                    minimap_border->Render(gl, 0);
                    minimap_border->frame = frame;
                }
            if (text && !(widgets[hide_arrow]->GetFlags() & 4)) {
                SpriteBatch *text_batch = (SpriteBatch *)g_App->data->batch;
                s32 style = text_batch->text_style;
                CTextManager_SetCurrentFont(g_TextManager, 0x10);
                text = CTextManager::getString(6, (TextStr *)text);
                TextStr *money = SDKString_replaceFirst((TextStr *)text, g_PlayerMoney);
                if (isIPad() && SDKUtils_getCurrentLanguage() == 5)
                    CTextManager_DrawText(g_TextManager, money, g_Hud_4e1a24, g_Hud_4e1a28 + 11, 10);
                else
                    CTextManager_DrawText(g_TextManager, money, g_Hud_4e1a24, g_Hud_4e1a28, 10);
                delete money;
                text_batch->text_style = style;
            }

            // the messages, the oldest at the bottom
            s32 events = SELECTION->event_ring.v08;
            if (events > 0) {
                SpriteBatch *text_batch = (SpriteBatch *)g_App->data->batch;
                s32 style = text_batch->text_style;
                CTextManager_SetCurrentFont(g_TextManager, 0x10);
                s32 i, y = g_Hud_4e1918;
                s32 line_height = g_Hud_4e1a3c;
                if (SDKUtils_getCurrentLanguage() == 5)
                    line_height = g_Hud_4e1a40;
                for (i = 0; i < events; i++) {
                    HudMessage *message = &((HudMessage *)SELECTION->event_ring.data)[(i + SELECTION->event_ring.v0c)
                                                                                      & SELECTION->event_ring.v10];
                    if (message->name >= 0) {
                        TextStr *words = CTextManager::getString(message->name, 0);
                        TextStr *name = CTextManager::getString(message->text, 0);
                        TextStr *joined = SDKString_concat(name, words);
                        if (joined) {
                            s16 lines[64];
                            SDKUtils_wrapString(joined, lines, g_Hud_4e1a44, '|');
                            y -= lines[0] * line_height;
                            for (s32 line = 1; line <= lines[0]; line++) {
                                y += line_height;
                                SDKUtils_drawSubString(joined, lines[line], lines[line + 1] - lines[line], g_Hud_4e1914, y, 2);
                            }
                            y -= lines[0] * line_height;
                            delete joined;
                        }
                        delete name;
                        delete words;
                    } else {
                        TextStr *words = CTextManager::getString(message->text, 0);
                        if (words) {
                            s16 lines[64];
                            SDKUtils_wrapString(words, lines, g_Hud_4e1a44, '|');
                            y -= lines[0] * line_height;
                            for (s32 line = 1; line <= lines[0]; line++) {
                                y += line_height;
                                SDKUtils_drawSubString(words, lines[line], lines[line + 1] - lines[line], g_Hud_4e1914, y, 2);
                            }
                            y -= lines[0] * line_height;
                            delete words;
                        }
                    }
                }
                text_batch->text_style = style;
            }
        }
        break;
    }
    }

    // the tutorial's page: the hand that shows what to do, and the bar with its text
    if (state == 6) {
        SDKGraphics_ReInitGL(batch);
        FingerPoint p, move;
        switch (tutorial_mode) {
        case 0:                         // to a control, and tap it
            if (hand_anim >= 0) {
                if (XSprite_GetAnimLength(hand_sprite, hand_anim) <= tutorial_step) {
                    tutorial_mode = -1;
                } else {
                    MapPoint at;
                    if (tutorial_target) {
                        at.x = tutorial_target->x;
                        at.y = tutorial_target->y;
                    } else {
                        at.x = target_x;
                        at.y = target_y;
                    }
                    MapPoint d = at - MapPoint(hand_x, hand_y);
                    if (length(d) > 10) {
                        if (steps > 0) {
                            hand_x += d.x / (steps + 2);
                            hand_y += d.y / (steps + 2);
                        }
                        if (hand_shown)
                            XSprite_DrawFrame(hand_sprite, 11, hand_x, hand_y, 0);
                    } else {
                        if (tutorial_step == step_count && tutorial_target)
                            tutorial_target->DoAction();
                        if (tutorial_target) {
                            hand_x = tutorial_target->x;
                            hand_y = tutorial_target->y;
                            XSprite_DrawAnimFrame(hand_sprite, hand_anim, tutorial_step, hand_x, hand_y, 0);
                            tutorial_step += steps;
                        } else if (hand_shown) {
                            XSprite_DrawFrame(hand_sprite, 11, hand_x, hand_y, 0);
                        }
                    }
                }
            }
            break;
        case 7:                         // three fingers and the rectangle around them
            {
                s32 bx, cx, ax, ay, by, cy;
                ax = fingers[0].x;
                bx = fingers[1].x;
                cx = fingers[2].x;
                ay = fingers[0].y;
                by = fingers[1].y;
                cy = fingers[2].y;
                drag_start.y = MIN(MIN(ay, by), cy);
                drag_start.x = MIN(MIN(ax, bx), cx);
                drag_rect_shown = true;
                drag_end.y = MAX(MAX(ay, by), cy);
                drag_end.x = MAX(MAX(ax, bx), cx);
            }
            for (s32 i = 0; i < 3; i++) {
                if (finger_b[i] != -1 && finger_a[i] != -1)
                    XSprite_DrawFrame((cSprite *)g_SpriteTable[finger_a[i]], finger_b[i], fingers[i].x, fingers[i].y, 0);
            }
            break;
        case 1:                         // drag a rectangle
            if (step_count >= 0) {
                MapPoint d;
                d = Offset(drag_start.x, drag_start.y, hand_x, hand_y);
                if (length(d) > 10) {
                    if (steps > 0) {
                        hand_x += d.x / (steps + 2);
                        hand_y += d.y / (steps + 2);
                    }
                    if (hand_shown)
                        XSprite_DrawFrame(hand_sprite, 11, hand_x, hand_y, 0);
                } else {
                    float t = (float)tutorial_step / (float)step_count;
                    p.x = (s32)((float)drag_start.x + (float)(point_x - drag_start.x) * t);
                    p.y = (s32)((float)drag_start.y + (float)(point_y - drag_start.y) * t);
                    drag_end = p;
                    if (hand_anim >= 0) {
                        s32 step = (s32)((float)XSprite_GetAnimLength(hand_sprite, hand_anim) * t);
                        XSprite_DrawAnimFrame(hand_sprite, hand_anim, step, p.x, p.y, 0);
                    }
                    tutorial_step += steps;
                    if (tutorial_step >= step_count) {
                        HUD_HandleModeTap(this, 0, 0, 0, 0, 0);
                        tutorial_mode = -1;
                        hand_y = p.y;
                        hand_x = p.x;
                    }
                }
            }
            break;
        case 6: {                       // move the map, or drag a building onto it
            MapPoint d = Offset(target_x, target_y, hand_x, hand_y);
            if (length(d) <= 10) {
                tutorial_mode = -1;
                move.x = 0;
                move.y = 0;
            } else if (g_Hud->mode == 8) {
                if (steps > 0) {
                    move.x = d.x / (steps + 4);
                    move.y = d.y / (steps + 4);
                    hand_x += move.x;
                    hand_y += move.y;
                }
            } else {
                MapPoint way(target_x - pad_1fc[0], target_y - pad_1fc[1]);
                float length = (float)sqrt((double)(way.x * way.x + way.y * way.y));
                if (length > 0.0f) {
                    float along_x = way.x / length, along_y = way.y / length;
                    along_x = along_x * HandSpeed(steps);
                    along_y = along_y * HandSpeed(steps);
                    move.x = (s32)along_x;
                    move.y = (s32)along_y;
                    if (steps > 0) {
                        hand_x += d.x / (steps + 4);
                        hand_y += d.y / (steps + 4);
                    }
                } else {
                    move.x = 0;
                    move.y = 0;
                }
            }
            if (g_Hud->mode == 8) {
                CCamera *camera = CSceneManager::GetInstance()->camera;
                PVector3 point;
                CCamera_GetRayPoint(camera, pad_1fc[0], pad_1fc[1], &point);
                PVector3 ray = point - PVector3(camera->eye);
                PVector3 from = camera->eye;
                CCamera_GetRayPoint(camera, hand_x - 40, hand_y - 35, &point);
                ray = point - PVector3(camera->eye);
                ray.Normalize2();
                PickHit hit;
                if (CSceneManager_RayHit(CSceneManager::GetInstance(), from, ray, FIXED(300), 5, &hit)) {
                    CTerrainEOS_PutBuildingBlueprintOnConstructionMap(CSceneManager::GetInstance()->world->terrain, hit.at, g_Hud->pad_8);
                    g_Hud->pad_c = true;
                    g_Hud->pad_1c.x = IntToFix(FixToInt(hit.at.x));
                    g_Hud->pad_1c.y = hit.at.y;
                    g_Hud->pad_1c.z = IntToFix(FixToInt(hit.at.z));
                    g_Hud->pad_28 = hit.layer;
                }
                if (hand_x < 50)
                    camera->PanAlongRight(FixMul(IntToFix(g_ScriptCameraSpeed), g_FrameDtSeconds));
                else if (hand_x > g_ScreenWidth - 50)
                    camera->PanAlongRight(FixMul(-IntToFix(g_ScriptCameraSpeed), g_FrameDtSeconds));
                if (hand_y < 50)
                    camera->PanAlongForward(FixMul(IntToFix(g_ScriptCameraSpeed), g_FrameDtSeconds));
                else if (hand_y > g_ScreenHeight - 50)
                    camera->PanAlongForward(FixMul(-IntToFix(g_ScriptCameraSpeed), g_FrameDtSeconds));
                camera->ClampCamera();
                if (tutorial_mode < 0)
                    HUD_HandleModeTap(this, g_Hud->pad_1c.x, g_Hud->pad_1c.y, g_Hud->pad_1c.z, g_Hud->pad_28, 0);
            } else {
                CSceneManager::GetInstance()->camera->AccumulateDrag(move, true);
            }
            if (hand_anim >= 0) {
                XSprite_GetAnimLength(hand_sprite, hand_anim);
                XSprite_DrawAnimFrame(hand_sprite, hand_anim, tutorial_step, hand_x, hand_y, 0);
            } else {
                XSprite_DrawFrame(hand_sprite, 11, hand_x, hand_y, 0);
            }
            break;
        }
        case 4: {                       // scroll the build list
            FingerPoint by = ZERO2;
            by.y = steps * 5;
            cHUD_Scroll(this, by);
            tutorial_scroll -= steps * 5;
            if (tutorial_scroll <= 0)
                tutorial_mode = -1;
            break;
        }
        case 5: {
            FingerPoint by = ZERO2;
            tutorial_scroll -= steps * 5;
            by.y = -(steps * 5);
            cHUD_Scroll(this, by);
            if (tutorial_scroll <= 0)
                tutorial_mode = -1;
            break;
        }
        case 2: {
            float t = (float)tutorial_step / (float)step_count;
            s32 count = XSprite_GetAnimLength(hand_sprite, hand_anim);
            XSprite_DrawAnimFrame(hand_sprite, hand_anim, (s32)((float)count * t), target_x, target_y, 0);
            tutorial_step += steps;
            if (tutorial_step >= step_count)
                tutorial_mode = -1;
            break;
        }
        case 3: {                       // as 2, and stays at its end
            float t = (float)tutorial_step / (float)step_count;
            s32 count = XSprite_GetAnimLength(hand_sprite, hand_anim);
            XSprite_DrawAnimFrame(hand_sprite, hand_anim, (s32)((float)count * t), target_x, target_y, 0);
            tutorial_step += steps;
            if (tutorial_step >= step_count)
                tutorial_step = step_count - 1;
            break;
        }
        default:
            if (hand_shown)
                XSprite_DrawFrame(hand_sprite, 11, hand_x, hand_y, 0);
            break;
        }
        s32 page_steps = XSprite_GetAnimLength(hand_sprite, 2);
        gl->glDisable(0xde1);
        gl->glColor4x(0, 0, 0, 0x10000);
        SDKGraphics_fillRect(batch, 0, 0, g_Hud_4e1a30, g_Hud_4e1a34, 0);
        XSprite_DrawAnimFrame(hand_sprite, 2, s_page_step, g_Hud_4e1a4c, g_Hud_4e1a50, 0);
        SpriteBatch *text_batch = (SpriteBatch *)g_App->data->batch;
        s32 style = text_batch->text_style;
        CTextManager_SetCurrentFont(g_TextManager, 4);
        SDKUtils_getLineSize();
        CTextManager_DrawText(g_TextManager, 52, 0, g_Hud_4e1a54, 0x40);
        text_batch->text_style = style;
        s_page_step += steps;
        if (s_page_step >= page_steps)
            s_page_step = 0;
    }
    skip_button->Render(gl, steps);
    cHUD_RenderFadeInOut(this, gl, batch, steps);
    SDKGraphics_flush(batch);
    gl->glDepthMask(true);
    return Batch_TakeDrawn(batch);
}

#define DELETE_ONE(p)   \
    do {                \
        if (p) {        \
            delete p;   \
            p = 0;      \
        }               \
    } while (0)

#define DELETE_ALL(list, count)            \
    for (s32 i = 0; i < count; i++) {      \
        DELETE_ONE(list[i]);               \
    }

cHUD::~cHUD()
{
    DELETE_ONE(skip_button);
    DELETE_ONE(markers[0]);
    DELETE_ONE(markers[1]);
    DELETE_ONE(markers[2]);
    s32 count = widgets.getLength();
    DELETE_ALL(widgets, count);
    count = category_buttons.getLength();
    DELETE_ALL(category_buttons, count);
    count = structures_items.getLength();
    DELETE_ALL(structures_items, count);
    count = infantry_items.getLength();
    DELETE_ALL(infantry_items, count);
    count = mechanized_items.getLength();
    DELETE_ALL(mechanized_items, count);
    count = message_list.getLength();
    DELETE_ALL(message_list, count);
    DELETE_ONE(order_buttons[0]);
    DELETE_ONE(order_buttons[1]);
    DELETE_ONE(order_buttons[2]);
    DELETE_ONE(order_buttons[3]);
    DELETE_ONE(((TextStr *&)text));
    DELETE_ONE(widget_14c);
}

cHUDContainer *cHUD_CreateContainerHUDItem(void *sprite, s32 frame, s32 alt_frame, s32 open_anim, s32 close_anim, s32 x, s32 y)
{
    cHUDContainer *item = new cHUDContainer;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->alt_frame = alt_frame;
    item->open_anim = open_anim;
    item->close_anim = close_anim;
    item->sprite = sprite;
    return item;
}

cHUD::cHUD()
    : v04(false), v05(false), drag_rect_shown(false), finger_dropped(false), pad_8(-1), pad_c(false), text(0),
      message_list(2, 10), order_button_0(0), order_button_1(0), order_button_2(0), order_button_3(0), letterbox_mode(-2),
      retreat_point(ZERO), has_retreat_point(false), widgets(10, 10), category_buttons(3, 1), structures_items(16, 16),
      infantry_items(16, 16), mechanized_items(16, 16), minimap_border(0), minimap_surface(0), power_meter(0),
      power_arrow(0), menu_button(0), skip_button(0), hint_widget(0), countdown_widget(0), widget_14c(0), anim_ms(0),
      message_ms(0), billboard_ready(false), marker_frame(0), marker_animation(0), marker_time(0), mode_armed(false),
      mode(0), placement(0), drop_time(0), power_scale(1000), tutorial_mode(-1), state(1), build_list(-1),
      category_strip(-1), structures_open(0), hide_arrow(-1), skip_draw(false), skip_countdown(0), v2a4(0)
{
    for (s32 i = 0; i < 5; i++)
        marker_buttons[i] = 0;
    markers[0] = new CMeshKeyFrameAnimation;
    markers[1] = new CMeshKeyFrameAnimation;
    markers[2] = new CMeshKeyFrameAnimation;
    for (s32 i = 0; i < 3; i++) {
        finger_a[i] = -1;
        finger_b[i] = -1;
    }
}

void cHUD::Create()
{
    if (g_Hud) {
        delete g_Hud;
        g_Hud = 0;
    }
    if (g_SelectionManager) {
        delete SELECTION;
        g_SelectionManager = 0;
    }
    cHUD *hud = new cHUD;
    g_Hud = hud;
    cHUDData *data = new cHUDData;
    g_SelectionManager = (CSelectionManager *)data;
}

cHUDList *cHUD_CreateListHUDItem(void *sprite, s32 frame, s32 alt_frame, s32 open_anim, s32 close_anim, s32 x, s32 y)
{
    cHUDList *item = new cHUDList;
    item->x = x;
    item->y = y;
    item->frame = frame;
    item->alt_frame = alt_frame;
    item->open_anim = open_anim;
    item->close_anim = close_anim;
    item->sprite = sprite;
    return item;
}

extern s32 g_SquadTabStep, g_SquadTabTop, g_HudSquadTabAltWidth, g_EjectSlotLayoutB, g_Hud_f7144, g_Hud_f7148,
    g_Hud_f7154, g_Hud_f7160, g_Hud_f716c, g_Hud_f7178, g_Hud_f717c, g_Hud_f7180, g_Hud_f7184, g_Hud_f7188,
    g_Hud_f7194, g_Hud_f71b0, g_Hud_f71b4, g_Hud_f71c0, g_Hud_f71d0, g_Hud_f71d4, g_Hud_f71d8, g_Hud_f71e0,
    g_Hud_f71ec, g_Hud_f71f8, g_Hud_f7208, g_Hud_f720c, g_Hud_f7210, g_Hud_f7214, g_Hud_f7218, g_Hud_f721c,
    g_Hud_f7234, g_Hud_f7240, g_Hud_f7244, g_Hud_f7248, g_Hud_f726c, g_Hud_f7274, g_Hud_f7284, g_Hud_f7294,
    g_Hud_f7298, g_Hud_f72a0, g_Hud_f72b8, g_Hud_f72cc, g_Hud_f72d0, g_Hud_f72d8, g_Hud_f72dc, g_Hud_f72e0,
    g_Hud_f72e4;
extern s32 g_UnitPrerequisites[][2];          // by unit type; single player, online

// The widgets of a level's HUD and, for the player's side, one button for each thing that can be trained or built.
// A button's properties: 5 cost, 6 name, 7 what must stand first, 11 its place in the list, 12 the list
// (0 structures, 1 infantry, 2 vehicles). Generated from the original's one long function, then edited.
void cHUD_InitBuildingItems(cHUD *hud)
{
    s32 n = 0, i = 0;
    hud->letterbox_mode = -2;
    void *sprite_a = (void *)g_SpriteTable[6], *sprite_b = (void *)g_SpriteTable[11], *sprite_c = (void *)g_SpriteTable[7];
    s32 strip;
    s32 drag_frame, drag_alt, add_frame, add_alt;
    for (s32 k = 0; k < hud->widgets.getLength(); k++) {
        if (hud->widgets[k]) {
            delete hud->widgets[k];
            hud->widgets[k] = 0;
        }
    }
    hud->widgets.Clear();
    for (s32 k = 0; k < hud->category_buttons.getLength(); k++) {
        if (hud->category_buttons[k]) {
            delete hud->category_buttons[k];
            hud->category_buttons[k] = 0;
        }
    }
    hud->category_buttons.Clear();
    for (s32 k = 0; k < hud->infantry_items.getLength(); k++) {
        if (hud->infantry_items[k]) {
            delete hud->infantry_items[k];
            hud->infantry_items[k] = 0;
        }
    }
    hud->infantry_items.Clear();
    for (s32 k = 0; k < hud->mechanized_items.getLength(); k++) {
        if (hud->mechanized_items[k]) {
            delete hud->mechanized_items[k];
            hud->mechanized_items[k] = 0;
        }
    }
    hud->mechanized_items.Clear();
    for (s32 k = 0; k < hud->structures_items.getLength(); k++) {
        if (hud->structures_items[k]) {
            delete hud->structures_items[k];
            hud->structures_items[k] = 0;
        }
    }
    hud->structures_items.Clear();
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_c, 23, 23, 0, 0));
    hud->repair_button = (cHUDButton *)hud->widgets[n];
    hud->repair_button->SetIcons(4, -1);
    hud->repair_button->SetAction(10, -1, 14, -1);
    hud->repair_button->SetParam(13, 0x273);
    hud->repair_button->SetParam(14, 0x272);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_c, 25, 25, 0, 0));
    hud->sell_button = (cHUDButton *)hud->widgets[n];
    hud->sell_button->SetAction(11, -1, -1, -1);
    hud->sell_button->SetParam(13, 0x271);
    hud->sell_button->SetParam(14, 0x270);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_c, -1, -1, 0, 0));
    hud->hint_widget = hud->widgets[n];
    hud->hint_widget->SetAction(0, -1, -1, -1);
    n = cHUD_AddItem(hud, cHUD_CreateBasicHUDItem(sprite_b, 60, g_ScreenWidth / 2, g_Hud_f717c));
    hud->countdown_widget = hud->widgets[n];
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_b, 41, 41, 0, 0));
    hud->marker_buttons[0] = (cHUDButton *)hud->widgets[n];
    hud->marker_buttons[0]->SetAction(-1, -1, -1, -1);
    hud->marker_buttons[0]->SetVisible(0);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_b, 42, 42, 0, 0));
    hud->marker_buttons[1] = (cHUDButton *)hud->widgets[n];
    hud->marker_buttons[1]->SetAction(-1, -1, -1, -1);
    hud->marker_buttons[1]->SetVisible(0);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_b, 43, 43, 0, 0));
    hud->marker_buttons[2] = (cHUDButton *)hud->widgets[n];
    hud->marker_buttons[2]->SetAction(-1, -1, -1, -1);
    hud->marker_buttons[2]->SetVisible(0);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_b, 44, 44, 0, 0));
    hud->marker_buttons[3] = (cHUDButton *)hud->widgets[n];
    hud->marker_buttons[3]->SetAction(-1, -1, -1, -1);
    hud->marker_buttons[3]->SetVisible(0);
    n = hud->widgets.Push(cHUD_CreateButtonHUDItem(sprite_b, 45, 45, 0, 0));
    hud->marker_buttons[4] = (cHUDButton *)hud->widgets[n];
    hud->marker_buttons[4]->SetAction(-1, -1, -1, -1);
    hud->marker_buttons[4]->SetVisible(0);
    hud->menu_button = cHUD_CreateButtonHUDItem((void *)g_SpriteTable[0x6], 56, 56, g_Hud_f72dc + 57, g_Hud_f71d0);
    hud->menu_button->SetAction(17, -1, -1, -1);
    hud->menu_button->SetParam(13, 0x263);
    hud->menu_button->SetParam(14, 0x262);
    hud->menu_button->SetParam(15, 3);
    cHUD_AddItem(hud, hud->menu_button);
    if (hud->skip_button) {
        delete hud->skip_button;
        hud->skip_button = 0;
    }
    hud->skip_button = cHUD_CreateButtonHUDItem((void *)g_SpriteTable[0x12], 74, 75, g_Hud_f71c0, g_Hud_f72b8);
    hud->skip_button->SetAction(18, -1, -1, -1);
    hud->skip_button->SetEnabled(1);
    hud->skip_button->SetVisible(0);
    n = cHUD_AddItem(hud, cHUD_CreateListHUDItem(sprite_a, 11, -1, 3, 2, g_Hud_f7188, g_Hud_f71b4));
    hud->widgets[n]->SetState(1);
    hud->widgets[n]->SetAction(-1, -1, -1, -1);
    hud->widgets[n]->SetArea(g_Hud_f72cc, g_Hud_f7154, g_Hud_f7234, g_Hud_f71ec);
    ((cHUDButton *)hud->widgets[n])->SetInputRect(g_Hud_f716c, g_Hud_f7214, g_Hud_f7298, g_Hud_f7294);
    hud->build_list = n;
    strip = cHUD_AddItem(hud, cHUD_CreateContainerHUDItem(sprite_a, 0, -1, 25, 24, 0, 0));
    hud->category_strip = strip;
    hud->widgets[strip]->Attach(hud->widgets[hud->build_list]);
    i = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_a, 52, 54, 23, 22, 0, 0));
    hud->hide_arrow = i;
    hud->widgets[i]->Attach(hud->widgets[strip]);
    ((cHUDButton *)hud->widgets[i])->SetInputRect(g_Hud_f7284, g_Hud_f7194, g_Hud_f720c, g_Hud_f726c);
    ((cHUDButton *)hud->widgets[i])->SetClosedInputRect(g_Hud_f7284, g_Hud_f7194, g_Hud_f720c, g_Hud_f726c);
    hud->widgets[i]->SetParam(13, 0x269);
    hud->widgets[i]->SetParam(14, 0x268);
    hud->widgets[i]->SetParam(15, 3);
    i = hud->category_buttons.Push(cHUD_CreateButtonHUDItem(sprite_a, 1, 2, g_ScreenWidth, g_Hud_f7248));
    hud->category_buttons[i]->SetAction(1, 0, 2, 0);
    ((cHUDContainer *)hud->widgets[strip])->AddItem(hud->category_buttons[i]);
    hud->category_buttons[i]->SetParam(13, 0x26d);
    hud->category_buttons[i]->SetParam(14, 0x26c);
    hud->category_buttons[i]->SetParam(15, 2);
    i = hud->category_buttons.Push(cHUD_CreateButtonHUDItem(sprite_a, 3, 4, g_ScreenWidth, g_Hud_f72d0));
    hud->mechanized_tab = (cHUDButton *)hud->category_buttons[i];
    hud->category_buttons[i]->SetAction(1, 1, 2, 1);
    ((cHUDContainer *)hud->widgets[strip])->AddItem(hud->category_buttons[i]);
    hud->category_buttons[i]->SetParam(13, 0x26b);
    hud->category_buttons[i]->SetParam(14, 0x26a);
    hud->category_buttons[i]->SetParam(15, 2);
    i = hud->category_buttons.Push(cHUD_CreateButtonHUDItem(sprite_a, 5, 6, g_ScreenWidth, g_Hud_f71b0));
    hud->category_buttons[i]->SetAction(1, 2, 2, 2);
    ((cHUDContainer *)hud->widgets[strip])->AddItem(hud->category_buttons[i]);
    hud->category_buttons[i]->SetParam(13, 0x26f);
    hud->category_buttons[i]->SetParam(14, 0x26e);
    hud->category_buttons[i]->SetParam(15, 2);
    n = cHUD_AddItem(hud, cHUD_CreateGaugeHUDItem(sprite_a, 20, g_Hud_f7178, 0));
    hud->power_meter = hud->widgets[n];
    n = cHUD_AddItem(hud, cHUD_CreatePosGaugeHUDItem(sprite_a, 44, g_Hud_f7218, g_Hud_f7160));
    hud->power_arrow = hud->widgets[n];
    hud->power_arrow->SetParam(3, g_Hud_f72a0);
    hud->minimap_surface = cHUD_CreateTouchSurface(g_Hud_f7134, g_MinimapViewportX, g_Hud_f71b8, g_Hud_f71a0);
    cHUD_AddItem(hud, hud->minimap_surface);
    n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_a, 55, 10, 1, 0, g_ScreenWidth, 0));
    hud->minimap_border = (cHUDButton *)hud->widgets[n];
    ((cHUDButton *)hud->widgets[n])->SetInputRect(g_Hud_f71f8, g_Hud_f7184, g_Hud_f7180, g_Hud_f72e0);
    ((cHUDButton *)hud->widgets[n])->SetClosedInputRect(g_Hud_f7210, g_Hud_f7244, g_Hud_f72e4, g_Hud_f71d8);
    hud->minimap_border->SetParam(13, 0x15f);
    hud->minimap_border->SetParam(14, 0x266);
    hud->minimap_border->SetParam(15, 2);
    if (hud->order_buttons[0]) {
        delete hud->order_buttons[0];
        hud->order_buttons[0] = 0;
    }
    hud->order_buttons[0] = cHUD_CreateAnimButtonHUDItem(sprite_c, 59, 54, 5, 6, 0, 0);
    if (hud->order_buttons[1]) {
        delete hud->order_buttons[1];
        hud->order_buttons[1] = 0;
    }
    hud->order_buttons[1] = cHUD_CreateAnimButtonHUDItem(sprite_c, 80, 81, -1, -1, 0, 0);
    if (hud->order_buttons[2]) {
        delete hud->order_buttons[2];
        hud->order_buttons[2] = 0;
    }
    hud->order_buttons[2] = cHUD_CreateAnimButtonHUDItem(sprite_c, 82, 83, -1, -1, 0, 0);
    if (hud->order_buttons[3]) {
        delete hud->order_buttons[3];
        hud->order_buttons[3] = 0;
    }
    hud->order_buttons[3] = cHUD_CreateAnimButtonHUDItem(sprite_c, 84, 96, -1, -1, 0, 0);
    for (s32 t = 0; t < 3; t++) {
        hud->squad_flash_mask[t] = 0;
        hud->squad_flash_step[t] = 0;
        n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_a, 32 + 3 * t, 34 + 3 * t, t + 4, t + 8, 0, g_SquadTabStep * t + g_SquadTabTop));
        hud->squad_tabs[t] = (cHUDButton *)hud->widgets[n];
        hud->squad_tabs[t]->SetAction(6, t + 1, 6, t + 1);
        hud->squad_tabs[t]->SetInputRect(g_Hud_f7274, g_SquadTabStep * t + g_Hud_f7208, g_Hud_f71d4, g_Hud_f72d8);
        hud->squad_tabs[t]->SetClosedInputRect(g_Hud_f7274, g_SquadTabStep * t + g_Hud_f7208, g_HudSquadTabAltWidth, g_Hud_f72d8);
        hud->squad_tabs[t]->SetIcons(t + 12, t + 16);
        hud->squad_tabs[t]->SetParam(13, 0x255);
        hud->squad_tabs[t]->SetParam(14, t + 0x256);
        hud->squad_tabs[t]->SetParam(15, 1);
    }
    hud->unused_284[0] = -1;
    hud->unused_284[1] = -1;
    hud->unused_284[2] = -1;
    hud->unused_284[3] = -1;
    hud->unused_284[4] = -1;
    switch (g_PlayerFaction) {
    case 1:
        drag_frame = 14;
        drag_alt = 15;
        add_frame = 22;
        add_alt = 23;
        break;
    case 2:
        drag_frame = 61;
        drag_alt = 62;
        add_frame = 63;
        add_alt = 64;
        break;
    default:
        drag_frame = 0;
        drag_alt = 1;
        add_frame = 8;
        add_alt = 9;
        break;
    }
    n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_b, drag_frame, drag_alt, -1, -1, g_Hud_f71e0, g_Hud_f712c));
    hud->drag_select_button = (cHUDButton *)hud->widgets[n];
    hud->widgets[n]->SetAction(13, -1, -1, -1);
    ((cHUDButton *)hud->drag_select_button)->SetInputRect(g_Hud_f71e0, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    ((cHUDButton *)hud->drag_select_button)->SetClosedInputRect(g_Hud_f71e0, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    hud->drag_select_button->SetParam(13, 0x25b);
    hud->drag_select_button->SetParam(14, 0x25a);
    n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_b, 6, 7, -1, -1, g_Hud_f7148, g_Hud_f712c));
    hud->retreat_button = (cHUDButton *)hud->widgets[n];
    hud->retreat_button->SetAction(20, -1, -1, -1);
    ((cHUDButton *)hud->retreat_button)->SetInputRect(g_Hud_f7148, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    ((cHUDButton *)hud->retreat_button)->SetClosedInputRect(g_Hud_f7148, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    hud->retreat_button->SetVisible(1);
    hud->retreat_button->SetParam(13, 0x27d);
    hud->retreat_button->SetParam(14, 0x27c);
    n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_b, add_frame, add_alt, -1, -1, g_Hud_f721c, g_Hud_f712c));
    hud->add_to_squad_button = (cHUDButton *)hud->widgets[n];
    hud->add_to_squad_button->SetAction(15, -1, -1, -1);
    ((cHUDButton *)hud->add_to_squad_button)->SetInputRect(g_Hud_f721c, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    ((cHUDButton *)hud->add_to_squad_button)->SetClosedInputRect(g_Hud_f721c, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    hud->add_to_squad_button->SetParam(13, 0x25d);
    hud->add_to_squad_button->SetParam(14, 0x25c);
    n = cHUD_AddItem(hud, cHUD_CreateAnimButtonHUDItem(sprite_b, 56, 57, -1, -1, g_EjectSlotLayoutB, g_Hud_f712c));
    hud->select_all_button = (cHUDButton *)hud->widgets[n];
    hud->select_all_button->SetAction(19, -1, -1, -1);
    ((cHUDButton *)hud->select_all_button)->SetInputRect(g_EjectSlotLayoutB, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    ((cHUDButton *)hud->select_all_button)->SetClosedInputRect(g_EjectSlotLayoutB, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutA);
    hud->select_all_button->SetVisible(1);
    hud->select_all_button->SetParam(13, 0x261);
    hud->select_all_button->SetParam(14, 0x260);
    sprite_c = (void *)g_SpriteTable[0xd];
    switch (g_PlayerFaction) {
    case 0: {
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 20, 20, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 0, -1, -1);
        hud->infantry_items[n]->SetItemType(20);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(0, 10));
        hud->infantry_items[n]->SetParam(6, 24);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[0][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 18, 18, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 7, -1, -1);
        hud->infantry_items[n]->SetItemType(18);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(7, 10));
        hud->infantry_items[n]->SetParam(6, 29);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[7][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 22, 22, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 24, -1, -1);
        hud->infantry_items[n]->SetItemType(22);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(24, 10));
        hud->infantry_items[n]->SetParam(6, 30);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[24][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 38, 38, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 4, -1, -1);
        hud->infantry_items[n]->SetItemType(36);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(4, 10));
        hud->infantry_items[n]->SetParam(6, 34);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[4][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 36, 36, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 2, -1, -1);
        hud->infantry_items[n]->SetItemType(38);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(2, 10));
        hud->infantry_items[n]->SetParam(6, 33);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[2][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        sprite_c = (void *)g_SpriteTable[0xd];
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 14, 14, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 1, -1, -1);
        hud->mechanized_items[n]->SetItemType(14);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(1, 10));
        hud->mechanized_items[n]->SetParam(6, 27);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[1][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 26, 26, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 15, -1, -1);
        hud->mechanized_items[n]->SetItemType(24);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(15, 10));
        hud->mechanized_items[n]->SetParam(6, 31);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[15][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 16, 16, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 3, -1, -1);
        hud->mechanized_items[n]->SetItemType(16);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(3, 10));
        hud->mechanized_items[n]->SetParam(6, 28);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[3][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 12, 12, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 16, -1, -1);
        hud->mechanized_items[n]->SetItemType(12);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(16, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[16][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 25);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 32, 32, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 17, -1, -1);
        hud->mechanized_items[n]->SetItemType(32);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(17, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[17][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 26);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 34, 34, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 20, -1, -1);
        hud->mechanized_items[n]->SetItemType(34);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(20, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[20][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x246);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 8, 8, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 1, 8, -1);
        hud->structures_items[n]->SetItemType(8);
        hud->structures_items[n]->SetIcons(5, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 1, 16));
        hud->structures_items[n]->SetParam(6, 8);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 1, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 2, 2, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 2, 8, -1);
        hud->structures_items[n]->SetItemType(2);
        hud->structures_items[n]->SetIcons(1, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 2, 16));
        hud->structures_items[n]->SetParam(6, 9);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 2, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 6, 6, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 3, 8, -1);
        hud->structures_items[n]->SetItemType(6);
        hud->structures_items[n]->SetIcons(3, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 3, 16));
        hud->structures_items[n]->SetParam(6, 10);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 3, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 0, 0, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 4, 8, -1);
        hud->structures_items[n]->SetItemType(0);
        hud->structures_items[n]->SetIcons(0, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 4, 16));
        hud->structures_items[n]->SetParam(6, 11);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 4, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 28, 28, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 7, 8, -1);
        hud->structures_items[n]->SetItemType(28);
        hud->structures_items[n]->SetIcons(15, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 7, 16));
        hud->structures_items[n]->SetParam(6, 14);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 7, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 30, 30, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 13, 8, -1);
        hud->structures_items[n]->SetItemType(30);
        hud->structures_items[n]->SetIcons(16, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 13, 16));
        hud->structures_items[n]->SetParam(6, 20);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 13, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 10, 10, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 5, 8, -1);
        hud->structures_items[n]->SetItemType(10);
        hud->structures_items[n]->SetIcons(6, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 5, 16));
        hud->structures_items[n]->SetParam(6, 12);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 5, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 24, 24, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 10, 8, -1);
        hud->structures_items[n]->SetItemType(26);
        hud->structures_items[n]->SetIcons(13, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 10, 16));
        hud->structures_items[n]->SetParam(6, 17);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 10, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 4, 4, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 0, 8, -1);
        hud->structures_items[n]->SetItemType(4);
        hud->structures_items[n]->SetIcons(2, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(0, 0, 16));
        hud->structures_items[n]->SetParam(6, 7);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(0, 0, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        break;
    }
    case 1: {
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 16, 16, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 10, -1, -1);
        hud->infantry_items[n]->SetItemType(16);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(10, 10));
        hud->infantry_items[n]->SetParam(6, 0xa0);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[10][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 14, 14, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 12, -1, -1);
        hud->infantry_items[n]->SetItemType(14);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(12, 10));
        hud->infantry_items[n]->SetParam(6, 0xa3);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[12][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 18, 18, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 9, -1, -1);
        hud->infantry_items[n]->SetItemType(18);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(9, 10));
        hud->infantry_items[n]->SetParam(6, 0xa4);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[9][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 12, 12, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 18, -1, -1);
        hud->infantry_items[n]->SetItemType(12);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(18, 10));
        hud->infantry_items[n]->SetParam(6, 0xa5);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[18][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 38, 38, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 25, -1, -1);
        hud->infantry_items[n]->SetItemType(28);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(25, 10));
        hud->infantry_items[n]->SetParam(6, 0x24a);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[25][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 22, 22, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 13, -1, -1);
        hud->mechanized_items[n]->SetItemType(22);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(13, 10));
        hud->mechanized_items[n]->SetParam(6, 0xa2);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[13][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 34, 34, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 23, -1, -1);
        hud->mechanized_items[n]->SetItemType(30);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(23, 10));
        hud->mechanized_items[n]->SetParam(6, 32);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[23][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 20, 20, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 11, -1, -1);
        hud->mechanized_items[n]->SetItemType(20);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(11, 10));
        hud->mechanized_items[n]->SetParam(6, 0xa1);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[11][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 30, 30, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 22, -1, -1);
        hud->mechanized_items[n]->SetItemType(34);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(22, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[22][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x248);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 24, 24, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 19, -1, -1);
        hud->mechanized_items[n]->SetItemType(24);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(19, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[19][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x247);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 36, 36, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 26, -1, -1);
        hud->mechanized_items[n]->SetItemType(12);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(26, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[26][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x249);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 10, 10, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 1, 8, -1);
        hud->structures_items[n]->SetItemType(10);
        hud->structures_items[n]->SetIcons(5, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 1, 16));
        hud->structures_items[n]->SetParam(6, 0x95);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 1, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 2, 2, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 2, 8, -1);
        hud->structures_items[n]->SetItemType(2);
        hud->structures_items[n]->SetIcons(1, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 2, 16));
        hud->structures_items[n]->SetParam(6, 0x96);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 2, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 8, 8, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 3, 8, -1);
        hud->structures_items[n]->SetItemType(8);
        hud->structures_items[n]->SetIcons(4, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 3, 16));
        hud->structures_items[n]->SetParam(6, 0x97);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 3, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 26, 26, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 4, 8, -1);
        hud->structures_items[n]->SetItemType(26);
        hud->structures_items[n]->SetIcons(0, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 4, 16));
        hud->structures_items[n]->SetParam(6, 0x99);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 4, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 28, 28, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 7, 8, -1);
        hud->structures_items[n]->SetItemType(36);
        hud->structures_items[n]->SetIcons(15, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 7, 16));
        hud->structures_items[n]->SetParam(6, 0x9c);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 7, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 32, 32, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 13, 8, -1);
        hud->structures_items[n]->SetItemType(32);
        hud->structures_items[n]->SetIcons(16, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 13, 16));
        hud->structures_items[n]->SetParam(6, 0x9e);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 13, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 6, 6, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 5, 8, -1);
        hud->structures_items[n]->SetItemType(6);
        hud->structures_items[n]->SetIcons(3, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 5, 16));
        hud->structures_items[n]->SetParam(6, 0x9b);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 5, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 4, 4, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 10, 8, -1);
        hud->structures_items[n]->SetItemType(4);
        hud->structures_items[n]->SetIcons(2, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 10, 16));
        hud->structures_items[n]->SetParam(6, 0x9d);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 10, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 0, 0, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 0, 8, -1);
        hud->structures_items[n]->SetItemType(0);
        hud->structures_items[n]->SetIcons(0, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(1, 0, 16));
        hud->structures_items[n]->SetParam(6, 0x94);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(1, 0, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        break;
    }
    case 2: {
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 20, 20, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 29, -1, -1);
        hud->infantry_items[n]->SetItemType(20);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(29, 10));
        hud->infantry_items[n]->SetParam(6, 0x316);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[29][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 18, 18, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 27, -1, -1);
        hud->infantry_items[n]->SetItemType(18);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(27, 10));
        hud->infantry_items[n]->SetParam(6, 0x318);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[27][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 22, 22, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 30, -1, -1);
        hud->infantry_items[n]->SetItemType(22);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(30, 10));
        hud->infantry_items[n]->SetParam(6, 0x317);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[30][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 38, 38, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 31, -1, -1);
        hud->infantry_items[n]->SetItemType(36);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(31, 10));
        hud->infantry_items[n]->SetParam(6, 34);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[31][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->infantry_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 36, 36, g_Hud_f7240, g_Hud_f7144));
        hud->infantry_items[n]->SetAction(9, 32, -1, -1);
        hud->infantry_items[n]->SetItemType(38);
        hud->infantry_items[n]->SetIcons(-1, -1);
        hud->infantry_items[n]->SetParam(5, Level_GetUnitStats(32, 10));
        hud->infantry_items[n]->SetParam(6, 0x319);
        hud->infantry_items[n]->SetParam(7, g_UnitPrerequisites[32][g_RedAlert3->online]);
        hud->infantry_items[n]->SetAvailable(1);
        hud->infantry_items[n]->Refresh();
        hud->infantry_items[n]->SetParam(11, n);
        hud->infantry_items[n]->SetParam(12, 1);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 14, 14, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 33, -1, -1);
        hud->mechanized_items[n]->SetItemType(14);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(33, 10));
        hud->mechanized_items[n]->SetParam(6, 0x31a);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[33][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 26, 26, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 35, -1, -1);
        hud->mechanized_items[n]->SetItemType(24);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(35, 10));
        hud->mechanized_items[n]->SetParam(6, 0x31f);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[35][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 16, 16, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 34, -1, -1);
        hud->mechanized_items[n]->SetItemType(16);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(34, 10));
        hud->mechanized_items[n]->SetParam(6, 0x31b);
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[34][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 12, 12, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 36, -1, -1);
        hud->mechanized_items[n]->SetItemType(12);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(36, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[36][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x31e);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 32, 32, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 37, -1, -1);
        hud->mechanized_items[n]->SetItemType(32);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(37, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[37][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x31c);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->mechanized_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 34, 34, g_Hud_f7240, g_Hud_f7144));
        hud->mechanized_items[n]->SetAction(9, 38, -1, -1);
        hud->mechanized_items[n]->SetItemType(34);
        hud->mechanized_items[n]->SetIcons(-1, -1);
        hud->mechanized_items[n]->SetParam(5, Level_GetUnitStats(38, 10));
        hud->mechanized_items[n]->SetParam(7, g_UnitPrerequisites[38][g_RedAlert3->online]);
        hud->mechanized_items[n]->SetParam(6, 0x31d);
        hud->mechanized_items[n]->SetAvailable(1);
        hud->mechanized_items[n]->SetParam(11, n);
        hud->mechanized_items[n]->SetParam(12, 2);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 8, 8, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 1, 8, -1);
        hud->structures_items[n]->SetItemType(8);
        hud->structures_items[n]->SetIcons(5, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 1, 16));
        hud->structures_items[n]->SetParam(6, 0x310);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 1, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 2, 2, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 2, 8, -1);
        hud->structures_items[n]->SetItemType(2);
        hud->structures_items[n]->SetIcons(1, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 2, 16));
        hud->structures_items[n]->SetParam(6, 9);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 2, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 6, 6, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 3, 8, -1);
        hud->structures_items[n]->SetItemType(6);
        hud->structures_items[n]->SetIcons(3, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 3, 16));
        hud->structures_items[n]->SetParam(6, 0x311);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 3, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 0, 0, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 4, 8, -1);
        hud->structures_items[n]->SetItemType(0);
        hud->structures_items[n]->SetIcons(0, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 4, 16));
        hud->structures_items[n]->SetParam(6, 0x312);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 4, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 28, 28, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 7, 8, -1);
        hud->structures_items[n]->SetItemType(28);
        hud->structures_items[n]->SetIcons(15, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 7, 16));
        hud->structures_items[n]->SetParam(6, 0x315);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 7, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 30, 30, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 13, 8, -1);
        hud->structures_items[n]->SetItemType(30);
        hud->structures_items[n]->SetIcons(16, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 13, 16));
        hud->structures_items[n]->SetParam(6, 20);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 13, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 10, 10, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 5, 8, -1);
        hud->structures_items[n]->SetItemType(10);
        hud->structures_items[n]->SetIcons(6, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 5, 16));
        hud->structures_items[n]->SetParam(6, 0x313);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 5, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 24, 24, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 10, 8, -1);
        hud->structures_items[n]->SetItemType(26);
        hud->structures_items[n]->SetIcons(13, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 10, 16));
        hud->structures_items[n]->SetParam(6, 0x314);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 10, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        n = hud->structures_items.Push(cHUD_CreateButtonHUDItem(sprite_c, 4, 4, g_Hud_f7240, g_Hud_f7144));
        hud->structures_items[n]->SetAction(7, 0, 8, -1);
        hud->structures_items[n]->SetItemType(4);
        hud->structures_items[n]->SetIcons(2, -1);
        hud->structures_items[n]->SetParam(5, GetBuildingStat(2, 0, 16));
        hud->structures_items[n]->SetParam(6, 7);
        hud->structures_items[n]->SetParam(7, GetBuildingStat(2, 0, 3));
        hud->structures_items[n]->SetParam(11, n);
        hud->structures_items[n]->SetParam(12, 0);
        break;
    }
    }
    if (!hud->text)
    hud->text = CTextManager::getString(6, 0);
    hud->previous_state = 1;
}

void SDKGraphics_fill_rect(void *batch, s32 x, s32 y, s32 width, s32 height)
{
    if (((SpriteBatch *)batch)->mode != 9) {
        SDKGraphics_flush(batch);
        ((SpriteBatch *)batch)->mode = 9;
    }
    SpriteBatch_AddRect(batch, x, y, width + x, height + y);
}

void HUD_SellCommand(s32 name)
{
    HudMessage message;
    message.text = 0x1f0;
    message.name = name;
    message.ms = 5000;
    cFastCQueue_tHUDText_EnQ(&SELECTION->event_ring, &message);
    PlayEvaEvent(0x12, 3);
}

struct PlacementTerrain {               // the parts of Terrain that placing a building reads
    u8 pad_0[0x4c];
    u8 show_footprints;                 // 0x4c
    u8 pad_4d[0x7c - 0x4d];
    PVector3 placement_at;              // 0x7c
    u8 pad_88[0x8d - 0x88];
    bool placement_fits;                // 0x8d
    PVector3 GetPlacementPosition() const { return placement_at; }
};

void Level_DropSWeapon(s32 owner, s32 type, fixed x, fixed z, s32 a, s32 b);
void cHUDData_RemSWeapon(cHUDData *selection, s32 slot);
void Order_GroupMove(void *selection, fixed x, fixed y, fixed z, s32 a, s32 b);
void CTerrainEOS_PutBuildingBlueprintOnConstructionMap(Terrain *terrain, const PVector3 &at, s32 a);
bool CheckBuildPrerequisites(s32 what, s32 faction, s32 type);
s32 ReleasePlacedBuilding(s32 type, s32 x, s32 z, s32 a);
void Level_UnpauseBuild(s32 type);
void RefundUnit(s32 type);
void cHUDData_SelectByScreen(cHUDData *selection, s32 x0, s32 y0, s32 x1, s32 y1);

static inline s32 SideOf(s32 faction)
{
    if (faction == 1 || faction == 2)
        return faction;
    return 0;
}

void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 a, CEntity *target)
{
    if (hud->state == 5)
        return;
    if (hud->state == 8)
        return;
    if (hud->state == 4)
        return;
    hud->mode_armed = false;
    s32 side = (g_PlayerFaction == 1 || g_PlayerFaction == 2) ? g_PlayerFaction : 0;
    switch (hud->mode) {
    case 4:
        cHUD_SetCursor(hud, x, y, z, 2);
        Level_DropSWeapon(0, side, x, z, a, 0);
        cHUDData_RemSWeapon((cHUDData *)g_SelectionManager, 0);
        break;
    case 5:
        switch (hud->mode_arg) {
        case 4:
        case 18:
        case 67:
            cHUDData_MoveTo(SELECTION, x, y, z, a);
            break;
        case 2:
        case 16:
        case 73:
            Order_GroupMove(g_SelectionManager, x, y, z, a, 0);
            break;
        case 10:
        case 24:
        case 69:
            cHUDData_DeployTo((cHUDData *)g_SelectionManager, x, y, z, a);
            break;
        case 30:
        case 32:
        case 71:
            cHUDData_ExitGarrison((cHUDData *)g_SelectionManager);
            break;
        case 75:
            for (s32 i = 0; i < 5; i++) {
                if (((cHUDData *)g_SelectionManager)->powers[i].id == 75 &&
                    ((cHUDData *)g_SelectionManager)->powers[i].wait <= 0) {
                    Level_DropSWeapon(0, 3, x, z, a, 0);
                    ((cHUDData *)g_SelectionManager)->powers[i].wait = 10000;
                    if (target && target->type == 28)
                        Event_play_reseted_sound(122, target);
                }
            }
            break;
        }
        break;
    case 8: {
        Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
        PVector3 at(x, y, z);
        CTerrainEOS_PutBuildingBlueprintOnConstructionMap(CSceneManager::GetInstance()->world->terrain, at, g_Hud->pad_8);
        PlacementTerrain *placing = (PlacementTerrain *)terrain;
        placing->show_footprints = 0;
        g_DbgTerrainShadeMode = 0;
        if (!CheckBuildPrerequisites(0, g_PlayerFaction, hud->placement->GetItemType())) {
            RefundBuilding(hud->placement->GetItemType(), 0);
            hud->placement->SetPlacedSlot(0);
            g_Hud->mode = -1;
            g_DbgTerrainShadeMode = 0;
            return;
        }
        if (placing->placement_fits) {
            s32 slot = ReleasePlacedBuilding(hud->placement->GetItemType(),
                                             placing->GetPlacementPosition().x / 0x10000,
                                             placing->GetPlacementPosition().z / 0x10000, -1);
            hud->placement->SetPressed(false);
            hud->placement->SetPlacedSlot(slot);
            if (slot) {
                Level_UnpauseBuild(hud->placement->GetItemType());
                PlayEvaEvent(2, 5);
            }
        } else {
            PlayEvaEvent(1, 5);
            RefundBuilding(hud->placement->GetItemType(), 0);
            hud->placement->SetPlacedSlot(0);
        }
        break;
    }
    case 13:
        hud->drag_rect_shown = false;
        hud->drag_select_button->SetState(0);
        cHUDData_SelectByScreen(SELECTION, hud->drag_start.x, hud->drag_start.y, hud->drag_end.x, hud->drag_end.y);
        break;
    case 15:
        hud->add_to_squad_button->SetState(0);
        break;
    case 16:
        RefundUnit(hud->placement->GetItemType());
        hud->placement->SetProductionSlot(-1);
        if (((s32 *)hud->placement)[13])
            hud->placement->ClearRepeats();
        break;
    }
    hud->mode = -1;
}

#include "game.h"
#include "building.h"
// Which things the level has switched off, one bit per building or unit type.
struct HudList {                        // the parts of cHUDList the build strip uses
    u8 pad_0[0xb4];
    bool showing_structures;            // 0xb4
    u8 pad_b5[0xc4 - 0xb5];
    s32 selected;                       // 0xc4
    u8 pad_c8[0xe0 - 0xc8];
    s32 scroll;                         // 0xe0
};
void cHUDData_MarkUnSelectAll(cHUDData *selection);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all);
s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 sub);
class WifiInterface { public: void SendSystemMessage(s32 message); };
struct TouchState { u8 pad_0[0x18]; s32 pad_18, pad_1c; u8 pad_20[0x44 - 0x20]; s32 pad_44, pad_48; u8 pad_4c[0x54 - 0x4c]; s32 pad_54, pad_58; u8 pad_5c[0x60 - 0x5c]; s32 pad_60, pad_64; };
TouchState *CKeyController_GetInstance();
void CKeyController_ResetInline();
void CAutoVec_cHUDItemPtr_Delete(CAutoVec<cHUDItem *> *list, s32 at);
void ResolveRandomFaction();
void Level_ReloadLevel(s32 stage, s32 a);
const void *GetBuildingAnimEntry(s32 type, s32 a, s32 faction);
void cHUDData_AddSWeapon(cHUDData *selection, s32 type);
s32 Level_AddTrainTasks(s32 type, s32 a, s32 b, cHUDButton *button);
s32 StartBuilding(s32 type, s32 x, s32 z, s32 a, s32 faction, s32 b, cHUDButton *button);
s32 Level_AddRepairTask(s32 slot, s32 faction, s32 type);
void Level_RemRepairTask(s32 job);
s32 Utils_GetBuildingName(s32 type, s32 faction);
void RefundUnit(s32 type);
void *NetPacker_EncapsulateSellBuilding(s32 id);
void cHUDData_SelectByScreen(cHUDData *selection, s32 x0, s32 y0, s32 x1, s32 y1);

// Gives the build button's queue, or shows why it could not be queued: 9 when there is not enough money.
static inline __attribute__((always_inline)) bool HUD_ShowQueued(cHUDButton *button, s32 slot)
{
    button->SetProductionSlot(slot);
    button->SetParam(4, slot);
    if (slot >= 0)
        return true;
    if (slot == -2)
        button->SetParam(8, 9);
    else
        button->SetParam(8, 0);
    return false;
}

void HUD_DispatchAction(cHUD *hud, cHUDButton *button, s32 action, s32 arg)
{
    hud->drag_rect_shown = false;
    hud->drag_select_button->SetState(0);
    hud->add_to_squad_button->SetState(0);
    hud->select_all_button->SetState(0);
    switch (action) {
    case 1: {                           // open a build tab: 0 infantry, 1 structures, 2 vehicles
        hud->UnselectButtons();
        cHUDData_MarkUnSelectAll(SELECTION);
        if (button)
            button->SetState(1);
        cHUDList *list = (cHUDList *)hud->widgets[hud->build_list];
        ((HudList *)list)->selected = -1;
        ((HudList *)list)->scroll = 0;
        cHUDItem *strip = hud->widgets[hud->category_strip];
        if (strip->GetFlags() & 4)
            return;
        hud->widgets[hud->hide_arrow]->SetState(0);
        if (hud->build_list < 0)
            return;
        strip->Open();
        list->Open();
        hud->structures_open = arg;
        switch (arg) {
        case 1:
            for (s32 i = 0, n = hud->structures_items.getLength(); i < n; i++) {
                cHUDItem *item = hud->structures_items[i];
                if (!((s32)g_CurrentLevelInfo->buildings_off >> item->GetBuildType() & 1))
                    list->AddItem(item);
            }
            ((HudList *)list)->showing_structures = true;
            break;
        case 0:
            for (s32 i = 0, n = hud->infantry_items.getLength(); i < n; i++) {
                cHUDItem *item = hud->infantry_items[i];
                s32 type = item->GetBuildType();
                s32 off;
                if ((u32)type < 32) {
                    off = g_CurrentLevelInfo->units_off[0];
                } else {
                    type -= 32;
                    off = g_CurrentLevelInfo->units_off[1];
                }
                if (!(off >> type & 1))
                    list->AddItem(item);
            }
            ((HudList *)list)->showing_structures = false;
            break;
        case 2:
            for (s32 i = 0, n = hud->mechanized_items.getLength(); i < n; i++) {
                cHUDItem *item = hud->mechanized_items[i];
                s32 type = item->GetBuildType();
                s32 off;
                if ((u32)type < 32) {
                    off = g_CurrentLevelInfo->units_off[0];
                } else {
                    type -= 32;
                    off = g_CurrentLevelInfo->units_off[1];
                }
                if (!(off >> type & 1))
                    list->AddItem(item);
            }
            ((HudList *)list)->showing_structures = false;
            break;
        }
        break;
    }
    case 2:                             // close the build strip
        cHUDData_MarkUnSelectAll(SELECTION);
        if (hud->build_list >= 0)
            hud->widgets[hud->build_list]->Close();
        button->SetState(0);
        break;
    case 3:
        cHUDData_AddSWeapon(SELECTION, arg);
        break;
    case 4:                             // a super weapon waits for its target
        hud->mode = 4;
        hud->mode_arg = arg;
        hud->mode_armed = true;
        hud->placement = button;
        break;
    case 5:                             // an ability waits for its target; some act at once
        hud->mode_arg = arg;
        hud->mode = 5;
        hud->placement = button;
        hud->mode_armed = true;
        switch (arg) {
        case 30:
        case 32:
        case 71:
            HUD_HandleModeTap(hud, 0, 0, 0, 0, 0);
            break;
        case 75:
            for (s32 i = 0; i < SELECTION->count; i++) {
                CEntity *unit = SELECTION->units[i];
                if (unit->type == 28) {
                    HUD_HandleModeTap(hud, unit->position.x, unit->position.y, unit->position.z, unit->layer, unit);
                    break;
                }
            }
            break;
        }
        break;
    case 6:
        cHUDData_SelectByGroup(SELECTION, arg);
        break;
    case 7:                             // start a building, then place it
        if (HUD_ShowQueued(button, StartBuilding(arg, 50, 50, 0, g_PlayerFaction, 0, button)))
            HUD_DispatchAction(hud, button, 8, arg);
        break;
    case 8: {                           // place a building: the ghost follows the finger
        hud->mode_arg = arg;
        hud->placement = button;
        hud->mode = 8;
        hud->mode_armed = true;
        s32 type = button->GetBuildType();
        hud->pad_8 = type;
        if (type != -1) {
                const void *mesh0 = GetBuildingAnimEntry(type, 0, g_PlayerFaction);
                hud->markers[0]->SetBuildingAnimation(mesh0, -1, -1);
            CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[0], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            if (hud->pad_8 == 5) {
                const void *mesh1 = GetBuildingAnimEntry(6, 0, g_PlayerFaction);
                hud->markers[1]->SetBuildingAnimation(mesh1, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            } else if (hud->pad_8 == 10) {
                const void *mesh1 = GetBuildingAnimEntry(11, 0, g_PlayerFaction);
                hud->markers[1]->SetBuildingAnimation(mesh1, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
                const void *mesh2 = GetBuildingAnimEntry(12, 0, g_PlayerFaction);
                hud->markers[2]->SetBuildingAnimation(mesh2, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[2], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            }
        }
        CSceneManager::GetInstance()->world->terrain->show_footprints = 1;
        g_DbgTerrainShadeMode = 1;
        PlayEvaEvent(0, 5);
        break;
    }
    case 9:                             // train a unit
        if (!HUD_ShowQueued(button, Level_AddTrainTasks(arg, -1, 0, button)))
            button->ClearRepeats();
        break;
    case 10: {                          // repair the one selected building
        if (SELECTION->count != 1)
            return;
        CEntity *entity = SELECTION->units[0];
        if (entity->kind == 6 && !entity->GetAllegiance()) {
            CBuilding *building = (CBuilding *)SELECTION->units[0];
            *(s32 *)((u8 *)building + 0x120) = Level_AddRepairTask(building->slot, g_PlayerFaction, building->GetSubType());
            return;
        }
        if (SELECTION->units[0]->kind == 11 && !SELECTION->units[0]->GetAllegiance()) {
            CDecorator *decorator = (CDecorator *)SELECTION->units[0];
            *(s32 *)((u8 *)decorator + 0x17c) = Level_AddRepairTask(decorator->slot, g_PlayerFaction, decorator->GetSubType());
        }
        break;
    }
    case 11: {                          // sell it
        if (SELECTION->count != 1)
            return;
        CEntity *entity = SELECTION->units[0];
        if (entity->kind == 6 && !entity->GetAllegiance()) {
            u32 type = SELECTION->units[0]->type;
            // selling the only one of a tech building gives back what is queued on the buttons that need it
            if ((type == 3 || type == 4 || type == 13 || type == 7) && EntityCount_Get(6, type, 0, 0) == 1) {
                for (s32 i = 0; i < hud->infantry_items.getLength(); i++) {
                    cHUDItem *item = hud->infantry_items[i];
                    if ((s32)item->GetRequirements() >> type & 1) {
                        RefundUnit(item->GetItemType());
                        item->SetProductionSlot(-1);
                        if (((s32 *)item)[13])
                            item->ClearRepeats();
                        g_SelectionManager->owner_flags[0] &= ~(1 << type);
                    }
                }
                for (s32 i = 0; i < hud->mechanized_items.getLength(); i++) {
                    cHUDItem *item = hud->mechanized_items[i];
                    if ((s32)item->GetRequirements() >> type & 1) {
                        RefundUnit(item->GetItemType());
                        item->SetProductionSlot(-1);
                        if (((s32 *)item)[13])
                            item->ClearRepeats();
                        g_SelectionManager->owner_flags[0] &= ~(1 << type);
                    }
                }
            }
            SELECTION->units[0]->SellBuilding();
            HUD_SellCommand((s32)Utils_GetBuildingName(SELECTION->units[0]->GetSubType(), g_PlayerFaction));
            if (g_RedAlert3->online == 1)
                ((HudOpponent *)g_RedAlert3->GetOpponent())->WriteSellBuilding(NetPacker_EncapsulateSellBuilding(*(s16 *)&SELECTION->units[0]->slot));
        } else {
            if (SELECTION->units[0]->kind != 11 || SELECTION->units[0]->GetAllegiance())
                return;
            SELECTION->units[0]->SellBuilding();
            if (g_RedAlert3->online == 1)
                            ((HudOpponent *)g_RedAlert3->GetOpponent())->WriteSellBuilding(NetPacker_EncapsulateSellBuilding(*(s16 *)&SELECTION->units[0]->slot));
        }
        break;
    }
    case 12:                            // the message window's button: act on and remove every message
        for (s32 i = g_Hud->message_list.getLength() - 1; i >= 0; i--) {
            cHUDItem *message = hud->message_list[i];
            if (!message)
                ;
            else {
                if (message->GetKind() == 5 || message->GetKind() == 6) {
                    g_MenuManager->ShowScreen(0, 0);
                    g_MenuManager->ShowScreen(1, 0);
                    g_MenuManager->ScheduleScreenSwitch(1);
                    g_RedAlert3->SetAppState(5);
                } else if (message->GetKind() == 3) {
                    ResolveRandomFaction();
                    Level_ReloadLevel(-1, 0);
                } else if (message->GetKind() == 2) {
                    g_RedAlert3->SetAppState(5);
                    if (g_PlayerFaction == 1)
                        g_MenuManager->SelectComponent(501);
                    else if (g_PlayerFaction == 2)
                        g_MenuManager->SelectComponent(502);
                    else if (g_PlayerFaction == 0)
                        g_MenuManager->SelectComponent(500);
                    g_MenuManager->ShowScreen(0, 0);
                    g_MenuManager->SelectComponent(503);
                } else if (message->GetKind() == 0) {
                    if (hud->previous_state == 4 && hud->state == 4)
                        hud->strip_hidden = true;
                }
                if (hud->message_list[i]) {
                    delete hud->message_list[i];
                    hud->message_list[i] = 0;
                }
            }
            CAutoVec_cHUDItemPtr_Delete(&hud->message_list, i);
        }
        cHUD_SetState(hud, g_Hud->previous_state);
        if (CKeyController_GetInstance())
            CKeyController_ResetInline();
        break;
    case 13:                            // drag a selection box
        hud->mode_arg = arg;
        hud->mode_armed = true;
        hud->placement = button;
        hud->mode = 13;
        hud->drag_select_button->SetState(1);
        PlayEvaEvent(26, 4);
        break;
    case 14: {                          // stop repairing
        if (SELECTION->count != 1 || SELECTION->units[0]->kind != 6)
            return;
        if (SELECTION->units[0]->GetAllegiance())
            return;
        s32 job = *(s32 *)((u8 *)SELECTION->units[0] + 0x120);
        if (job >= 0)
            Level_RemRepairTask(job);
        break;
    }
    case 15:                            // add the selection to a squad
        hud->mode_arg = arg;
        hud->mode = 15;
        hud->placement = button;
        hud->mode_armed = true;
        hud->add_to_squad_button->SetState(1);
        break;
    case 16:
        hud->mode = 16;
        hud->placement = button;
        hud->pad_4[1] = 1;
        break;
    case 17:                            // the pause menu; an online player is told
        g_RedAlert3->SetAppState(3);
        if (g_RedAlert3->online != 1)
            return;
        if (!g_RedAlert3->GetOpponent())
            return;
        if (!((HudOpponent *)g_RedAlert3->GetOpponent())->Info())
            return;
        ((WifiInterface *)((HudOpponent *)g_RedAlert3->GetOpponent())->Info())->SendSystemMessage(10);
        g_MenuManager->FindById(34)->FindComponent(0x835)->Disable();
        break;
    case 18:                            // skip the cinematic
        g_CinematicSkipFast = true;
        g_Hud->letterbox_speed = 16;
        g_Hud->letterbox_mode = 1;
        g_Hud->letterbox_progress = 0;
        hud->skip_button->SetEnabled(true);
        hud->skip_button->SetVisible(false);
        if (TouchState *touch = (TouchState *)CKeyController_GetInstance()) {
            touch->pad_58 = 1;
            touch->pad_60 = 1;
            touch->pad_64 = 1;
            touch->pad_1c = 0;
            touch->pad_18 = 0;
            touch->pad_48 = 0;
            touch->pad_44 = 0;
            touch->pad_54 = 0;
        }
        break;
    case 19: {                          // select everything on screen
        FingerPoint from = { 0, 0 }, to = { g_ScreenWidth, g_ScreenHeight };
        cHUDData_SelectByScreen(SELECTION, from.x, from.y, to.x, to.y);
        hud->select_all_button->SetState(1);
        break;
    }
    case 20:                            // retreat
        cHUDData_MoveTo(SELECTION, hud->retreat_point, 0);
        break;
    }
}

void cHUD::LoadHUDMembersFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    u8 *p = buffer;
    PMemCopy(&pad_4[0], p, 1);
    PMemCopy(&pad_4[1], p + 1, 1);
    PMemCopy(&drag_rect_shown, p + 2, 1);
    PMemCopy(&finger_dropped, p + 3, 1);
    PMemCopy(&pad_8, p + 4, 4);
    p += 8;
    const void *mesh;
    if (pad_8 != -1) {                  // a building was being placed: its ghost again
        mesh = GetBuildingAnimEntry(pad_8, 0, g_PlayerFaction);
        markers[0]->SetBuildingAnimation(mesh, -1, -1);
        CMeshKeyFrameAnimation_UpdateAnimTexData(markers[0], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
        switch (pad_8) {
        case 10:
            mesh = GetBuildingAnimEntry(11, 0, g_PlayerFaction);
            markers[1]->SetBuildingAnimation(mesh, -1, -1);
            CMeshKeyFrameAnimation_UpdateAnimTexData(markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            mesh = GetBuildingAnimEntry(12, 0, g_PlayerFaction);
            markers[2]->SetBuildingAnimation(mesh, -1, -1);
            CMeshKeyFrameAnimation_UpdateAnimTexData(markers[2], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            break;
        case 5:
            mesh = GetBuildingAnimEntry(6, 0, g_PlayerFaction);
            markers[1]->SetBuildingAnimation(mesh, -1, -1);
            CMeshKeyFrameAnimation_UpdateAnimTexData(markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
            break;
        }
    }
    PMemCopy(&pad_c, p, 1);
    p += 1;
    PMemCopy(&pad_1c, p, 0xc);
    p += 0xc;
    PMemCopy(&pad_28, p, 4);
    p += 4;
    PMemCopy(&letterbox_progress, p, 4);
    p += 4;
    PMemCopy(&letterbox_mode, p, 4);
    p += 4;
    PMemCopy(&letterbox_speed, p, 4);
    p += 4;
    PMemCopy(&retreat_point, p, 0xc);
    p += 0xc;
    PMemCopy(&has_retreat_point, p, 1);
    p += 1;
    PMemCopy(&anim_ms, p, 4);
    p += 4;
    PMemCopy(&message_ms, p, 4);
    p += 4;
    PMemCopy(&marker_x, p, 0xc);
    p += 0xc;
    PMemCopy(&drop_x, p, 0xc);
    p += 0xc;
    PMemCopy(&marker_frame, p, 4);
    p += 4;
    PMemCopy(&marker_animation, p, 4);
    p += 4;
    PMemCopy(&marker_time, p, 4);
    p += 4;
    PMemCopy(&drop_time, p, 4);
    p += 4;
    PMemCopy(&power_scale, p, 4);
    p += 4;
    PMemCopy(&hide_arrow, p, 4);
    p += 4;
    PMemCopy(&unused_284[0], p, 0x10);
    p += 0x10;
    PMemCopy(&unused_284[4], p, 4);
    p += 4;
    PMemCopy(&state, p, 4);
    p += 4;
    PMemCopy(&drag_start, p, 8);
    p += 8;
    PMemCopy(&drag_end, p, 8);
    p += 8;
    PMemCopy(&previous_state, p, 4);
    p += 4;
    u32 hidden = 0;
    PMemCopy(&hidden, p, 4);
    p += 4;
    strip_hidden = !(hidden & 4);
    PMemCopy((u8 *)this + 0x2a4, p, 4);
    for (s32 i = 0; i < structures_items.getLength(); i++)
        structures_items[i]->Load(stream);
    for (s32 i = 0; i < infantry_items.getLength(); i++)
        infantry_items[i]->Load(stream);
    for (s32 i = 0; i < mechanized_items.getLength(); i++)
        mechanized_items[i]->Load(stream);
}

void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 a, CEntity *target);

// The HUD at the start of a level: a new build menu, the super weapons charging and the side's buttons.
void cHUD::StartLevel()
{
    for (s32 i = 0; i < 8; i++) {
        if (SELECTION->attached_meshes[i].model) {
            delete SELECTION->attached_meshes[i].model;
            SELECTION->attached_meshes[i].model = 0;
        }
    }
    for (s32 i = 0; i < message_list.getLength(); i++) {
        if (message_list[i]) {
            delete message_list[i];
            message_list[i] = 0;
        }
    }
    message_list.Clear();
    pad_c = 0;
    cHUD_InitBuildingItems(this);
    UnselectButtons();
    structures_open = 0;
    cHUDData_MarkUnSelectAll(SELECTION);
    widgets[category_strip]->Open();
    widgets[hide_arrow]->Open();
    if (build_list >= 0) {
        widgets[build_list]->Close();
        *(s32 *)((cHUDList *)widgets[build_list])->pad_ac = 1;
    }
    s32 count = widgets.getLength();
    for (s32 i = 0; i < count; i++)
        widgets[i]->v14();
    count = category_buttons.getLength();
    for (s32 i = 0; i < count; i++)
        category_buttons[i]->v14();
    count = structures_items.getLength();
    for (s32 i = 0; i < count; i++)
        structures_items[i]->v14();
    count = infantry_items.getLength();
    for (s32 i = 0; i < count; i++)
        infantry_items[i]->v14();
    count = mechanized_items.getLength();
    for (s32 i = 0; i < count; i++)
        mechanized_items[i]->v14();
    count = message_list.getLength();
    for (s32 i = 0; i < count; i++) {
        if (message_list[i])
            message_list[i]->v14();
    }
    for (s32 i = 0; i < 4; i++)
        SELECTION->saved_1a24[i] = GetSuperWeaponStat(i, 0) * 1000;

    s32 drag, drag_on, add, add_on, all, all_on;
    if (g_PlayerFaction == 1) {
        drag = 14;
        drag_on = 15;
        add = 22;
        add_on = 23;
        all = 58;
        all_on = 59;
    } else if (g_PlayerFaction == 2) {
        drag = 61;
        drag_on = 62;
        add = 63;
        add_on = 64;
        all = 65;
        all_on = 66;
    } else {
        drag = 0;
        drag_on = 1;
        add = 8;
        add_on = 9;
        all = 56;
        all_on = 57;
    }
    if (drag_select_button) {
        drag_select_button->frame = drag;
        drag_select_button->alt_frame = drag_on;
    }
    if (add_to_squad_button) {
        add_to_squad_button->frame = add;
        add_to_squad_button->alt_frame = add_on;
    }
    if (select_all_button) {
        select_all_button->frame = all;
        select_all_button->alt_frame = all_on;
    }

    // the four super weapons of the side
    switch (g_PlayerFaction) {
    case 0:
        SELECTION->powers[0].id = 4;
        SELECTION->powers[1].id = 10;
        SELECTION->powers[2].id = 30;
        SELECTION->powers[3].id = 75;
        SELECTION->powers[3].wait = 10000;
        break;
    case 1:
        SELECTION->powers[0].id = 18;
        SELECTION->powers[1].id = 24;
        SELECTION->powers[2].id = 32;
        SELECTION->powers[3].id = 75;
        SELECTION->powers[3].wait = 10000;
        break;
    case 2:
        SELECTION->powers[0].id = 67;
        SELECTION->powers[1].id = 69;
        SELECTION->powers[2].id = 71;
        SELECTION->powers[3].id = 75;
        SELECTION->powers[3].wait = 10000;
        break;
    }
    cHUD_ShowRightMenu(g_Hud, true);
    SELECTION->countdown = 0;
    SELECTION->v20 = 1;
    SELECTION->v24 = 1;
    previous_state = 1;
    state = 1;
    anim_ms = 0;
    HUD_DispatchAction(this, 0, 1, 1);
    cHUD_InitSkipCutScene(this);
}

void cHUD_RenderFadeInOut(cHUD *hud, P3D *gl, void *batch, s32 ms)
{
    if (hud->letterbox_mode == -2)
        return;
    SDKGraphics_ReInitGL(batch);
    gl->glDisable(0xde1);
    s32 mode = hud->letterbox_mode;
    s32 progress = hud->letterbox_speed * ms + hud->letterbox_progress;
    hud->letterbox_progress = progress;
    if (mode == 1) {                    // the bars close
        SDKGraphics_fillRect(batch, 0, 0, g_ScreenWidth, progress, 0);
        SDKGraphics_fillRect(batch, 0, g_ScreenHeight - hud->letterbox_progress, g_ScreenWidth,
                             hud->letterbox_progress, 0);
        if (hud->letterbox_progress > g_ScreenHeight / 2) {
            hud->letterbox_mode = 0;
            if (g_CinematicSkipFast)
                g_DebugDtMs = 1600;
            hud->letterbox_speed = 0;
        }
    } else if (mode == 0) {             // black
        SDKGraphics_fillRect(batch, 0, 0, g_ScreenWidth, g_ScreenHeight, 0);
    } else if (mode == -1) {            // the bars open
        if ((hud->previous_state == 5 || hud->previous_state == 8) &&
            progress > g_ScreenHeight / 2 - g_LetterboxBarHeight) {
            SDKGraphics_fillRect(batch, 0, 0, g_ScreenWidth, g_LetterboxBarHeight, 0);
            SDKGraphics_fillRect(batch, 0, g_ScreenHeight - g_LetterboxBarHeight, g_ScreenWidth,
                                 g_LetterboxBarHeight, 0);
        } else {
            SDKGraphics_fillRect(batch, 0, 0, g_ScreenWidth, g_ScreenHeight / 2 - progress, 0);
            SDKGraphics_fillRect(batch, 0, g_ScreenHeight / 2 + hud->letterbox_progress, g_ScreenWidth,
                                 g_ScreenHeight / 2 - hud->letterbox_progress, 0);
        }
        if (hud->letterbox_progress > g_ScreenHeight / 2) {
            if (hud->state == 7)
                cHUD_SetState(hud, hud->previous_state);
            hud->letterbox_mode = -2;
        }
    }
    SDKGraphics_flush(batch);
}

s32 XSprite_GetAnimLength(void *sprite, s32 animation);

void cHUDData_UpdateBlips(cHUDData *data, s32 ms, void *sprite)
{
    for (s32 i = 0; i < 4; i++) {
        if (data->radar_pings[i].age < 0)
            return;
        data->radar_pings[i].age += ms;
        if (data->radar_pings[i].age >= XSprite_GetAnimLength(sprite, data->radar_pings[i].animation)) {
            cHUDData_RemBlip(data, i);
            i--;
        }
    }
}

// The fog of war over the minimap: the terrain's fog mesh seen from straight above. Returns the triangles drawn.
s32 CTerrainEOS_RenderHUDFOW(HudFogMesh *fog, P3D *gl, s32 unused_a, s32 unused_b)
{
    gl->glFrontFace(0x901);
    gl->glShadeModel(0x1d01);
    gl->glEnableClientState(0x8074);
    gl->glEnableClientState(0x8076);
    gl->glDisableClientState(0x8078);
    gl->glDisable(0xde1);
    gl->glBlendFunc(0x302, 0x303);
    gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
    gl->glDisable(0xb71);
    gl->glDisable(0xb44);
    gl->glColor4x(0, 0, 0, 0x10000);
    gl->glCullFace(0x404);
    gl->glDisable(0xbc0);
    gl->glEnable(0xbe2);
    gl->glVertexPointer(3, 0x140c, 0, fog->vertices);
    gl->glColorPointer(4, 0x1401, 0, fog->colours);
    CCamera *camera = CSceneManager::GetInstance()->camera;
    s32 triangles = fog->index_count / 3;
    gl->glViewport(g_Hud_f7134, g_ScreenHeight - g_Hud_f71a0 - g_MinimapViewportX, g_Hud_f71b8, g_Hud_f71a0);
    camera->SetFrustum(FIXED(900), 1);
    gl->glMatrixMode(0x1700);
    gl->glLoadIdentity();
    fixed half = IntToFix(fog->cells_x / 2 * fog->cell_size);
    PVector3 eye;
    fixed height = FixDiv(half, PTan(((HudCameraAngle *)camera)->GetFov() / 360));
    eye.x = fog->cells_x / 2 * IntToFix(fog->cell_size);
    eye.y = height;
    eye.z = fog->cells_z / 2 * IntToFix(fog->cell_size);
    PVector3 at;
    Vec16_16_Sub(&at, &eye, &AXIS_Y);
    gl->gluLookAtx(eye.x, eye.y, eye.z, at.x, at.y, at.z, -AXIS_Z.x, -AXIS_Z.y, -AXIS_Z.z);
    gl->glDrawElements(4, fog->index_count, 0x1403, fog->indices);
    gl->glFrontFace(0x900);
    gl->glCullFace(0x405);
    return triangles;
}

extern s32 g_SquadCounts[], g_EjectSlotLayoutA;
void CCamera_GetRayPoint(CCamera *camera, s32 x, s32 y, PVector3 *to);
s32 CSceneManager_RayHit(CSceneManager *scene, const PVector3 *from, const PVector3 *direction, fixed length, u32 mask, PickHit *hit);
void UI_SelectEntity(cHUD *hud, CEntity *entity);
void Event_unit_selected(CEntity *unit);
void cHUDData_Attack(CSelectionManager *selection, const PVector3 *at, s32 layer, s32 target);
void cHUDData_Garrison(CSelectionManager *selection, s32 target);

// The tutorial's hand: it shows, drags or really taps at the point the script gave it.
class HudBuilding : public CEntity {
public:
    virtual void SetExitPoint(PVector3 point);                  // 0x158
    virtual PVector3 *GetRallyPos();
    virtual bool IsPrimary();                                  // 0x160
    virtual void SetPrimary(bool on);
    virtual struct HudExpansion *GetExpansionPoint();          // 0x168
};
struct HudExpansion { u8 pad_0[0x17c]; s32 supply; };           // 0x17c
s32 CControlBridge_IsUsable(CEntity *hut);
void ClearPrimaryFlags(s32 type, s32 owner);

// A tap on a building, an expansion point, a bridge hut or a unit in a garrison: what the hint and the sell button
// show, and for the player's own buildings the page of the build strip.
static inline bool IsKind(CEntity *entity, s32 kind) { return entity->kind == kind; }
void UI_SelectEntity(cHUD *hud, CEntity *entity)
{
    if (IsKind(entity, CLASS_BUILDING) && hud->state != 6) {
        HudBuilding *building = (HudBuilding *)entity;
        if (building->IsSelected() && building->GetAllegiance() == 0) {
            ClearPrimaryFlags(building->GetSubType(), 0);
            building->SetPrimary(true);
        }
        s32 text = building->GetSubType();
        if (text == 2) {
            if (building->GetExpansionPoint()) {
                hud->sell_button->SetParam(8, 6);
                hud->sell_button->SetParam(5, building->GetExpansionPoint()->supply);
            }
        } else if (building->GetSubType() == 14) {
            switch (building->GetFaction()) {
            case 0:
                text = 0x1f;
                break;
            case 1:
                text = 0x20;
                break;
            case 2:
                text = 0x31f;
                break;
            }
            hud->sell_button->SetParam(8, 8);
            hud->sell_button->SetParam(5, text);
        } else if (building->GetSubType() == 8) {
            hud->hint_widget->SetParam(8, -1);
            hud->hint_widget->SetParam(15, 5);
            hud->hint_widget->SetParam(14, -1);
            hud->hint_widget->SetParam(13, 0x15f);
            hud->hint_widget->v84();
        } else if (building->GetSubType() == 16) {
            hud->hint_widget->SetParam(8, -1);
            hud->hint_widget->SetParam(15, 5);
            hud->hint_widget->SetParam(14, -1);
            hud->hint_widget->SetParam(13, 0x15e);
            hud->hint_widget->v84();
        } else if (building->GetSubType() == 15) {
            hud->hint_widget->SetParam(8, -1);
            hud->hint_widget->SetParam(15, 5);
            hud->hint_widget->SetParam(14, -1);
            hud->hint_widget->SetParam(13, 0x15d);
            hud->hint_widget->v84();
        } else {
            if (building->IsPrimary() && building->GetAllegiance() == 0) {
                switch (g_PlayerFaction) {
                case 0:
                    switch (text) {
                    case 3: text = 0x15; break;
                    case 4: text = 0x16; break;
                    case 13: text = 0x17; break;
                    default: text = Utils_GetBuildingName(text, g_PlayerFaction); break;
                    }
                    break;
                case 1:
                    switch (text) {
                    case 3: text = 0x98; break;
                    case 4: text = 0x9a; break;
                    case 13: text = 0x9f; break;
                    default: text = Utils_GetBuildingName(text, g_PlayerFaction); break;
                    }
                    break;
                case 2:
                    switch (text) {
                    case 3: text = 0x30e; break;
                    case 4: text = 0x30f; break;
                    case 13: text = 0x17; break;
                    default: text = Utils_GetBuildingName(text, g_PlayerFaction); break;
                    }
                    break;
                }
            } else {
                text = Utils_GetBuildingName(text, building->GetFaction());
            }
            hud->sell_button->SetParam(8, 8);
            hud->sell_button->SetParam(5, text);
        }
        hud->sell_button->va4();
        if (building->GetAllegiance() != 0)
            return;
        switch (building->GetSubType()) {
        case 3:
            HUD_DispatchAction(hud, (cHUDButton *)hud->category_buttons[0], 1, 0);
            break;
        case 4:
        case 13:
            HUD_DispatchAction(hud, (cHUDButton *)hud->category_buttons[2], 1, 2);
            break;
        case 0:
            HUD_DispatchAction(hud, (cHUDButton *)hud->category_buttons[1], 1, 1);
            break;
        }
        return;
    }
    if (IsKind(entity, 10)) {
        hud->hint_widget->SetParam(8, 5);
        hud->hint_widget->SetParam(5, ((HudExpansion *)entity)->supply);
        hud->hint_widget->va4();
        return;
    }
    if (IsKind(entity, 11)) {
        hud->hint_widget->SetParam(8, 7);
        hud->hint_widget->SetPlacedSlot((s32)entity);
        hud->hint_widget->va4();
        hud->hint_widget->va0(0x80);
        hud->sell_button->SetParam(8, -1);
        return;
    }
    if (IsKind(entity, 9)) {
        hud->hint_widget->SetParam(8, -1);
        hud->hint_widget->SetParam(15, 5);
        hud->hint_widget->SetParam(14, -1);
        if (CControlBridge_IsUsable(entity))
            hud->hint_widget->SetParam(13, 0x160);
        else
            hud->hint_widget->SetParam(13, 0x272);
        hud->hint_widget->v84();
    }
}

void HUD_HandAction(cHUD *hud, s32 action, s32 arg)
{
    switch (action) {
    case 2: {
        hud->tutorial_step = 5;
        hud->step_count = 10;
        hud->tutorial_mode = 2;
        hud->tutorial_target = 0;
        hud->hand_anim = 0;
        bool handled = false;
        for (s32 i = 0; i < 3; i++) {
            s32 squad = i + 1;
            if (hud->mode == 15 && hud->squad_tabs[i]->v34(hud->target_x, hud->target_y)) {
                hud->squad_tabs[i]->SetPressed(true);
                for (s32 j = 0, n = SELECTION->count; j < n; j++) {
                    CEntity *unit = SELECTION->units[j];
                    if (unit->kind == CLASS_UNIT) {
                        Squad_RemoveUnit(unit);
                        Level_Group_Add(unit, squad);
                        cHUDData_SelectByGroup(SELECTION, squad);
                    }
                }
                HUD_HandleModeTap(hud, hud->target_x, hud->target_y, 0, 0, 0);
                handled = true;
            }
            if (g_SquadCounts[squad] == 0) {
                if (hud->squad_tabs[i]->GetState() != 0 && hud->squad_tabs[i]->GetState() != 3) {
                    hud->squad_tabs[i]->SetState(3);
                    hud->squad_tabs[i]->v58(0);
                } else {
                    hud->squad_tabs[i]->SetEnabled(true);
                }
            } else {
                hud->squad_tabs[i]->SetEnabled(false);
                if (g_ActiveSquad == squad) {
                    if (hud->squad_tabs[i]->GetState() != 1 && hud->squad_tabs[i]->GetState() != 2) {
                        hud->squad_tabs[i]->SetState(2);
                        hud->squad_tabs[i]->v58(1);
                    }
                } else {
                    if (hud->squad_tabs[i]->GetState() != 0 && hud->squad_tabs[i]->GetState() != 3) {
                        hud->squad_tabs[i]->SetState(3);
                        hud->squad_tabs[i]->v58(0);
                    }
                }
            }
        }
        if (handled)
            break;

        // the super weapon buttons
        s32 offset = hud->retreat_button->vc4(4) ? -g_EjectSlotLayoutA : 0;
        for (u32 i = 0; i < 5; i++) {
            HudPower &power = SELECTION->powers[i];
            if (power.id < 0)
                break;
            if (!((s32)SELECTION->powers_shown >> i & 1)) {
                offset -= g_EjectSlotLayoutA;
            } else {
                if (isIPad())
                    offset = 0;
                s32 x = hud->target_x - offset;
                if (x >= power.x0 && x <= power.x1 && hud->target_y >= power.y0 &&
                    hud->target_y <= power.y1) {
                    HUD_DispatchAction(hud, 0, 5, power.id);
                    handled = true;
                    break;
                }
            }
        }
        for (s32 i = hud->widgets.last; i >= 0; i--) {
            if (hud->widgets[i]->v2c(hud->target_x, hud->target_y, 0) == 1)
                return;
        }
        if (handled)
            break;

        // nothing of the controls there: tap the world
        CCamera *camera = CSceneManager::GetInstance()->camera;
        PVector3 to;
        CCamera_GetRayPoint(camera, hud->target_x, hud->target_y, &to);
        PVector3 direction;
        {
            PVector3 from = ((HudCamera *)camera)->target;
            Vec16_16_Sub(&direction, &to, &from);
        }
        direction.Normalize2();
        PVector3 from = ((HudCamera *)camera)->target;
        PickHit hit;
        if (!CSceneManager_RayHit(CSceneManager::GetInstance(), &from, &direction, FIXED(300), 0x1f, &hit))
            break;
        if (g_Hud->mode_armed) {
            HUD_HandleModeTap(g_Hud, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
            break;
        }
        if (hit.hit == 1 || hit.hit == 3) {
            if (!hit.entity)
                break;
            switch (hit.entity->kind) {
            case 0:
                if (hit.entity->IsExplozible()) {
                    cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                    return;
                }
                break;
            case CLASS_UNIT:
            case CLASS_BUILDING:
                UI_SelectEntity(g_Hud, hit.entity);
                cHUDData_MarkUnSelectAll(SELECTION);
                if (!hit.entity->IsSelected() && hit.entity->kind == CLASS_UNIT)
                    Event_unit_selected(hit.entity);
                hit.entity->SetSelected(true);
                g_ActiveSquad = 0;
                return;
            case 11:
                if (SELECTION->count > 0 && SELECTION->units[0]->GetAllegiance() == 0) {
                    if (hit.entity->GetAllegiance() == 1)
                        cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                    else
                        cHUDData_Garrison(g_SelectionManager, hit.entity->slot);
                } else {
                    UI_SelectEntity(g_Hud, hit.entity);
                    cHUDData_MarkUnSelectAll(SELECTION);
                    hit.entity->SetSelected(true);
                    g_ActiveSquad = 0;
                }
                return;
            }
        }
        Order_GroupMove(g_SelectionManager, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
        break;
    }
    case 3:
        hud->tutorial_target = 0;
        hud->tutorial_step = 0;
        hud->hand_anim = 5;
        hud->step_count = 10;
        hud->tutorial_mode = 3;
        break;
    case 6:
        hud->tutorial_mode = 6;
        hud->pad_1fc[0] = hud->hand_x;
        hud->pad_1fc[1] = hud->hand_y;
        hud->tutorial_step = 5;
        hud->hand_anim = 5;
        hud->step_count = 5;
        break;
    case 4:
    case 5:
        hud->tutorial_scroll = arg;
        hud->tutorial_mode = action;
        break;
    default:
        hud->tutorial_target = 0;
        hud->tutorial_step = 0;
        hud->hand_anim = 0;
        hud->step_count = 0;
        hud->tutorial_mode = action;
        break;
    }
}

PVector3 CTerrainSceneNode_GetFaceNormal(World *world, const PVector3 *at);
void SDKUtils_setGraphics(void *batch);
void SDKGraphics_DisableScreenOffset(void *batch);
fixed Building_GetTypeYaw(s32 type, s32 faction);
const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model);
s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *model, P3D *gl);
void Utils_GetTM(const PVector3 *direction, const PVector3 *up, PMatrix3D *matrix);

// The selection rings, the order marker on the ground and the ghost of a building being placed.
// Returns the sprites drawn.
s32 cHUD_RenderSel(cHUD *hud, P3D *gl, bool on_water, bool skip)
{
    void *batch = g_App->data->batch;
    if (!hud->billboard_ready) {
        gl->glMatrixMode(0x1700);
        gl->glPushMatrix();
        gl->glLoadIdentity();
        gl->glRotatex(FIXED(90), FIXED(1), 0, 0);
        gl->glGetFixedv(0xba6, hud->billboard);
        gl->glPopMatrix();
        hud->billboard_ready = true;
    }
    SDKGraphics_ReInitGL(batch);
    gl->glDepthMask(0);
    SDKUtils_setGraphics(batch);
    SDKGraphics_DisableScreenOffset(batch);
    if (hud->state != 5 && hud->state != 8) {
        s32 count = SELECTION->count;
        cSprite *sprite = (cSprite *)g_SpriteTable[7];
        XSprite_SetGraphics(batch);
        if (!skip) {
            s32 drawn = 0;
            for (s32 i = 0; i < count; i++) {
                CEntity *unit = SELECTION->units[i];
                drawn += cHUD_RenderEntSel(hud, gl, batch, unit);
                if (!unit->GetAllegiance() && unit->GetTarget() >= 0) {
                    CEntity *target = Level_GetEntity(unit->GetTarget());
                    if (target)
                        drawn += cHUD_RenderEntSel(hud, gl, batch, target);
                }
            }
            if (hud->marker_frame == 1 || hud->marker_frame == 3) {
                if (on_water) {
                    gl->glDepthMask(1);
                    return drawn;
                }
                gl->glPushMatrix();
                PMatrix3D matrix;
                matrix.SetIdentity();
                PVector3 direction = AXIS_Y;
                if (hud->marker_frame == 1)
                    direction = CTerrainSceneNode_GetFaceNormal(CSceneManager::GetInstance()->world,
                                                  (const PVector3 *)&hud->marker_x);
                PVector3 up = AXIS_Z;
                Utils_GetTM(&direction, &up, &matrix);
                gl->glTranslatex(hud->marker_x, hud->marker_y, hud->marker_z);
                matrix.MultiplyGL(gl);
                gl->glMultMatrixx(hud->billboard);
                gl->glScalex(FIXED(19), FIXED(19), 0);
                XSprite_DrawAnimFrame(sprite, hud->marker_animation, hud->marker_time, 0, 0, 0);
                SDKGraphics_flush(batch);
                gl->glPopMatrix();
            }
            gl->glDepthMask(1);
            if (hud->pad_c & (on_water ^ 1)) {
                gl->glPushMatrix();
                gl->glTranslatex(hud->pad_1c.x, hud->pad_1c.y + 0x1999, hud->pad_1c.z);
                gl->glRotatex(Building_GetTypeYaw(hud->pad_8, g_PlayerFaction), 0, FIXED(1), 0);
                CMeshKeyFrameAnimation_Render(hud->markers[0], gl);
                if (hud->pad_8 == 10 || hud->pad_8 == 5) {
                    CMeshKeyFrameAnimation_Render(hud->markers[1], gl);
                    if (hud->pad_8 == 10) {
                        PVector3 offset = ZERO;
                        if (g_PlayerFaction == 0) {
                            offset.y += hud->markers[1]->mesh->muzzle_y;
                        } else {
                            const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(hud->markers[0]);
                            offset.y = offset.y + box->max.y - FIXED(0.5) - box->min.y;
                        }
                        gl->glTranslatex(offset.x, offset.y, offset.z);
                        CMeshKeyFrameAnimation_Render(hud->markers[2], gl);
                    }
                }
                gl->glPopMatrix();
                hud->pad_c = false;
            }
            return drawn;
        }
    }
    return 0;
}

extern s32 g_HudLayoutConstants, g_Hud_f71f4, g_Hud_f72bc, g_TooltipOffsetX, g_TooltipOffsetY, g_Hud_f72b0, g_Hud_f7170;
s32 Level_GetRepairStatus(s32 job);
bool Level_CanRepairBuilding(s32 slot);
s32 g_TargetReticleStep;
struct HudBarFrames { u16 width[1]; };
struct HudBarSprite { u8 pad_0[0x10]; u16 *widths; };

// A bar drawn as far as the entity's health goes: the frame's width is cut for the one draw.
static inline __attribute__((always_inline)) void DrawBar(cSprite *sprite, s32 full_frame, s32 frame, fixed fraction,
                                                          s32 colour, s32 x, s32 y)
{
    u16 full = ((HudBarSprite *)sprite)->widths[full_frame];
    (((HudBarSprite *)sprite)->widths + full_frame)[colour] = FixToInt(FixMul(fraction, IntToFix(full)));
    XSprite_DrawFrame(sprite, frame + colour, x, y, 0);
    (((HudBarSprite *)sprite)->widths + full_frame)[colour] = full;
}

// The repair button beside the selected building; job is its repair job, -1 without one.
static inline __attribute__((always_inline)) void ShowRepair(cHUD *hud, CEntity *entity, s32 *job, s32 x, s32 y,
                                                             bool target)
{
    if (*job >= 0) {
        if (Level_GetRepairStatus(*job) >= 0) {
            hud->repair_button->SetPressed(true);
            hud->repair_button->SetVisible(true);
            hud->repair_button->SetEnabled(false);
            hud->repair_button->SetPosition(x - g_TooltipOffsetX, y + g_TooltipOffsetY);
            if (*job >= 0)
                return;
        } else {
            *job = -1;
        }
    }
    hud->repair_button->SetPressed(false);
    hud->repair_button->SetVisible(true);
    if (Level_CanRepairBuilding(entity->slot)) {
        hud->repair_button->SetEnabled(false);
        hud->repair_button->SetPosition(x - g_TooltipOffsetX, y + g_TooltipOffsetY);
    } else {
        hud->repair_button->SetEnabled(true);
        hud->repair_button->SetPosition(x - g_TooltipOffsetX, y + g_TooltipOffsetY);
    }
}

// The health bar over an entity and the buttons beside it; target is the one under the finger.
void cHUD_RenderEntBar(cHUD *hud, P3D *gl, CEntity *entity, bool target)
{
    if (!entity->IsVisible())
        return;
    cSprite *sprite = (cSprite *)g_SpriteTable[7];
    entity->CalcScreenPos();
    s32 y = SCREEN(entity)->y;
    s32 x = SCREEN(entity)->x;
    fixed fraction = FixDiv(IntToFix(entity->GetLife()), IntToFix(entity->GetInitialLife()));
    s32 colour;
    if (fraction > FIXED(1)) {
        fraction = FIXED(1);
        colour = 0;
    } else if (fraction < 0) {
        fraction = 0;
        colour = 2;
    } else if (fraction > 0xcccc) {
        colour = 0;
    } else {
        colour = fraction < 0x4000 ? 2 : 1;
    }
    if (entity->kind == CLASS_BUILDING) {
        if (entity->GetSubType() != 8 && entity->GetSubType() != 15 && entity->GetSubType() != 16) {
            if (!(entity->flags & FLAG_FOGGED) || !g_SelectionManager->fog) {
                XSprite_DrawFrame(sprite, 48, x + g_Hud_f71f4, y + g_Hud_f72bc, 0);
                DrawBar(sprite, 86, 88, fraction, colour, x + g_Hud_f71f4, y + g_Hud_f72bc);
            }
        } else {
            if (target)
                goto reticle;
            hud->hint_widget->SetVisible(true);
            hud->hint_widget->SetPosition(x + g_TooltipOffsetX, y + g_TooltipOffsetY);
            goto buttons;
        }
    } else if (entity->kind == CLASS_UNIT) {
        entity->CalcScreenPos2(FIXED(4));
        s32 py = SCREEN(entity)->y;
        s32 px = SCREEN(entity)->x;
        if (entity->type == 28)
            py -= 15;
        XSprite_DrawFrame(sprite, 3, px + g_HudLayoutConstants, py, 0);
        s32 rank = entity->GetVeterancy();
        if (rank > 0)
            XSprite_DrawFrame(sprite, rank + 68, px + g_HudLayoutConstants, py, 0);
        DrawBar(sprite, 89, 85, fraction, colour, px + g_HudLayoutConstants, py);
    } else if (entity->kind == 10) {
        hud->hint_widget->SetVisible(true);
        hud->hint_widget->SetPosition(x + g_TooltipOffsetX, y + g_TooltipOffsetY);
    } else if (entity->kind == 11) {
        if (((u8 *)entity)[0x184]) {
            if (!(entity->flags & FLAG_FOGGED) || !g_SelectionManager->fog) {
                XSprite_DrawFrame(sprite, 48, x + g_Hud_f71f4, y + g_Hud_f72bc, 0);
                DrawBar(sprite, 86, 88, fraction, colour, x + g_Hud_f71f4, y + g_Hud_f72bc);
            }
            if (!entity->GetAllegiance() && !target) {
                hud->sell_button->SetVisible(true);
                hud->sell_button->SetPosition(x + g_TooltipOffsetX, y + g_TooltipOffsetY);
                ShowRepair(hud, entity, (s32 *)((u8 *)entity + 0x17c), x, y, target);
                if (entity->status == 5)
                    hud->repair_button->SetVisible(false);
            }
        }
        hud->hint_widget->SetVisible(true);
        hud->hint_widget->SetPlacedSlot((s32)entity);
        hud->hint_widget->SetPosition(x + g_Hud_f72b0, y + g_Hud_f7170);
    } else if (entity->kind == 9) {
        if (target)
            goto reticle;
        hud->hint_widget->SetVisible(true);
        hud->hint_widget->SetPosition(x + g_TooltipOffsetX, y + g_TooltipOffsetY);
        goto buttons;
    }
    if (target) {
reticle:
        XSprite_DrawAnimFrame(sprite, 0, g_TargetReticleStep, x, y, 0);
    }
buttons:
    if (entity->kind != CLASS_BUILDING || entity->GetAllegiance() || target)
        return;
    s32 type = entity->GetSubType();
    if (type == 15 || type == 8 || type == 16 || entity->status == 0)
        return;
    if (hud->widgets[hud->hide_arrow]->GetFlags() & 4)
        return;
    hud->sell_button->SetVisible(true);
    hud->sell_button->SetPosition(x + g_TooltipOffsetX, y + g_TooltipOffsetY);
    if (entity->kind == CLASS_UNIT)
        return;
    ShowRepair(hud, entity, (s32 *)((u8 *)entity + 0x120), x, y, target);
    if (entity->status == 5)
        hud->sell_button->SetVisible(false);
}

struct HudEvent { s32 pad_0[2]; s32 ms; };
struct HudWidgetCalls {                 // the slots of cHUDItem that have no arguments in the shared header
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void Update(s32 ms);                                // vt+0x10
    virtual void v14(); virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24(); virtual void v28();
    virtual void v2c();
    virtual void Drag(s32 x, s32 y);                            // vt+0x30
};
struct HudButtonAnims {
    u8 pad_0[0x84];
    s32 animation_time;                 // 0x84
    u8 pad_88[0xa0 - 0x88];
    s32 open_anim, close_anim;          // 0xa0
};
extern Objective g_Objectives[];
extern s32 g_ObjectiveCount, g_Hud_f72dc, g_Hud_f725c, g_EjectSlotLayoutA, g_SquadCounts[];
s32 UtilEntity_Objective_Find(s32 id);
s32 Level_HasPower(s32 owner);
void cFastCQueue_tHUDText_DeQ(EventRing *ring);
s32 XSprite_GetAnimFrameXOff(void *sprite, s32 animation, s32 time);

extern s32 g_Hud_4e1860, g_SuperWeaponButtonLayoutX, g_SuperWeaponButtonLayoutY, g_Hud_4e186c;    // left, top, spacing, size
extern s32 g_Hud_4e1908, g_Hud_f712c, g_EjectSlotLayoutA, g_EjectSlotLayoutB, g_ScreenHeight;       // left, top, width, the iPad's gap

cHUDData::cHUDData() : on_screen_count(0), pad_c(0), fog(true), countdown(0), event_ring(4)
{
    count = 0;
    for (s32 i = 0; i < 3; i++) {
        super_weapon_slots[i].id = -1;
        super_weapon_slots[i].charge = 0;
        super_weapon_slots[i].wait = 2000;
        super_weapon_slots[i].title = 613;
        super_weapon_slots[i].tooltip_ms = -1;
        super_weapon_slots[i].tooltip_type = 612;
        super_weapon_slots[i].tooltip_faction = 4;
        super_weapon_slots[i].x0 = g_Hud_4e1860 + g_SuperWeaponButtonLayoutY * i;
        super_weapon_slots[i].x1 = super_weapon_slots[i].x0 + g_Hud_4e186c;
        super_weapon_slots[i].y0 = g_SuperWeaponButtonLayoutX;
        super_weapon_slots[i].y1 = g_SuperWeaponButtonLayoutX + g_Hud_4e186c;
    }
    for (s32 i = 0; i < 4; i++)
        saved_1a24[i] = 5000;
    for (s32 i = 0; i < 5; i++) {
        powers[i].id = -1;
        powers[i].charge = 0;
        powers[i].wait = 0;
        powers[i].tooltip_ms = -1;
        powers[i].tooltip_faction = 0;
        powers[i].x0 = g_Hud_4e1908 + g_EjectSlotLayoutA * i;
        powers[i].x1 = powers[i].x0 + g_EjectSlotLayoutA;
        powers[i].y0 = g_Hud_f712c;
        powers[i].y1 = g_ScreenHeight;
    }
    powers[2].x0 = g_Hud_4e1908 - g_EjectSlotLayoutA;
    powers[2].x1 = g_Hud_4e1908;
    if (isIPad()) {
        powers[1].x0 = g_EjectSlotLayoutB + g_EjectSlotLayoutA;
        powers[1].x1 = powers[1].x0 + g_EjectSlotLayoutA;
        powers[1].y0 = g_Hud_f712c - 2;
        powers[2].x0 = g_EjectSlotLayoutB + g_EjectSlotLayoutA;
        powers[2].x1 = powers[1].x0 + g_EjectSlotLayoutA;
        powers[2].y0 = g_Hud_f712c - 2;
        powers[3].x0 = g_EjectSlotLayoutB + g_EjectSlotLayoutA;
        powers[3].x1 = powers[3].x0 + g_EjectSlotLayoutA;
        powers[3].y0 = g_Hud_f712c - 2;
    }
    powers[1].title = 629;
    powers[1].tooltip_type = 628;
    powers[2].title = 631;
    powers[2].tooltip_type = 630;
    powers[0].title = 607;
    powers[0].tooltip_type = 606;
    for (s32 i = 0; i < 48; i++)
        beams[i].age = -1;
    for (s32 i = 0; i < 8; i++) {
        attached_meshes[i].slot = -1;
        attached_meshes[i].model = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        radar_pings[i].age = -1;
        radar_pings[i].animation = -1;
    }
    pickable_count = 0;
    v20 = 1;
    v24 = 1;
    PMemSet(on_screen, 0, 512);
    PMemSet(on_screen + 128, 0, 512);
}

static inline __attribute__((always_inline)) void ResetTouch(TouchState *touch)
{
    touch->pad_58 = 1;
    touch->pad_60 = 1;
    touch->pad_64 = 1;
    touch->pad_1c = 0;
    touch->pad_18 = 0;
    touch->pad_48 = 0;
    touch->pad_44 = 0;
    touch->pad_54 = 0;
}

// Every frame: the timers of the controls, the squad buttons, and what a finger that is down or lifted hits.
void cHUD_Update(cHUD *hud, s32 ms)
{
    if (g_CinematicSkipFast)
        ResetTouch(CKeyController_GetInstance());
    if (hud->state == 5 || hud->state == 6)
        ((s32 *)CSceneManager::GetInstance()->camera)[2] = FIXED(60.8);
    if ((u32)hud->state <= 1 || hud->state == 6)
        ((u8 *)AudioMessageQuerry_instance())[0xa0] = 1;
    else
        ((u8 *)AudioMessageQuerry_instance())[0xa0] = 0;
    cHUD_SkipCutSceneFadeOut(hud, ms);
    SELECTION->fog = !(*(u32 *)SELECTION->pad_14 >> 8 & 1);
    TouchState *touch = CKeyController_GetInstance();
    if (g_RedAlert3->screen != 3 && hud->state != 4)
        SELECTION->countdown -= ms;
    if (SELECTION->countdown > 0) {
        hud->countdown_widget->SetVisible(true);
    } else {
        SELECTION->countdown = 0;
        hud->countdown_widget->SetVisible(false);
    }
    hud->anim_ms += ms;
    hud->message_ms += ms;
    {
        EventRing *ring = &SELECTION->event_ring;
        s32 count = ring->v08;
        for (s32 i = 0; i < count; i++) {
            HudEvent *event = (HudEvent *)SELECTION->event_ring.data
                              + ((i + SELECTION->event_ring.v0c) & SELECTION->event_ring.v10);
            event->ms -= ms;
            if (event->ms < 0) {
                i--;
                count--;
                cFastCQueue_tHUDText_DeQ(&SELECTION->event_ring);
            }
        }
    }
    for (s32 i = hud->widgets.getLength() - 1; i >= 0; i--)
        ((HudWidgetCalls *)hud->widgets[i])->Update(ms);
    if (SELECTION->count > 0 && !SELECTION->units[0]->GetAllegiance() && SELECTION->units[0]->kind == CLASS_UNIT) {
        hud->add_to_squad_button->SetVisible(true);
        if (hud->has_retreat_point)
            hud->retreat_button->SetVisible(true);
        else
            hud->retreat_button->SetVisible(false);
    } else {
        hud->add_to_squad_button->SetVisible(false);
        hud->retreat_button->SetVisible(false);
        hud->add_to_squad_button->SetState(0);
    }
    s32 x = touch->pad_44;
    s32 y = touch->pad_48;
    if (touch->pad_58 != 2) {
        if (touch->pad_58 == 296) {
            x = *(s32 *)&touch->pad_4c[0];
            y = *(s32 *)&touch->pad_4c[4];
        } else if (touch->pad_58 == 598) {
            x = *(s32 *)&touch->pad_4c[0];
            y = *(s32 *)&touch->pad_4c[4];
        } else {
            x = y = -1000;
        }
    }
    // the squad buttons: a tap while adding puts the selected units in that squad
    for (s32 squad = 1; squad <= 3; squad++) {
        s32 i = squad - 1;
        if (g_Hud->mode_armed && hud->mode == 15 && hud->state != 6 && hud->squad_tabs[i]->v34(x, y)) {
            hud->squad_tabs[i]->SetPressed(true);
            hud->squad_flash_mask[i] = 0;
            hud->squad_flash_step[i] = 0;
            s32 count = SELECTION->count;
            for (s32 j = 0; j < count; j++) {
                CEntity *unit = SELECTION->units[j];
                if (unit->kind == CLASS_UNIT) {
                    Squad_RemoveUnit(unit);
                    Level_Group_Add(unit, squad);
                    cHUDData_SelectByGroup(SELECTION, squad);
                    hud->squad_flash_mask[i] |= unit->IsAirUnit() ? 4 : (unit->GetArmour() ? 2 : 1);
                }
            }
            HUD_HandleModeTap(hud, x, y, 0, 0, 0);
            ResetTouch(touch);
            x = y = -1000;
        }
        if (g_SquadCounts[squad] == 0) {
            if (hud->squad_tabs[i]->GetState() == 0 || hud->squad_tabs[i]->GetState() == 3) {
                hud->squad_tabs[i]->SetEnabled(true);
            } else {
                hud->squad_tabs[i]->SetState(3);
                hud->squad_tabs[i]->v58(0);
            }
        } else {
            hud->squad_tabs[i]->SetEnabled(false);
            if (g_ActiveSquad == squad) {
                if (hud->squad_tabs[i]->GetState() != 1 && hud->squad_tabs[i]->GetState() != 2) {
                    hud->squad_tabs[i]->SetState(2);
                    hud->squad_tabs[i]->v58(1);
                }
            } else if (hud->squad_tabs[i]->GetState() != 0 && hud->squad_tabs[i]->GetState() != 3) {
                hud->squad_tabs[i]->SetState(3);
                hud->squad_tabs[i]->v58(0);
            }
        }
    }
    for (s32 i = 0; i < 3; i++) {
        if (SELECTION->super_weapon_slots[i].id < 0)
            break;
        if (SELECTION->super_weapon_slots[i].charge < SELECTION->super_weapon_slots[i].wait) {
            SELECTION->super_weapon_slots[i].charge += ms;
            if (SELECTION->super_weapon_slots[i].charge > SELECTION->super_weapon_slots[i].wait)
                SELECTION->super_weapon_slots[i].charge = SELECTION->super_weapon_slots[i].wait;
        }
        if (SELECTION->super_weapon_slots[i].tooltip_ms > 0)
            SELECTION->super_weapon_slots[i].tooltip_ms -= ms;
    }
    for (s32 i = 0; i < 5; i++) {
        if (SELECTION->powers[i].id < 0)
            break;
        if (SELECTION->powers[i].tooltip_ms > 0)
            SELECTION->powers[i].tooltip_ms -= ms;
        if (SELECTION->powers[i].id == 75 && SELECTION->powers[i].wait > 0 && hud->state == 1)
            SELECTION->powers[i].wait -= ms;
    }
    if (touch->pad_58 == 8 || touch->pad_58 == 2 || touch->pad_58 == 598) {
        if (hud->state == 4) {
            for (s32 i = 0; i < hud->message_list.getLength(); i++)
                if (hud->message_list[i])
                    ((HudWidgetCalls *)hud->message_list[i])->Drag(touch->pad_18, touch->pad_1c);
        }
        if (touch->pad_58 == 2 && g_RedAlert3->screen != 3 && hud->skip_button->v2c(x, y, 0) == 1) {
            for (s32 i = 0; i < hud->message_list.getLength(); i++)
                if (hud->message_list[i] && !(hud->message_list[i]->GetFlags() & 4))
                    hud->message_list[i]->DoAction();
            ResetTouch(touch);
            goto timers;
        }
    }
    if (touch->pad_58 == 2 && hud->menu_button->v2c(x, y, 0) == 1) {
        ResetTouch(touch);
        goto timers;
    }
    if ((touch->pad_58 == 2 || touch->pad_58 == 296) && hud->state != 5 && hud->state != 8 && hud->state != 6) {
        bool held = touch->pad_58 == 296;
        for (s32 i = 0; i < hud->message_list.getLength(); i++) {
            cHUDItem *message = hud->message_list[i];
            if (message && message->v2c(x, y, 0) == 1) {
                touch->pad_58 = 1;
                touch->pad_1c = 0;
                touch->pad_18 = 0;
                touch->pad_54 = 0;
                return;
            }
        }
        if (g_RedAlert3->screen != 3 && hud->state != 4) {
            for (s32 i = hud->widgets.getLength() - 1; i >= 0; i--) {
                if (hud->widgets[i]->v2c(x, y, held) == 1) {
                    if (!held)
                        ResetTouch(touch);
                    break;
                }
            }
            for (s32 i = 0; i < 3; i++) {       // the super weapons
                HudPower *slot = &SELECTION->super_weapon_slots[i];
                if (slot->id < 0)
                    break;
                if (slot->charge >= slot->wait && slot->x0 <= x && x <= slot->x1 && slot->y0 <= y
                    && y <= slot->y1) {
                    if (held) {
                        SELECTION->super_weapon_slots[i].tooltip_ms = 3000;
                    } else {
                        HUD_DispatchAction(hud, 0, 4, slot->id);
                        ResetTouch(touch);
                    }
                    break;
                }
            }
            // the powers, in a column that leaves a gap for the ones not yet unlocked
            s32 offset = hud->retreat_button->vc4(4) ? -g_EjectSlotLayoutA : 0;
            for (s32 i = 0; i < 5; i++) {
                if (SELECTION->powers[i].id < 0)
                    break;
                if (!((s32)SELECTION->powers_shown >> i & 1)) {
                    offset -= g_EjectSlotLayoutA;
                } else {
                    if (isIPad())
                        offset = 0;
                    s32 px = x - offset;
                    HudPower *slot = &SELECTION->powers[i];
                    if (slot->x0 <= px && px <= slot->x1 && slot->y0 <= y && y <= slot->y1) {
                        if (held) {
                            SELECTION->powers[i].tooltip_ms = 3000;
                        } else {
                            HUD_DispatchAction(hud, 0, 5, SELECTION->powers[i].id);
                            ResetTouch(touch);
                        }
                        break;
                    }
                }
            }
            for (s32 i = 0; i < g_ObjectiveCount; i++) {
                if (g_Objectives[i].state == 1) {
                    hud->marker_buttons[g_Objectives[i].kind]->SetVisible(true);
                    hud->marker_buttons[g_Objectives[i].kind]->SetPosition(g_Objectives[i].pad_28[0],
                                                                           g_Objectives[i].pad_28[1]);
                    if (hud->marker_buttons[g_Objectives[i].kind]->v2c(x, y, 0) == 1) {
                        // a tapped mark says its objective again, or the one it stands for
                        s32 text = g_Objectives[i].text;
                        bool say = true;
                        if (text < 0) {
                            s32 other = UtilEntity_Objective_Find(g_Objectives[i].marker);
                            if (other > 0)
                                text = g_Objectives[other].text;
                            else
                                say = false;
                        }
                        if (say) {
                            HudMessage message;
                            message.text = text;
                            message.name = -1;
                            message.ms = 5000;
                            cFastCQueue_tHUDText_EnQ(&SELECTION->event_ring, &message);
                        }
                        hud->marker_buttons[g_Objectives[i].kind]->SetVisible(false);
                        ResetTouch(touch);
                        break;
                    }
                    hud->marker_buttons[g_Objectives[i].kind]->SetVisible(false);
                }
            }
        }
    }
timers:
    for (s32 i = 0; i < 4; i++) {
        if (hud->unused_284[i] > 0 && Level_HasPower(0))
            hud->unused_284[i]--;
    }
    // the phone: the menu button makes room for the lists that are open
    if (!isIPad() && (g_RedAlert3->screen == 1 || g_RedAlert3->screen == 3)) {
        s32 menu_y = hud->menu_button->y;
        s32 list_time = ((HudButtonAnims *)hud->widgets[hud->build_list])->animation_time;
        s32 list_state = hud->widgets[hud->build_list]->GetState();
        s32 strip_time = ((HudButtonAnims *)hud->widgets[hud->category_strip])->animation_time;
        s32 strip_state = hud->widgets[hud->category_strip]->GetState();
        cHUDItem *strip = hud->widgets[hud->category_strip];
        s32 strip_width;
        if ((u32)(strip_state - 1) <= 1)
            strip_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6], ((HudButtonAnims *)strip)->open_anim, strip_time);
        else
            strip_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6], ((HudButtonAnims *)strip)->close_anim, strip_time);
        s32 menu_x;
        if (strip->GetFlags() & 4) {
            menu_x = g_Hud_f725c;
        } else {
            s32 list_width;
            if ((u32)(list_state - 1) <= 1)
                list_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6],
                                            ((HudButtonAnims *)hud->widgets[hud->build_list])->open_anim, list_time);
            else
                list_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6],
                                            ((HudButtonAnims *)hud->widgets[hud->build_list])->close_anim, list_time);
            menu_x = strip_width + g_Hud_f72dc + list_width;
        }
        hud->menu_button->SetPosition(menu_x, menu_y);
    }
}
