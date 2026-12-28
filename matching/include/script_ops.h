// The script commands: what they use of the rest of the game.
#ifndef MATCHING_SCRIPT_OPS_H
#define MATCHING_SCRIPT_OPS_H
#include "game.h"

// The running scripts. Halfwords in the original, not a struct: the compiler takes two fields of a record for possibly the same.
enum {
    RUNNER_ID, RUNNER_SCRIPT, RUNNER_STATE, RUNNER_PC,
    RUNNER_RESULT,                      // of the last test; the waiting commands count in it
    RUNNER_REGISTERS,                   // operands 15000 to 15003
    RUNNER_9 = 9, RUNNER_SIZE
};
extern s16 g_ScriptRunners[][RUNNER_SIZE];
extern s16 *g_ScriptTable[];
extern s16 g_ScriptMemory[];

extern s32 g_AreaData[];               // 18 words an area: [4] its number, [5] its state
extern s32 g_Areas;                    // how many

struct ScriptLevelInfo {                // level.h: CLevelInfo
    u8 pad_0[0x34];
    const char *script_files[40];       // 0x34
    s32 script_count;                   // 0xd4
    u8 pad_d8[0xe4 - 0xd8];
    s32 super_weapons_restricted;
};
extern ScriptLevelInfo *g_CurrentLevelInfo;
struct ScriptSelectionTimes {           // what the commands set in the selection manager
    u8 pad_0[0x30];
    s32 countdown_ms;                   // 0x30
    u8 pad_34[0x1a24 - 0x34];
    s32 super_weapon_time[3];           // 0x1a24
    void SetSuperWeaponTime(u32 which, s32 time) __attribute__((always_inline))
    {
        if (which < 3)
            super_weapon_time[which] = time;
    }
};
extern s32 g_ScriptCameraSpeed;
extern s32 g_SabotageFrames[][17];      // by owner and building type
extern s32 g_ActiveSquad;
extern s32 g_PlayerBuildCount, g_AiBuildCount;
extern bool g_CinematicSkipFast;
extern s32 g_Waypoints[];

struct ScriptRect { s32 x0, x1, z0, z1; };
struct PVector2 { s32 x, y; };
extern const PVector2 ZERO2;

// Views of entities: only the members the commands touch.
class ScriptStructure : public CEntity {
public:
    virtual void v158(); virtual void v15c(); virtual void v160();
    virtual void SetPrimary(bool on);                                              // vt+0x164
    u8 pad_11d[0x154 - 0x11d];
    s32 hit_points;                     // 0x154
    u8 pad_158[0x180 - 0x158];
    s32 damage;                         // 0x180
    u8 flag_184;                        // 0x184, garrisons
    u8 pad_185[0x1b5 - 0x185];
    bool held;                          // 0x1b5
};
struct ScriptUnit {
    u8 pad_0[0xb88];
    s16 flinch_frames;                  // 0xb88
    s8 flinch_mode;                     // 0xb8a
};

struct ScriptAiGroup { s32 count, pad_4, pad_8, pad_c; };
class CAiPlayer {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10();
    virtual void v14(); virtual void v18();
    virtual void AI_BuildStructure(s32 type, s32 x, s32 z, s32 a);                    // vt+0x1c
    virtual void v20();
    virtual void Attack(s32 a, s32 b, s32 x, s32 z, s32 c, s32 d);            // vt+0x24
    virtual void UseSuperWeapon(s32 which, s32 x, s32 z, s32 a);                   // vt+0x28
    u8 pad_4[4];
    ScriptAiGroup groups[128];          // 0x08
    u8 pad_808[0x80c - 0x808];
    bool defence_response;              // 0x80c
    bool script_enabled;                // 0x80d
};
static inline CAiPlayer *Opponent() { return (CAiPlayer *)g_RedAlert3->GetOpponent(); }

class CHud {
public:
    u8 pad_0[0x54];
    s32 letterbox_54, letterbox_mode, letterbox_5c;     // 0x54
    PVector3 retreat_point;             // 0x60
    bool has_retreat_point;             // 0x6c
    u8 pad_6d[0x204 - 0x6d];
    bool flag_204;
    u8 pad_205[0x2a0 - 0x205];
    s32 script_stopped;                 // 0x2a0: no command runs while set
};
extern CHud *g_Hud;

class CLevelStore { public: void SaveToLevelStore(); bool IsSaveValid(); void LoadEssentialInfo(); s32 pad_0; u8 save_allowed; };
extern CLevelStore *g_LevelStoreObject;

struct ScriptCamera { u8 pad_0[0x294]; s32 move_state; };

CEntity *Level_SpawnEntity(s32 type, s32 owner);
s32 Script_GetRegistryValue(s32 runner, s32 operand);
s32 Script_ExecuteInstruction(s32 runner, s32 script, s32 pc);
void KillScripts(s32 id);
s32 StartScript(s32 id, s32 a, s32 b, s32 c, s32 d);
void Script_SetVariabile(s32 runner, s32 id, s32 variable, s32 value);
s32 Script_GetVariabile(s32 runner, s32 id, s32 variable);
s32 Script_SpawnEntity(s32 id, s32 type, s32 unused);
CEntity *Level_GetEntityById(s32 kind, s32 id);
void Level_Group_Select(s32 squad);
void Level_EndLevel(s32 a);
void CEntity_SetCrtAnim(CEntity *entity, s32 a);
void Level_DeleteEntity(s32 slot);
void SetEntityMaxSpeed(CEntity *entity, s32 speed);
void UtilEntity_CheckTriggers(CEntity *entity, fixed x, fixed y, fixed z);
void Level_IncEntityNo(s32 kind, s32 type, s32 owner, s32 group);
void Level_DecEntityNo(s32 kind, s32 type, s32 owner, s32 group);
s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 group);
void Level_AddTrainTasks(s32 type, s32 a, s32 b, s32 c);
CEntity *SpawnUnit(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s8 g, s32 h);
void SetObjectiveMarker(s32 a, s32 b);
void SetObjectiveStateRaw(s32 a, s32 b);
void UtilEntity_Objectives_AddObjective(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g);
s32 UtilEntity_Get_WayPoint(s32 id);
void Level_DropSWeapon(s32 owner, s32 type, s32 x, s32 z, s32 a, s32 b);
void Level_Group_Add(CUnit *unit, s32 group);          // squads.cpp; unit.h has it with an s8
s32 PointInRect(const ScriptRect *rect, s32 x, s32 z);
void Utils_ComputeGroupCenter(PVector3 *centre, CEntity **units, s32 count, s32 a, s32 b);
extern "C" void _PMemSet(void *to, s32 value, s32 size);

void CTerrainSceneNode_ConvertPosition(World *world, s32 *x, s32 *z);
PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &map);
PVector3 CTerrainSceneNode_ConvertPositionBackwards(World *world, const PVector3 &at);
void CTerrainEOS_SetFOW(Terrain *terrain, s32 x, s32 z, s32 radius);
void CTerrainEOS_ClearFOW(Terrain *terrain, s32 x, s32 z, s32 radius);

void CCamera_GetScreenCoordinatesOfWorldPoint(CCamera *camera, const PVector3 *at, PVector2 *screen);

void HUD_HandAction(CHud *hud, s32 a, s32 b);
void cHUD_HandSetPosTo(CHud *hud, s32 a, s32 b);
void cHUD_MoveHandTo(CHud *hud, s32 x, s32 y);
void cHUD_SetState(CHud *hud, s32 state);
void HUD_HintOff(CHud *hud);
void cHUD_SelectButton(CHud *hud, s32 a);
void cHUD_SelectRegion(CHud *hud, s32 a, s32 b, s32 c, s32 d);
void HUD_SetFinger(CHud *hud, s32 a, s32 b, s32 c, s32 d, s32 e);
void cHUD_ShowRightMenu(CHud *hud, bool show);
void cHUD_EnterTutorial(CHud *hud, bool page);
void HUD_ShowMessage(CHud *hud, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i);
void HUD_FingersMoveStep(CHud *hud, s32 a, s32 b, s32 c, s32 d, s32 e, s32 duration, s32 step);
void HUD_FingersMove3Step(CHud *hud, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, s32 duration,
                          s32 step);
void HUD_FingersMoveEnd(CHud *hud, s32 finger);
void Selection_ThreeFingerRect(CHud *hud, s32 a, s32 b, s32 c);
#endif
