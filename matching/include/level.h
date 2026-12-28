// Loading and resetting a level: the entity pool, the tables read from files, and the rules taken from them.
#ifndef MATCHING_LEVEL_H
#define MATCHING_LEVEL_H
#include "economy.h"
#include "expansion.h"
#include "entities.h"
#include "pfile.h"

// The entity pool: a fixed range of slots for each kind. The size of a range is the limit on that kind.
enum PoolStart {
    POOL_UNITS = 0, POOL_BUILDINGS = 128, POOL_PROJECTILES = 256, POOL_DECORATORS = 480, POOL_GARRISONS = 1480,
    POOL_BRIDGES = 1540, POOL_CONTROL_BRIDGES = 1550, POOL_EXPANSION_POINTS = 1570, POOL_SUPER_WEAPONS = 1580,
    POOL_ANIM_DECORATORS = 1594, POOL_SIZE = 1658
};

class CLevelInfo {                      // level_info.xml
public:
    CLevelInfo();
    virtual void v00();
    virtual void Delete();                                                          // vt+0x04
    void LoadInfo(const char *path);
    u8 winter;                          // 0x04
    u8 pad_5[3];
    s32 player_faction, ai_faction;     // 0x08
    s32 player_money, ai_money;         // 0x10
    s32 player_unit_cap, ai_unit_cap;   // 0x18
    s32 player_build_cap, ai_build_cap; // 0x20
    s32 script, ai_script;              // 0x28
    u8 pad_30[0xe4 - 0x30];
    s32 superweapons_restricted;        // 0xe4
    const char *tileset_path;            // 0xe8
    u8 pad_ec[4];
    const char *texture_path;            // 0xf0
    s32 atlas_size;                     // 0xf4
    u8 pad_f8[4];
    const char *tilemap_path;            // 0xfc
    const char *collision_path;          // 0x100
    const char *height_path;             // 0x104
    const char *entities_path;          // 0x108
    const char *briefing_paths[2];      // 0x10c, the second is the one read
    s32 radar_texture;                  // 0x114
    u8 pad_118[4];
};
extern CLevelInfo *g_CurrentLevelInfo;

void LevelStore_Create();                // makes the object that reads and writes saved games
void LevelStore_Release();

class CPrimary : public CEntity {       // view of a building: the slot that marks the primary one
public:
    virtual void v158(); virtual void v15c(); virtual void v160();
    virtual void SetPrimary(bool on);                                              // vt+0x164
};

class CSoundBuffer { public: virtual void v00(); virtual void Delete(); };          // vt+0x04
class CSoundSystem {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual CSoundBuffer *Load(const char *folder, const char *name);               // vt+0x18
    virtual void v1c(); virtual void StopChannel(void *channel);                    // vt+0x20
    virtual void v24(); virtual void v28();
    virtual void SetVolume(s32 which);                                             // vt+0x2c
};
struct CRedAlert3Sound { u8 pad_0[0x7c]; CSoundSystem *sound; };
#define SOUND (((CRedAlert3Sound *)g_RedAlert3)->sound)

#include "mesh.h"
// (the model classes are in mesh.h)
extern MeshSlot *g_UnitMeshSlots[];
extern MeshSlot *g_BuildingMeshSlots[];
extern MeshSlot *g_PropMeshSlots[];
extern MeshSlot *g_BuildupMeshSlots[];

#ifndef MATCHING_COMBAT_H              // combat.h has the whole class
class CSWeapon : public CEntity {
public:
    CSWeapon(s32 slot);
    u8 pad_11d[0x120 - 0x11d];
    s32 weapon;                         // 0x120: which superweapon
    u8 pad_124[0x138 - 0x124];
};
#endif

class CBaseMenu;
struct MenuPath;                        // path.h
class MenuManager {                     // the front end's screens; menu.h
public:
    s32 GetVar(s32 which);
    void SetParam(s32 which, s32 value);
    void UpdateTapState(u32 state, s16 x, s16 y);
    s16 GetTouchX();
    s16 GetTouchY();
    s32 GetTapState();
    MenuPath *FindPathById(s32 id);
    void SetCurrentScreen(CBaseMenu *screen);
    s32 GetCurrentScreenId();
    void ClearInputFlags(s32 which);
    s32 SliderFieldForId(CBaseMenu *item);
    bool IsDelayed();
    CBaseMenu *GetStackEntry(s32 at);
    CBaseMenu *FindById(s32 id);
    void ScheduleScreenSwitch(s32 id);
    void LockInput(s8 frames);
    void PushScreen(CBaseMenu *screen);
    void ShowBackground();
    void Draw(struct GLES *gl, s32 dx, s32 dy);
    void SetActiveComponent(CBaseMenu *screen, bool slide);
    s32 Update(u32 state, s32 x, s32 y);
    void ShowScreen(s32 id, bool slide);
    void ClearMenuQueue();
    void FreeMenus();
    MenuManager();
    ~MenuManager();
    void LoadMenuPath(struct InStream *in);
    CBaseMenu *LoadMenus(struct InStream *in);
    void LoadBackground(struct InStream *in);
    void BuildMissionObjectives(s32 side, s32 level);
    void SelectComponent(s32 id);

    CBaseMenu *screen_stack[32];        // 0x00
    s8 stack_top;                       // 0x80, -1: empty
    CBaseMenu *root, *background_root;  // 0x84
    CBaseMenu *current_screen, *popup_screen, *pending_screen;                      // 0x8c
    u32 path_count;                     // 0x98
    MenuPath *paths;                    // 0x9c
    u8 pad_a0[0xa4 - 0xa0];
    u8 input_flags;                     // 0xa4: 1 on, 2 locked, 4 a switch waits
    s16 draw_offset_x, draw_offset_y;   // 0xa6
    s32 params[32];                     // 0xac: MenuParam
    s32 input_lock_frames;              // 0x12c
    s32 touch_x, touch_y, touch_state;  // 0x130
    struct TextStr *string_buffer;      // 0x13c
    const char *level_name;             // 0x140: of the level being played from a file
    s32 continue_saved_game;            // 0x144
    CBaseMenu *Current() { return current_screen; }
    CBaseMenu *Pending() { return pending_screen; }
    CBaseMenu *&Popup() { return popup_screen; }
    s8 StackTop() { return stack_top; }
    CBaseMenu *Root() { return root; }
};
extern MenuManager *g_MenuManager;

extern s32 g_LevelIndex;
extern u32 g_DownloadedMapId;
extern s32 g_Difficulty;                // 0 easy, 1 normal, 2 hard
extern s32 g_ActiveSquad;
extern bool g_SkirmishByte;
extern s32 g_PlayerEconomy, g_PlayerPowerUsed, g_AiPowerOutput, g_AiPowerUsed;
extern s32 g_PlayerUnitCap, g_AiUnitCap, g_PlayerBuildCount, g_PlayerBuildCap, g_AiBuildCount, g_AiBuildCap;
extern s32 g_ExpansionOwned;
extern s32 g_SabotageFrames[3][17];

s32 Utils_Random(s32 to);
void *operator new(__SIZE_TYPE__);
s32 SDKUtils_getCurrentLanguage();
extern "C" s32 _PSprintf(char *to, const char *format, ...);
extern "C" void _PStrCpy(char *to, const char *from);
extern "C" void _PStrCat(char *to, const char *from);
extern "C" void __PDebug(const char *text);
void GetPoolRange(s32 kind, s32 *first, s32 *end, bool split);
s32 Level_GetUnusedEntityIndex(s32 kind, bool split);
CEntity *Level_SpawnBuilding(s32 type, s32 x, s32 z, s32 a, s32 owner, s32 faction, s32 keep_units);
CBuilding *Level_BuildStructure(s32 type, s32 x, s32 z, s32 a);
CBuilding *FindFirstBuilding(s32 owner);
bool Level_IsDownloadedMap();
void *NetPacker_EncapsulateBuildingSpawn(s32 slot, s32 type, s32 x, s32 z, s32 a, s32 owner, s32 faction);
void *NetPacker_EncapsulatePacketDropSuperweapon(s32 type, s32 x, s32 z, s32 layer);
void Selection_GetGroupCounts(s32 group);
BuildAnim *GetBuildingAnimEntry(s32 type, s32 state, s32 faction);
void UtilEntity_Load_WayPoint(PFile *file);
void UtilEntity_Load_Trigger(PFile *file);
s32 MapIndex_FindById(u32 id);
void ResetProductionSlots() __attribute__((nothrow));
void Level_ClearOffTimes();
void ResetMissionStats();
void SquadCounters_Reset();
void ResetLevelEntities();
void ResetScriptRunners();
void Script_LoadScripts();
void ResetWaypoints();
void UtilEntity_Triggers_Clean();
void UtilEntity_Objectives_Clean();
void LoadEntitiesFile();
void LoadVoiceFolders(s32 faction, u32 language);
s32 StartScript(s32 id, s32 a, s32 b, s32 c, s32 d);
s32 StartAiScript(s32 id, s32 a, s32 b, s32 c, s32 d);
void Script_Scripts_Release();
void Pathfinder_Init();
void Pathfinder_Shutdown();
void Sound_UnloadAll();
void Level_UnLoadTexture(const char *name);
void FreeLevelTextures();
void Level_UnLoadLevelTextures();
void LoadTeamTextures();
void DestroyEntityPool();
void FreeUnitMeshSlots();
void Level_InitLevel();
void Level_InitStats();
void Level_LoadLevelMeshes(s32 stage);
void Level_LoadStatic(s32 type);
void Level_LoadLevel(bool from_save);
void Level_InitEntities();
void Level_ReloadLevel(s32 stage, bool from_save);
void Level_LoadTexture(const char *name, s32 *texture);
void ParticleManager_DeleteAllEffects(class CParticleEngine *particles);
void Stub_66f34(CParticleEngine *particles);
class PTextureManager {
public:
    void FreeTexture(s32 texture);
    void SetTexture(s32 texture);
    void UpdateFlags(s32 texture, u32 flags);
    virtual ~PTextureManager();
    virtual s32 AddTexture(const char *name, s32 format, s32 flags);
    s32 AddTexturePVR(const char *name, s32 format);
};
struct CachedTexture { u8 pad_0[0xc]; s32 texture; };
struct TextureCache { virtual void v00(); virtual void Delete(); };
CachedTexture *TextureCache_Find(TextureCache *cache, const char *name);
void TextureCache_Unlink(TextureCache *cache, CachedTexture *entry);
struct SceneTextures { u8 pad_0[8]; PTextureManager *textures; };
#endif
