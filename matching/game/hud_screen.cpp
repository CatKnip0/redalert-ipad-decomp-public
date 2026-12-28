// The free functions of the in-game screen: orders from the HUD, hints, messages, what is drawn over the units, and the widgets.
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
extern s32 g_EvaVoiceTable[];
void MenuManager_RefreshContinue(MenuManager *manager);
void Event_win();
void *NetPacker_EncapsulatePacketGameOver(s32 won);
void EA_SdkTrackingCall(s32 event);
bool isIPad();
extern s32 g_SkipButtonX, g_SkipButtonCutsceneY, g_SkipButtonY, g_LetterboxBarHeight;

void cHUDData_MoveTo(void *selection, fixed x, fixed y, fixed z, s32 a);
void cHUDData_MarkUnSelectAll();
void cHUDData_MarkUnSelectAll(CSelectionManager *selection);
void Level_Group_Select(s32 squad);
void Squad_RemoveUnit(CEntity *unit);
void Level_Group_Add(CEntity *unit, s32 group);
bool cHUDData_ComputeGravity(cHUDData *selection);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
extern "C" void *memcpy(void *to, const void *from, u32 size);
void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 a, CEntity *target);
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
    u8 pad_94[0xac - 0x94]; bool moved;
    void SetTarget(PVector3 to) { target = to; moved = true; }
};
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

void cHUDData_MoveTo(void *selection, const PVector3 &at, s32 a)
{
    cHUDData_MoveTo(selection, at.x, at.y, at.z, a);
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
    for (s32 i = index; i < 7; i++)
        data->attached_meshes[i] = data->attached_meshes[i + 1];
}

void cHUDData_RemBlip(cHUDData *data, s32 index)
{
    for (; index < 4; index++)
        data->radar_pings[index] = data->radar_pings[index + 1];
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
    FingerPoint from = hud->finger_from[finger];
    hud->fingers[finger].x = (s32)((float)from.x + (float)(x - from.x) * t);
    hud->fingers[finger].y = (s32)((float)from.y + (float)(y - from.y) * t);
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
static inline bool FogHides(CEntity *building) { return (building->flags & FLAG_FOGGED) && g_SelectionManager->fog; }
s32 cHUD_RenderPower(cHUD *hud, P3D *gl, s32 ms)
{
    cSprite *sprite = (cSprite *)g_SpriteTable[7];
    XSprite_SetGraphics(g_App->data->batch);
    s32 steps = XSprite_GetAnimLength(sprite, 8);
    for (s32 i = 0; i < g_SelectionManager->on_screen_count; i++) {
        CBuilding *building = (CBuilding *)g_SelectionManager->on_screen[i];
        if (!FogHides(building) && building->kind == CLASS_BUILDING) {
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
static inline bool IsTurnedProp(s32 id)
{
    if (id > 66) {
        if (id <= 71)
            return true;
    } else if (id == 6) {
        return true;
    }
    return false;
}

s32 cHUD_RenderEntSel(cHUD *hud, P3D *gl, void *batch, CEntity *entity)
{
    if (!entity->IsVisible() || entity->GetSelFrame() >= g_BracketFrame)
        return 0;
    entity->SetSelFrame(g_BracketFrame);
    fixed z = entity->position.z;
    fixed y = entity->position.y;
    fixed x = entity->position.x;
    if (entity->kind == CLASS_BUILDING && IsSite(entity)) {
        z = ((CBuilding *)entity)->crane_pos.z;
        y = ((CBuilding *)entity)->crane_pos.y;
        x = ((CBuilding *)entity)->crane_pos.x;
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
            if (entity->kind == 11 && IsTurnedProp(((HudModel *)entity->body)->id))
                gl->glRotatex(FIXED(45), 0, FIXED(1), 0);
            gl->glRotatex(entity->prop_angle, 0, FIXED(1), 0);
        } else {
            gl->glRotatex(((CBuilding *)entity)->facing_yaw, 0, FIXED(1), 0);
        }
        gl->glMultMatrixx(hud->billboard);
        switch (entity->kind) {
        case 10:
            frame = 0;
            break;
        case 0:
        case 2:
            frame = -1;
            break;
        case 11:
            frame = 34;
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
            hud->skip_button->SetEnabled(false);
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
    if (hud->state != 4 && hud->state != 5 && hud->state != 8 && hud->state != 6 && hud->state != 7) {
        CCamera *camera = CSceneManager::GetInstance()->camera;
        if (camera)
            camera->SetState(0);
        hud->menu_button->SetVisible(true);
    } else {
        hud->menu_button->SetVisible(false);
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

void HUD_ShowMessage(cHUD *hud, s32 x, s32 y, s32 style, s32 text, s32 title, s32 portrait, s32 side, s32 phase, s32 kind)
{
    void *sprite;
    switch (kind) {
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
        case 0:
            sprite = g_SpriteTable[0x1a];
            break;
        case 1:
            sprite = g_SpriteTable[0x1b];
            break;
        case 2:
            sprite = g_SpriteTable[0x1c];
            break;
        default:
            sprite = 0;
            break;
        }
        break;
    case 2:
        cHUD_GoVictory(hud, false);
        return;
    case 3:
        cHUD_GoDefeat(hud, false);
        return;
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

// The scripted scenes and the end of a mission: no orders, nothing drawn over the units.
static inline bool Covered(cHUD *hud)
{
    if (hud->state == 5)
        return true;
    if (hud->state == 8)
        return true;
    return false;
}

s32 cHUD_RenderLines(cHUD *hud, P3D *gl)
{
    void *batch = g_App->data->batch;
    gl->glDepthMask(false);
    SDKGraphics_ReInitGL(batch);
    if (hud->state != 5)
    if (hud->state != 8) {
        s32 count = SELECTION->count;
        for (s32 i = 0; i < count; i++) {
            CEntity *unit = SELECTION->units[i];
            if (unit->GetAllegiance() != 0)
                continue;
            s32 slot = unit->GetTarget();
            if (slot >= 0) {
                CEntity *target = Level_GetEntity(slot);
                if (target) {
                    if (unit->GetAction() == ORDER_ENTER_GARRISON)
                        RenderLine(gl, &unit->position, &target->position, 0, 0xff, 0, 0x7f);
                    else
                        RenderLine(gl, &unit->position, &target->position, 0xff, 0, 0, 0x7f);
                }
            } else {
                if (unit->kind == CLASS_UNIT) {
                    if (unit->status == STATUS_MOVE)
                        RenderLine(gl, &unit->position, &unit->move_start, 0, 0xff, 0, 0x7f);
                } else if (unit->kind == CLASS_BUILDING && unit->status != 5) {
                    PVector3 rally = *((CBuilding *)unit)->GetRallyPos();
                    PVector3 away = rally - unit->position;
                    if (away.LengthSqrSafe() > IntToFix(5))
                        RenderLine(gl, &unit->position, &rally, 0, 0xff, 0xff, 0x7f);
                }
            }
        }
    }
    gl->glDepthMask(true);
    return 0;
}

// The baked shadows of everything on the screen and everything remembered under the fog, one layer at a time.
static inline bool OnOtherLayer(CEntity *entity, bool ground)
{
    if (ground && entity->layer != 0)
        return true;
    else if (ground || entity->layer != 0)
        return false;
    else
        return true;
}

s32 DrawEntityShadows(cHUD *hud, P3D *gl, bool ground)
{
    for (s32 i = 0; i < g_SelectionManager->on_screen_count; i++) {
        CEntity *entity = g_SelectionManager->on_screen[i];
        if (!OnOtherLayer(entity, ground)) {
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
                    fixed z = entity->position.z;
                    fixed x = entity->position.x;
                    fixed y = entity->position.y;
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
        if (!OnOtherLayer(entity, ground)) {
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
                    fixed z = entity->position.z;
                    fixed x = entity->position.x;
                    fixed y = entity->position.y;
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
    return 0;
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
    hud->point_x = x1;
    hud->point_y = y1;
    if (!hud->drag_rect_shown) {
        hud->drag_rect_shown = true;
        hud->drag_start.x = x0;
        hud->drag_start.y = y0;
    }
    hud->drag_end.x = x0;
    hud->drag_end.y = y0;
    hud->tutorial_mode = 1;
    hud->tutorial_step = 0;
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
void cHUD::FocusSelection()
{
    if (cHUDData_ComputeGravity((cHUDData *)this)) {
        HudCamera *camera = (HudCamera *)CSceneManager::GetInstance()->camera;
        PVector3 along = camera->direction;
        PVector3 offset = Vec16_16_Scale(along, FixDiv(camera->height, Abs(along.y)));
        camera->SetTarget(((cHUDData *)this)->camera_offset - offset);
    }
}

void cHUDData_SelectByGroup(cHUDData *selection, s32 squad)
{
    if (!Covered(g_Hud) && g_ActiveSquad != squad) {
        cHUDData_MarkUnSelectAll((CSelectionManager *)selection);
        Level_Group_Select(squad);
    } else if (!Covered(g_Hud)) {
        Level_Group_Select(squad);
        ((cHUD *)selection)->FocusSelection();
    }
}

static inline bool InTab(const s32 *rect, s32 x, s32 y)
{
    if (x < rect[0])
        return false;
    if (x > rect[1])
        return false;
    if (y < rect[2])
        return false;
    if (y > rect[3])
        return false;
    return true;
}

struct TabRects {                       // where a group button can be touched, shut and open
    u8 pad_0[0x24];
    s32 shut[4];                        // 0x24
    u8 pad_34[0x90 - 0x34];
    s32 open[4];                        // 0x90
};

void cHUD_DoDrop(cHUD *hud, s32 x, s32 y)
{
    for (s32 group = 0; group < 3; group++) {
        cHUDButton *tab = hud->squad_tabs[group];
        s32 state = tab->GetState();
        s32 left = hud->marker_x - 0x28;
        s32 *rect = state != 1 ? ((TabRects *)tab)->shut : ((TabRects *)hud->squad_tabs[group])->open;
        if (left < 5)
            left = 5;
        if (InTab(rect, left, y - 0x23)) {
            hud->squad_tabs[group]->SetPressed(true);
            s32 count = SELECTION->count;
            for (s32 i = 0; i < count; i++) {
                CEntity *unit = SELECTION->units[i];
                if (unit->kind == CLASS_UNIT) {
                    Squad_RemoveUnit(unit);
                    Level_Group_Add(unit, group + 1);
                    cHUDData_SelectByGroup(SELECTION, group + 1);
                    *(PVector3 *)&hud->drop_x = *(PVector3 *)&hud->marker_x;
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
struct WidgetRect { s32 x0, x1, y0, y1; };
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
s32 SDKUtils_getLineSize(CTextManager *manager);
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

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ABS(a) ((a) < 0 ? -(a) : (a))

static inline __attribute__((always_inline)) void Batch_SetScreenMode(SpriteBatch *batch)
{
    if (!batch->screen_mode) {
        batch->origin_y = batch->saved_origin_y;
        batch->origin_x = batch->saved_origin_x;
        batch->scale_x = batch->saved_scale_x;
        batch->screen_mode = true;
    }
}
static inline __attribute__((always_inline)) void Batch_SetColour(SpriteBatch *batch, u8 r, u8 g, u8 b, u8 a)
{
    u32 wanted = b | g << 8 | r << 16 | a << 24;
    if (batch->colour != wanted) {
        SDKGraphics_flush(batch);
        batch->colour = wanted;
    }
}

// The whole in-game screen, once a frame. Returns the triangles drawn.

static inline __attribute__((always_inline)) void DeleteAll(CAutoVec<cHUDItem *> &list)
{
    for (s32 i = 0, n = list.getLength(); i < n; i++) {
        if (list[i]) {
            delete list[i];
            list[i] = 0;
        }
    }
}
#define DELETE_ONE(p)   \
    do {                \
        if (p) {        \
            delete p;   \
            p = 0;      \
        }               \
    } while (0)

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

void SDKGraphics_fill_rect(void *batch, s32 x, s32 y, s32 width, s32 height)
{
    if (((SpriteBatch *)batch)->mode != 9) {
        SDKGraphics_flush(batch);
        ((SpriteBatch *)batch)->mode = 9;
    }
    SpriteBatch_AddRect(batch, x, y, width + x, height + y);
}

static inline void Say(cHUDData *data, s32 text, s32 name)
{
    HudMessage message;
    message.text = text;
    message.name = name;
    message.ms = 5000;
    cFastCQueue_tHUDText_EnQ(&data->event_ring, &message);
}

void HUD_SellCommand(s32 name)
{
    Say(SELECTION, 0x1f0, name);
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
void cHUDData_SelectByScreen(CSelectionManager *manager, s32 x0, s32 y0, s32 x1, s32 y1);

static inline s32 SideOf(s32 faction)
{
    if (faction == 1 || faction == 2)
        return faction;
    return 0;
}

static inline bool NoTaps(cHUD *hud)
{
    if (hud->state == 5)
        return true;
    if (hud->state == 8)
        return true;
    if (hud->state == 4)
        return true;
    return false;
}

static inline s32 SideFor(s32 faction)
{
    switch (faction) {
    case 1:
        return 1;
    case 2:
        return 2;
    }
    return 0;
}

void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 a, CEntity *target)
{
    if (NoTaps(hud))
        return;
    hud->mode_armed = false;
    s32 side = SideFor(g_PlayerFaction);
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
            cHUDData_MoveTo(g_SelectionManager, x, y, z, a);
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
        cHUDData_SelectByScreen(g_SelectionManager, hud->drag_start.x, hud->drag_start.y, hud->drag_end.x, hud->drag_end.y);
        break;
    case 15:
        hud->add_to_squad_button->SetState(0);
        break;
    case 16:
        RefundUnit(hud->placement->GetItemType());
        {
            cHUDItem *button = hud->placement;
            button->SetProductionSlot(-1);
            if (((s32 *)button)[13])
                button->ClearRepeats();
        }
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
class CKeyController { public: static void ResetInline(); };
void CAutoVec_cHUDItemPtr_Delete(CAutoVec<cHUDItem *> *list, s32 at);
void ResolveRandomFaction();
void Level_ReloadLevel(s32 stage, s32 a);
const void *GetBuildingAnimEntry(s32 type, s32 a, s32 faction);
void cHUDData_AddSWeapon(cHUDData *selection, s32 type);
s32 Level_AddTrainTasks(s32 type, s32 a, s32 b, cHUDButton *button);
s32 StartBuilding(s32 type, s32 x, s32 z, s32 a, s32 faction, s32 b, cHUDButton *button);
s32 Level_AddRepairTask(s32 slot, s32 faction, s32 type);
void Level_RemRepairTask(s32 job);
const void *Utils_GetBuildingName(s32 type, s32 faction);
void RefundUnit(s32 type);
void *NetPacker_EncapsulateSellBuilding(s32 id);
void cHUDData_SelectByScreen(CSelectionManager *manager, s32 x0, s32 y0, s32 x1, s32 y1);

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
                    return;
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
            switch (hud->pad_8) {
            case 10: {
                const void *mesh1 = GetBuildingAnimEntry(11, 0, g_PlayerFaction);
                hud->markers[1]->SetBuildingAnimation(mesh1, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
                const void *mesh2 = GetBuildingAnimEntry(12, 0, g_PlayerFaction);
                hud->markers[2]->SetBuildingAnimation(mesh2, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[2], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
                break;
            }
            case 5: {
                const void *mesh1 = GetBuildingAnimEntry(6, 0, g_PlayerFaction);
                hud->markers[1]->SetBuildingAnimation(mesh1, -1, -1);
                CMeshKeyFrameAnimation_UpdateAnimTexData(hud->markers[1], CBuilding::GetColorScheme(0, g_PlayerFaction), 0);
                break;
            }
            }
        }
        CSceneManager::GetInstance()->world->terrain->show_footprints = 1;
        g_DbgTerrainShadeMode = 1;
        PlayEvaEvent(0, 5);
        break;
    }
    case 9:                             // train a unit
        {
        s32 slot = Level_AddTrainTasks(arg, -1, 0, button);
        button->SetProductionSlot(slot);
        button->SetParam(4, slot);
        if (slot < 0) {
            if (slot == -2)
                button->SetParam(8, 9);
            else
                button->SetParam(8, 0);
            button->ClearRepeats();
        }
        }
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
        } else if (SELECTION->units[0]->kind == 11 && !SELECTION->units[0]->GetAllegiance()) {
            SELECTION->units[0]->SellBuilding();
            if (g_RedAlert3->online == 1)
                ((HudOpponent *)g_RedAlert3->GetOpponent())->WriteSellBuilding(NetPacker_EncapsulateSellBuilding(*(s16 *)&SELECTION->units[0]->slot));
        }
        break;
    }
    case 17:                            // the pause menu; an online player is told
        g_RedAlert3->SetAppState(3);
        if (g_RedAlert3->online != 1)
            return;
        if (!g_RedAlert3->GetOpponent())
            return;
        if (!((HudOpponent *)g_RedAlert3->GetOpponent())->Info())
            return;
        ((WifiInterface *)((HudOpponent *)g_RedAlert3->GetOpponent())->Info())->SendSystemMessage(10);
        g_MenuManager->FindById(34)->FindComponent(0x835)->Enable();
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
    case 12:                            // the message window's button: act on and remove every message
        for (s32 i = g_Hud->message_list.getLength() - 1; i >= 0; i--) {
            cHUDItem *message = hud->message_list[i];
            if (message) {
                if (message->GetKind() == 5 || message->GetKind() == 6) {
                    MenuManager *menus = g_MenuManager;
                    menus->ShowScreen(0, 0);
                    menus->ShowScreen(1, 0);
                    menus->ScheduleScreenSwitch(1);
                    g_RedAlert3->SetAppState(5);
                } else if (message->GetKind() == 3) {
                    ResolveRandomFaction();
                    Level_ReloadLevel(-1, 0);
                } else if (message->GetKind() == 2) {
                    g_RedAlert3->SetAppState(5);
                    MenuManager *menus = g_MenuManager;
                    switch (g_PlayerFaction) {
                    case 1: menus->SelectComponent(501); break;
                    case 2: menus->SelectComponent(502); break;
                    case 0: menus->SelectComponent(500); break;
                    }
                    menus->ShowScreen(0, 0);
                    menus->SelectComponent(503);
                } else if (message->GetKind() == 0) {
                    if (hud->previous_state == 6 && hud->state == 4)
                        hud->skip_draw = true;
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
            CKeyController::ResetInline();
        break;
    case 13:                            // drag a selection box
        hud->mode_armed = true;
        hud->mode_arg = arg;
        hud->placement = button;
        hud->mode = 13;
        hud->drag_select_button->SetState(1);
        PlayEvaEvent(26, 4);
        break;
    case 15:                            // add the selection to a squad
        hud->mode = 15;
        hud->mode_arg = arg;
        hud->placement = button;
        hud->mode_armed = true;
        hud->add_to_squad_button->SetState(1);
        break;
    case 16:
        hud->mode = 16;
        hud->placement = button;
        hud->pad_4[1] = 1;
        break;
    case 19: {                          // select everything on screen
        FingerPoint from = { 0, 0 }, to = { g_ScreenWidth, g_ScreenHeight };
        cHUDData_SelectByScreen(g_SelectionManager, from.x, from.y, to.x, to.y);
        hud->select_all_button->SetState(1);
        break;
    }
    case 20:                            // retreat
        cHUDData_MoveTo(SELECTION, hud->retreat_point, 0);
        break;
    }
}

void HUD_HandleModeTap(cHUD *hud, fixed x, fixed y, fixed z, s32 a, CEntity *target);

// The HUD at the start of a level: a new build menu, the super weapons charging and the side's buttons.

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
    fixed height = FixDiv(half, PTan(((HudCameraAngle *)camera)->GetFov() / 360));
    fixed x = IntToFix(fog->cells_x / 2 * fog->cell_size);
    fixed z = IntToFix(fog->cells_z / 2 * fog->cell_size);
    PVector3 eye(x, height, z);
    PVector3 at;
    Vec16_16_Sub(&at, &eye, &AXIS_Y);
    gl->gluLookAtx(x, height, z, at.x, at.y, at.z, -AXIS_Z.x, -AXIS_Z.y, -AXIS_Z.z);
    gl->glDrawElements(4, fog->index_count, 0x1403, fog->indices);
    gl->glFrontFace(0x900);
    gl->glCullFace(0x405);
    return triangles;
}

extern s32 g_EjectSlotLayoutA;
void CCamera_GetRayPoint(CCamera *camera, s32 x, s32 y, PVector3 *to);
s32 CSceneManager_RayHit(CSceneManager *scene, const PVector3 *from, const PVector3 *direction, fixed length, u32 mask, PickHit *hit);
void UI_SelectEntity(cHUD *hud, CEntity *entity);
void Event_unit_selected(CEntity *unit);
void cHUDData_Attack(CSelectionManager *selection, const PVector3 *at, s32 layer, s32 target);
void cHUDData_Garrison(CSelectionManager *selection, s32 target);

// The tutorial's hand: it shows, drags or really taps at the point the script gave it.

static inline bool InButton(const HudPower &power, s32 x, s32 y)
{
    if (x < power.x0)
        return false;
    if (x > power.x1)
        return false;
    if (y < power.y0)
        return false;
    if (y > power.y1)
        return false;
    return true;
}
void HUD_HandAction(cHUD *hud, s32 action, s32 arg)
{
    switch (action) {
    case 2: {
        hud->tutorial_target = 0;
        hud->tutorial_step = 5;
        hud->hand_anim = 0;
        hud->step_count = 10;
        hud->tutorial_mode = 2;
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
            if (g_SquadCounters[squad] == 0) {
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
        for (s32 i = 0; i < 5; i++) {
            if (SELECTION->powers[i].id < 0)
                break;
            if (!((s32)SELECTION->powers_shown >> i & 1)) {
                offset -= g_EjectSlotLayoutA;
            } else {
                if (isIPad())
                    offset = 0;
                HudPower &power = SELECTION->powers[i];
                s32 x = hud->target_x - offset;
                s32 y = hud->target_y;
                if (InButton(power, x, y)) {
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
        switch (hit.hit) {
        case 1:
        case 3:
            if (!hit.entity)
                break;
            switch (hit.entity->kind) {
            case 11:
                {
                    s32 order;
                    if (SELECTION->count <= 0)
                        order = 0;
                    else if (SELECTION->units[0]->GetAllegiance() != 0)
                        order = 0;
                    else if (hit.entity->GetAllegiance() == 1)
                        order = 1;
                    else
                        order = 2;
                    switch (order) {
                    case 0:
                        UI_SelectEntity(g_Hud, hit.entity);
                        cHUDData_MarkUnSelectAll(g_SelectionManager);
                        hit.entity->SetSelected(true);
                        g_ActiveSquad = 0;
                        break;
                    case 1:
                        cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                        break;
                    default:
                        cHUDData_Garrison(g_SelectionManager, hit.entity->slot);
                        break;
                    }
                }
                break;
            case CLASS_UNIT:
            case CLASS_BUILDING:
                UI_SelectEntity(g_Hud, hit.entity);
                cHUDData_MarkUnSelectAll(g_SelectionManager);
                if (!hit.entity->IsSelected() && hit.entity->kind == CLASS_UNIT)
                    Event_unit_selected(hit.entity);
                hit.entity->SetSelected(true);
                g_ActiveSquad = 0;
                break;
            case 0:
                if (hit.entity->IsExplozible())
                    cHUDData_Attack(g_SelectionManager, &hit.at, hit.layer, hit.entity->slot);
                else
                    Order_GroupMove(g_SelectionManager, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
                break;
            default:
                Order_GroupMove(g_SelectionManager, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
                break;
            }
            break;
        default:
            Order_GroupMove(g_SelectionManager, hit.at.x, hit.at.y, hit.at.z, hit.layer, 0);
        }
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
        *(FingerPoint *)&hud->pad_1fc[0] = *(FingerPoint *)&hud->hand_x;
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
    s32 water = on_water;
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
    if (!Covered(hud))
    {
        s32 count = SELECTION->count;
        void *sprite = g_SpriteTable[7];
        XSprite_SetGraphics(batch);
        s32 drawn = 0;
        if (!skip) {
            for (s32 i = 0; i < count; i++) {
                CEntity *unit = SELECTION->units[i];
                drawn += cHUD_RenderEntSel(hud, gl, batch, unit);
                if (!unit->GetAllegiance()) {
                    s32 slot = unit->GetTarget();
                    if (slot >= 0) {
                        CEntity *target = Level_GetEntity(slot);
                        if (target)
                            drawn += cHUD_RenderEntSel(hud, gl, batch, target);
                    }
                }
            }
            if ((hud->marker_frame == 1 || hud->marker_frame == 3) && !water) {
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
                XSprite_DrawAnimFrame((cSprite *)sprite, hud->marker_animation, hud->marker_time, 0, 0, 0);
                SDKGraphics_flush(batch);
                gl->glPopMatrix();
            }
            gl->glDepthMask(1);
            if (((*(u8 *)&hud->pad_c) != 0) & (water == 0)) {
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
        }
        return drawn;
    }
    return 0;
}
#undef water

extern s32 g_HudLayoutConstants, g_Hud_f71f4, g_Hud_f72bc, g_TooltipOffsetX, g_TooltipOffsetY, g_Hud_f72b0, g_Hud_f7170;
s32 Level_GetRepairStatus(s32 job);
bool Level_CanRepairBuilding(s32 slot);
s32 g_TargetReticleStep;
struct HudBarSprite { u8 pad_0[0x10]; u16 *widths; };
#define WIDTHS(sprite) (((HudBarSprite *)sprite)->widths)

// A bar drawn as far as the entity's health goes: the frame's width is cut for the one draw.
#define DrawBar(sprite, full_frame, frame, fraction, colour, x, y) do { \
    u16 full = WIDTHS(sprite)[full_frame]; \
    WIDTHS(sprite)[full_frame + colour] = FixToInt(FixMul(fraction, IntToFix(full))); \
    XSprite_DrawFrame(sprite, frame + colour, x, y, 0); \
    WIDTHS(sprite)[full_frame + colour] = full; } while (0)

// The repair button beside the selected building: pressed while the repair job runs; job becomes -1 when it has ended.
static inline __attribute__((always_inline)) void ShowRepairing(cHUD *hud, s32 *job, s32 x, s32 y)
{
    if (*job >= 0) {
        if (Level_GetRepairStatus(*job) >= 0) {
            hud->repair_button->SetPressed(true);
            hud->repair_button->SetVisible(true);
            hud->repair_button->SetEnabled(false);
            hud->repair_button->SetPosition(x - g_TooltipOffsetX, y + g_TooltipOffsetY);
        } else {
            *job = -1;
        }
    }
}

// The same button without a repair job. Both names here say the opposite of what they do: Level_CanRepairBuilding is true
// for a damaged building, and SetEnabled(true) greys a control out (hud.h: SetDisabled). So: grey at full health.
static inline __attribute__((always_inline)) void ShowRepairReady(cHUD *hud, CEntity *entity, s32 x, s32 y)
{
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
    ScreenPoint at;
    at = *SCREEN(entity);
    fixed fraction = FixDiv(IntToFix(entity->GetLife()), IntToFix(entity->GetInitialLife()));
    s32 colour;
    if (fraction > FIXED(1)) {
        fraction = FIXED(1);
        colour = 0;
    } else if (fraction < 0) {
        fraction = 0;
        colour = 2;
    } else if (fraction >= FIXED(0.8)) {
        colour = 0;
    } else if (fraction >= FIXED(0.25)) {
        colour = 1;
    } else {
        colour = 2;
    }
    if (entity->kind == CLASS_BUILDING) {
        if (entity->GetSubType() != 8 && entity->GetSubType() != 15 && entity->GetSubType() != 16) {
            if (!(entity->flags & FLAG_FOGGED) || !g_SelectionManager->fog) {
                XSprite_DrawFrame(sprite, 48, at.x + g_Hud_f71f4, at.y + g_Hud_f72bc, 0);
                DrawBar(sprite, 86, 88, fraction, colour, at.x + g_Hud_f71f4, at.y + g_Hud_f72bc);
            }
        } else if (!target) {
            hud->hint_widget->SetVisible(true);
            hud->hint_widget->SetPosition(at.x + g_TooltipOffsetX, at.y + g_TooltipOffsetY);
        }
    } else if (entity->kind == CLASS_UNIT) {
        entity->CalcScreenPos2(FIXED(4));
        s32 py = entity->screen_y;
        s32 px = entity->screen_x;
        if (entity->type == 28)
            py -= 15;
        s32 bar_x = px + g_HudLayoutConstants;
        XSprite_DrawFrame(sprite, 3, bar_x, py, 0);
        s32 rank = entity->GetVeterancy();
        if (rank > 0)
            XSprite_DrawFrame(sprite, rank + 68, bar_x, py, 0);
        DrawBar(sprite, 89, 85, fraction, colour, px + g_HudLayoutConstants, py);
    } else if (entity->kind == 10) {
        hud->hint_widget->SetVisible(true);
        hud->hint_widget->SetPosition(at.x + g_TooltipOffsetX, at.y + g_TooltipOffsetY);
    } else if (entity->kind == 11) {
        if (((u8 *)entity)[0x184]) {
            if (!(entity->flags & FLAG_FOGGED) || !g_SelectionManager->fog) {
                XSprite_DrawFrame(sprite, 48, at.x + g_Hud_f71f4, at.y + g_Hud_f72bc, 0);
                DrawBar(sprite, 86, 88, fraction, colour, at.x + g_Hud_f71f4, at.y + g_Hud_f72bc);
            }
            if (!entity->GetAllegiance() && !target) {
                hud->sell_button->SetVisible(true);
                hud->sell_button->SetPosition(at.x + g_TooltipOffsetX, at.y + g_TooltipOffsetY);
                s32 *job = (s32 *)((u8 *)entity + 0x17c);
                ShowRepairing(hud, job, at.x, at.y);
                if (*job < 0) {
                    ShowRepairReady(hud, entity, at.x, at.y);
                    if (entity->status == 5)
                        hud->repair_button->SetVisible(false);
                }
            }
        }
        hud->hint_widget->SetVisible(true);
        hud->hint_widget->SetPlacedSlot((s32)entity);
        hud->hint_widget->SetPosition(at.x + g_Hud_f72b0, at.y + g_Hud_f7170);
    } else if (entity->kind == 9) {
        if (!target) {
            hud->hint_widget->SetVisible(true);
            hud->hint_widget->SetPosition(at.x + g_TooltipOffsetX, at.y + g_TooltipOffsetY);
        }
    }
    if (target)
        XSprite_DrawAnimFrame(sprite, 0, g_TargetReticleStep, at.x, at.y, 0);
    if (entity->kind == CLASS_BUILDING && !entity->GetAllegiance() && !target) {
        s32 type = entity->GetSubType();
        if (type == 8 || type == 15 || type == 16 || entity->status == 0)
            return;
        if (!(hud->widgets[hud->hide_arrow]->GetFlags() & 4)) {
            hud->sell_button->SetVisible(true);
            hud->sell_button->SetPosition(at.x + g_TooltipOffsetX, at.y + g_TooltipOffsetY);
            if (entity->kind != CLASS_UNIT) {
                s32 *job = (s32 *)((u8 *)entity + 0x120);
                ShowRepairing(hud, job, at.x, at.y);
                if (*job < 0)
                    ShowRepairReady(hud, entity, at.x, at.y);
                if (entity->status == 5)
                    hud->sell_button->SetVisible(false);
            }
        }
    }
}

PVector3 Vec16_16_Scale(const PVector3 &v, fixed by);
PVector3 Vec16_16_Negate(const PVector3 &v);
struct PVector2;
void CCamera_GetScreenCoordinatesOfWorldPoint(CCamera *camera, const PVector3 *at, ScreenPoint *screen);
void XSprite_DrawRotModule(void *sprite, s32 module, s32 x, s32 y, s32 a, s32 b, s32 c, s32 angle);
struct HudCameraView {                  // the parts of CCamera the arrows need
    u8 pad_0[0x1c];
    PVector3 position;                  // 0x1c
    u8 pad_28[0x88 - 0x28];
    PVector3 forward, up, right;        // 0x88
};
struct HudMarker {
    virtual void v00(); virtual void v04(); virtual void Draw(P3D *gl, s32 a);     // vt+0x08
    void *sprite;                       // 0x04
};

// The mark of an objective that has a place: on it while it is in view, else an arrow round the edge of the screen.
void HUD_DrawObjectiveMarkers(cHUD *hud, P3D *gl, Objective *objective)
{
    PVector3 at;
    s32 *from = (s32 *)&objective->at;
    at.x = from[0];
    at.y = from[1];
    at.z = from[2];
    if (at.x <= 0 && at.z <= 0)
        return;
    CCamera *camera = CSceneManager::GetInstance()->camera;
    ScreenPoint screen;
    CCamera_GetScreenCoordinatesOfWorldPoint(camera, &at, &screen);
    objective->pad_28[0] = screen.x;
    objective->pad_28[1] = screen.y;
    s32 radius = g_ScreenHeight / 2 - 20;
    float dx = screen.x - g_ScreenWidth * 0.5f;
    float dy = screen.y - g_ScreenHeight * 0.5f;
    s32 kind = objective->kind;
    if (dx * dx + dy * dy < radius * radius) {
        hud->marker_buttons[kind]->SetVisible(true);
        hud->marker_buttons[kind]->SetPosition(screen.x, screen.y);
        ((HudMarker *)hud->marker_buttons[kind])->Draw(gl, 0);
        hud->marker_buttons[kind]->SetVisible(false);
    } else {
        HudCameraView *view = (HudCameraView *)camera;
        PVector3 to;
        Vec16_16_Sub(&to, &at, &PVector3(view->position));
        to = to - Vec16_16_Scale(PVector3(view->forward), PVector3_Dot(&PVector3(view->forward), &to));
        to.Normalize2();
        s32 width = g_ScreenWidth;
        s32 x = FixMul(PVector3_Dot(&to, &PVector3(view->right)), IntToFix(radius));
        s32 height = g_ScreenHeight;
        s32 y = FixMul(PVector3_Dot(&to, &PVector3(view->up)), IntToFix(radius));
        s32 angle = PAcos(PVector3_Dot(&to, &Vec16_16_Negate(PVector3(view->up)))) * 360;
        if (PVector3_Dot(&to, &PVector3(view->right)) < 0)
            angle = FIXED(360) - angle;
        XSprite_DrawRotModule(((HudMarker *)hud->marker_buttons[kind])->sprite, 37,
                         FixToInt((s32)(width * 0.5f * 65536.0f) + x),
                         FixToInt((s32)(height * 0.5f * 65536.0f) - y), 6, 0, 0, FixToInt(angle) + 180);
    }
}

struct HudEvent { s32 pad_0[2]; s32 ms; };
struct HudWidgetCalls {                 // the slots of cHUDItem that have no arguments in the shared header
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void Update(s32 ms);                                // vt+0x10
    virtual void v14(); virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24(); virtual void v28();
    virtual void v2c();
    virtual void Drag(FingerPoint by);                          // vt+0x30
};
struct HudButtonAnims {
    u8 pad_0[0x84];
    s32 animation_time;                 // 0x84
    u8 pad_88[0xa0 - 0x88];
    s32 open_anim, close_anim;          // 0xa0
};
extern Objective g_Objectives[];
extern s32 g_ObjectiveCount, g_Hud_f72dc, g_Hud_f725c, g_EjectSlotLayoutA;
s32 UtilEntity_Objective_Find(s32 id);
s32 Level_HasPower(s32 owner);
void cFastCQueue_tHUDText_DeQ(EventRing *ring);
s32 XSprite_GetAnimFrameXOff(void *sprite, s32 animation, s32 time);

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

static inline bool OnButton(const HudPower &power, const s32 &x, const s32 &y)
{
    if (power.x0 > x)
        return false;
    if (power.x1 < x)
        return false;
    if (power.y0 > y)
        return false;
    if (power.y1 < y)
        return false;
    return true;
}
static inline bool TapOrHold(s32 phase)
{
    switch (phase) {
    case 2:
    case 296:
        return true;
    }
    return false;
}
static inline void SayMessage(EventRing *ring, s32 text, s32 name, s32 ms)
{
    HudMessage message;
    message.text = text;
    message.name = name;
    message.ms = ms;
    cFastCQueue_tHUDText_EnQ(ring, &message);
}
static inline bool OnShiftedButton(const HudPower &power, const s32 &x, const s32 &y, const s32 &offset)
{
    s32 px = x - offset;
    if (power.x0 > px)
        return false;
    if (power.x1 < px)
        return false;
    if (power.y0 > y)
        return false;
    if (power.y1 < y)
        return false;
    return true;
}
static inline bool InBattle(s32 screen)
{
    if (screen == 1)
        return true;
    if (screen == 3)
        return true;
    return false;
}
static inline bool IsPlacing(s32 state)
{
    if (state == 5)
        return true;
    if (state == 6)
        return true;
    return false;
}
static inline bool IsPlaying(s32 state)
{
    if (state == 1)
        return true;
    if (state == 0)
        return true;
    if (state == 6)
        return true;
    return false;
}
// Every frame: the timers of the controls, the squad buttons, and what a finger that is down or lifted hits.
void cHUD_Update(cHUD *hud, s32 ms)
{
    if (g_CinematicSkipFast)
        ResetTouch(CKeyController_GetInstance());
    if (IsPlacing(hud->state))
        ((s32 *)CSceneManager::GetInstance()->camera)[2] = FIXED(60.8);
    if (IsPlaying(hud->state))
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
        s32 count = SELECTION->event_ring.v08;
        if (count > 0) {
            s32 i = 0;
            do {
                HudEvent *event = (HudEvent *)SELECTION->event_ring.data
                                  + ((i + SELECTION->event_ring.v0c) & SELECTION->event_ring.v10);
                event->ms -= ms;
                if (event->ms < 0) {
                    i--;
                    count--;
                    cFastCQueue_tHUDText_DeQ(&SELECTION->event_ring);
                }
                i++;
            } while (i < count);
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
    s32 x, y;
    s32 tap_x = touch->pad_44, tap_y = touch->pad_48;
    if (touch->pad_58 == 2) {
        x = tap_x;
        y = tap_y;
    } else if (touch->pad_58 == 296) {
        x = *(s32 *)&touch->pad_4c[0];
        y = *(s32 *)&touch->pad_4c[4];
    } else if (touch->pad_58 == 598) {
        x = *(s32 *)&touch->pad_4c[0];
        y = *(s32 *)&touch->pad_4c[4];
    } else {
        x = -1000;
        y = -1000;
    }
    // the squad buttons: a tap while adding puts the selected units in that squad
    for (s32 i = 0; i < 3; i++) {
        s32 squad = i + 1;
        if (g_Hud->mode_armed && hud->mode == 15 && hud->state != 6 && hud->squad_tabs[i]->v34(x, y)) {
            hud->squad_tabs[i]->SetPressed(true);
            hud->squad_flash_mask[i] = 0;
            hud->squad_flash_step[i] = 0;
            for (s32 j = 0, count = SELECTION->count; j < count; j++) {
                CEntity *unit = SELECTION->units[j];
                if (unit->kind == CLASS_UNIT) {
                    Squad_RemoveUnit(unit);
                    Level_Group_Add(unit, squad);
                    cHUDData_SelectByGroup(SELECTION, squad);
                    s32 bit;
                    if (unit->IsAirUnit())
                        bit = 4;
                    else if (unit->GetArmour())
                        bit = 2;
                    else
                        bit = 1;
                    hud->squad_flash_mask[i] |= bit;
                }
            }
            HUD_HandleModeTap(hud, x, y, 0, 0, 0);
            ResetTouch(touch);
            x = y = -1000;
        }
        if (g_SquadCounters[squad] == 0) {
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
    if (touch->pad_58 == 2 || touch->pad_58 == 8 || touch->pad_58 == 598) {
        if (hud->state == 4) {
            for (s32 i = 0, count = hud->message_list.getLength(); i < count; i++)
                if (hud->message_list[i]) {
                    FingerPoint by;
                    by.x = touch->pad_18;
                    by.y = touch->pad_1c;
                    ((HudWidgetCalls *)hud->message_list[i])->Drag(by);
                }
        }
        if (touch->pad_58 == 2 && g_RedAlert3->screen != 3 && hud->skip_button->v2c(x, y, 0) == 1) {
            for (s32 i = 0, count = hud->message_list.getLength(); i < count; i++)
                if (hud->message_list[i] && !(hud->message_list[i]->GetFlags() & 4))
                    hud->message_list[i]->DoAction();
            ResetTouch(touch);
            goto timers;
        }
    }
    if (touch->pad_58 == 2) {
        if (hud->menu_button->v2c(x, y, 0) == 1) {
            ResetTouch(touch);
            goto timers;
        }
    }
    if (TapOrHold(touch->pad_58) && hud->state != 5 && hud->state != 8 && hud->state != 6) {
        bool held = false;
        if (touch->pad_58 == 296)
            held = true;
        for (s32 i = 0, count = hud->message_list.getLength(); i < count; i++) {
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
                if (slot->charge < slot->wait)
                    continue;
                if (OnButton(*slot, x, y)) {
                    if (!held) {
                        HUD_DispatchAction(hud, 0, 4, slot->id);
                        ResetTouch(touch);
                    } else {
                        SELECTION->super_weapon_slots[i].tooltip_ms = 3000;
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
                    if (OnShiftedButton(SELECTION->powers[i], x, y, offset)) {
                        if (!held) {
                            HUD_DispatchAction(hud, 0, 5, SELECTION->powers[i].id);
                            ResetTouch(touch);
                        } else {
                            SELECTION->powers[i].tooltip_ms = 3000;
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
                        if (g_Objectives[i].text < 0) {
                            s32 other = UtilEntity_Objective_Find(g_Objectives[i].marker);
                            if (other > 0)
                                SayMessage(&SELECTION->event_ring, g_Objectives[other].text, -1, 5000);
                        } else {
                            SayMessage(&SELECTION->event_ring, g_Objectives[i].text, -1, 5000);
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
    if (!isIPad() && InBattle(g_RedAlert3->screen)) {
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
        s32 menu_x, list_width;
        if (strip->GetFlags() & 4) {
            menu_x = g_Hud_f725c;
        } else {
            if ((u32)(list_state - 1) <= 1) {
                list_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6],
                                            ((HudButtonAnims *)hud->widgets[hud->build_list])->open_anim, list_time);
                menu_x = strip_width + g_Hud_f72dc + list_width;
            } else {
                list_width = XSprite_GetAnimFrameXOff(g_SpriteTable[6],
                                            ((HudButtonAnims *)hud->widgets[hud->build_list])->close_anim, list_time);
                menu_x = strip_width + g_Hud_f72dc + list_width;
            }
        }
        hud->menu_button->SetPosition(menu_x, menu_y);
    }
}
