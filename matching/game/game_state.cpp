// The rules and the state of a running game, 0x3e434 to 0x5a094, one file in the original: stat tables, counts, money, the
// entity pool and its searches, then loading a level, production and repairs, and the texture cache.
#include "player.h"
#include "combat.h"
#include "level.h"

// the pool and the slot tables
s8 g_EntitySlotInUse[POOL_SIZE];
CEntity *g_EntityPool[POOL_SIZE];
MeshSlot *g_UnitMeshSlots[450];
MeshSlot *g_BuildingMeshSlots[256];
MeshSlot *g_PropMeshSlots[128];
MeshSlot *g_BuildupMeshSlots[135];
CSoundBuffer *g_SoundHandles[146];
s32 g_BuildJobs[4 * JOB_WORDS];
s32 g_BuildSlots[4];
s32 g_UnitJobs[10 * UNIT_WORDS];
s32 g_UnitSlots[10];
s32 g_RepairJobs[10 * REPAIR_WORDS];

// the game in progress
u64 g_GameClock, g_FrameCounter;
s32 g_DebugDtMs, g_ActiveSquad;
s32 g_SquadKinds[4], g_SquadCounts1[4], g_SquadCounts2[4], g_SquadCounts3[4];
s32 g_PlayerFaction, g_AiFaction, g_MultiplayerFlag, g_LevelIndex;
bool g_SkirmishByte;
u32 g_DownloadedMapId;
s32 g_PlayerMoney, g_AiMoney;
s32 g_PlayerEconomy, g_PlayerPowerUsed, g_AiPowerOutput, g_AiPowerUsed;
s32 g_PlayerUnitCount, g_AiUnitCount, g_PlayerBuildCount, g_AiBuildCount;
s32 g_PlayerUnitCap, g_AiUnitCap, g_PlayerBuildCap, g_AiBuildCap;
s32 g_SabotageFrames[3][17];
s32 g_StatisticsInts[10];
s16 g_UnitStats[39 * 45];
s32 g_AiCentreX, g_AiCentreZ;
bool g_CinematicSkipFast;
CLevelInfo *g_CurrentLevelInfo;

// what was read from files
BuildAnim (*g_BuildingAnimsAllied)[9], (*g_BuildingAnimsSoviet)[9], (*g_BuildingAnimsJapan)[9];
s16 *g_UnitAnimStats, *g_BulletStats;
s8 *g_AnimTable;
s32 g_BuildingTeamTextures[3][4];
s32 g_SmeTeamTextureTableA[3][4];
s32 g_SeasonTextures[4][2];
s32 g_EffectsTexture, g_RisingSunEffectsTexture;
const char *g_LanguageDirs[5];
const char *g_AlliedVoiceNames[49], *g_JapaneseVoiceNames[49], *g_SovietVoiceNames[49], *g_FxNames[97];
const char *g_TeamTextureNamesBuildings[3][4], *g_TeamTextureNamesUnits[3][4];
const char *g_SeasonTexturePairs[4][2];

s16 g_SuperWeaponStats[20];
s32 g_EntityCountTable[3 * 5012];
s32 g_BuildingStatsAllied[17][37], g_BuildingStatsSoviet[17][37], g_BuildingStatsJapan[17][37];
extern const char *g_StatsFileNames[], *g_LevelInfoPaths[], **g_DownloadedMapPaths;
extern s32 g_EntitiesFilePos;
extern "C" void _PMemSet(void *to, s32 value, u32 size);

struct SelectionReset {                 // the parts of the selection manager a new level clears
    u8 pad_0[4];
    s32 count_4, on_screen_count, remembered_count, pickable_count;
    u32 owner_flags[3];                 // 0x14
    u32 old_flags[3];                   // 0x20
    u8 pad_2c[0x1a34 - 0x2c];
    s32 v1a34;
};
class CSelectionHud { public: void ResetForLevelEnd(); };
void CTerrainEOS_CheckUnits(Terrain *terrain);

extern s32 g_Difficulty;
u32 g_CheatBits;
extern "C" void *malloc(unsigned long size);
extern "C" void free(void *at);
extern "C" char *PStrDup(const char *text);
extern "C" void PFree(void *at);

class TextureLoader { public: virtual void v00(); virtual void v04(); virtual s32 AddTexture(const char *name, s32 format, u32 how); };
class cHNod {
public:
    cHNod(const char *word, s32 number) : next(0), value(number) { key = PStrDup(word); }
    virtual ~cHNod() { PFree(key); }
    cHNod *next;                        // 0x04
    char *key;                          // 0x08
    s32 value;                          // 0x0c
};

// a name ends at a space as well
static inline bool AtEnd(const char *key, const char *name, s32 i)
{
    return ((key[i] == ' ' || !key[i]) && name[i] == ' ') || !name[i];
}

static inline bool SameName(const char *key, const char *name)
{
    for (s32 i = 0;; i++) {
        if (AtEnd(key, name, i)) return true;
        if (key[i] != name[i]) return false;
    }
}

class cStrHash {                        // inline throughout: the compiler puts these behind the last function of the file
public:
    cStrHash(s32 buckets) : size(buckets)
    {
        heads = (cHNod **)malloc(buckets * sizeof(cHNod *));
        for (s32 i = 0; i < size; i++)
            heads[i] = new cHNod("", -1);
    }
    virtual ~cStrHash()
    {
        for (s32 i = 0; i < size; i++) {
            cHNod *node = heads[i];
            while (node) {
                cHNod *next = node->next;
                delete node;
                node = next;
            }
        }
        if (heads)
            free(heads);
    }
    s32 Key(const char *word)
    {
        s32 sum = 0;
        for (s32 i = 0; word[i] && word[i] != ' '; i++)
            sum += word[i];
        return sum % size;
    }
    void Add(const char *word, s32 value)
    {
        s32 i = Key(word);
        cHNod *next;
        cHNod *at = heads[i];
        next = at->next;
        cHNod *node = new cHNod(word, value);
        while (next) {
            at = next;
            next = at->next;
        }
        at->next = node;
    }
    cHNod *Get(const char *word)
    {
        if (!word) return 0;
        for (cHNod *node = heads[Key(word)]->next; node; node = node->next)
            if (SameName(node->key, word)) return node;
        return 0;
    }
    void Delete(cHNod *node)
    {
        s32 i = Key(node->key);
        cHNod *at = heads[i];
        while (at->next != node)
            at = at->next;
        at->next = node->next;
        delete node;
    }
    cHNod **heads;                      // 0x04
    s32 size;                           // 0x08
};
cStrHash *g_TextureCache;               // the value of a node is the texture

s32 GetSuperWeaponStat(s32 which, s32 stat)
{
    return g_SuperWeaponStats[which * 5 + stat];
}

BuildAnim *GetBuildingAnimEntry(s32 type, s32 state, s32 faction)
{
    switch (faction) {
    case 0:
        return (BuildAnim *)((u8 *)g_BuildingAnimsSoviet + type * 216 + state * 24);
    case 1:
        return (BuildAnim *)((u8 *)g_BuildingAnimsAllied + type * 216 + state * 24);
    case 2:
        return (BuildAnim *)((u8 *)g_BuildingAnimsJapan + type * 216 + state * 24);
    }
    return 0;
}

// an empty stub in the original, so its one caller, the building on an expansion point, never gets a target
CEntity *FindExpansionPointAt(fixed x, fixed z, s32 radius)
{
    return 0;
}

// indices widened to 64 bits and the test turned around: how the original wrote it is unknown, the registers need it
void Level_IncEntityNo(s32 kind, s32 type, s32 owner, s32 sub)
{
    if (kind == 6)
        g_EntityCountTable[owner * 5012 + type + 4992]++;
    else if (!(kind != 5)) {
        s64 at = sub * 39 + type;
        g_EntityCountTable[owner * 5012 + at]++;
    } else if (kind == 13)
        g_EntityCountTable[(s64)(owner * 5012 + type + 5009)]++;
}

void Level_DecEntityNo(s32 kind, s32 type, s32 owner, s32 sub)
{
    if (kind == 6)
        g_EntityCountTable[owner * 5012 + type + 4992]--;
    else if (!(kind != 5)) {
        s64 at = sub * 39 + type;
        g_EntityCountTable[owner * 5012 + at]--;
    } else if (kind == 13)
        g_EntityCountTable[(s64)(owner * 5012 + type + 5009)]--;
}

s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 sub)
{
    if (kind == 6)
        return g_EntityCountTable[owner * 5012 + type + 4992];
    if (kind == 5)
        return g_EntityCountTable[owner * 5012 + sub * 39 + type];
    if (kind == 13)
        return g_EntityCountTable[owner * 5012 + type + 5009];
    return -1;
}

CEntity *Level_GetEntity(s32 slot)
{
    if ((u32)slot < 1658 && g_EntitySlotInUse[slot] == 1)
        return g_EntityPool[slot];
    return 0;
}

s32 Level_GetUnitStats(s32 type, s32 stat)
{
    return g_UnitStats[type * 45 + stat];
}

void ResetProductionSlots()
{
    for (s32 i = 0; i < 4; i++) {
        g_BuildSlots[i] = -1;
        BUILD(i, JOB_TYPE) = -1;
        BUILD(i, JOB_OWNER) = -1;
    }
    for (s32 i = 0; i < 10; i++) {
        g_UnitSlots[i] = -1;
        TRAIN(i, UNIT_TYPE) = -1;
        TRAIN(i, UNIT_PRODUCER) = -1;
    }
    for (s32 i = 0; i < 10; i++)
        REPAIR(i, REPAIR_SLOT) = -1;
}

s32 GetBulletStat(s32 bullet, s32 stat)
{
    if ((u32)bullet > 31)
        return 0;
    return g_BulletStats[bullet * 11 + stat];
}

s32 Level_GetUnitAnimStats(s32 type, s32 state)
{
    return g_UnitAnimStats[type * 17 + state];
}

__attribute__((noinline)) s32 GetBuildingStat(s32 faction, s32 type, s32 stat)
{
    switch (faction) {
    case 0:
        return g_BuildingStatsSoviet[type][stat];
    case 1:
        return g_BuildingStatsAllied[type][stat];
    case 2:
        return g_BuildingStatsJapan[type][stat];
    }
    return 0;
}

s32 GetBuildTime(s32 owner, s32 faction, s32 type)
{
    s32 ms = GetBuildingStat(faction, type, 21) * 1000;
    u32 difficulty = g_Difficulty;
    if (owner != 0 || difficulty != 0)
        return ms;
    if (g_RedAlert3->online != 1 && ((g_LevelIndex >= 1 && g_LevelIndex <= 8) || (g_LevelIndex == 24 && g_DownloadedMapId >= 3000)))
        ms -= ms / 5;
    return ms;
}

s32 Level_HasPower(s32 owner)
{
    if (owner == 0) {
        if (g_PlayerPowerUsed < g_PlayerEconomy)
            return g_SabotageFrames[0][1] <= 0;
    } else if (owner == 1) {
        if (g_AiPowerUsed < g_AiPowerOutput)
            return g_SabotageFrames[1][1] <= 0;
    }
    return 0;
}

void Level_ClearOffTimes()
{
    for (s32 i = 0; i < 3; i++)
        for (s32 j = 0; j < 17; j++)
            g_SabotageFrames[i][j] = 0;
}

void ResetMissionStats()
{
    for (s32 i = 0; i < 10; i++)
        g_StatisticsInts[i] = 0;
}

void Level_UpdateOffTimes()
{
    for (s32 i = 0; i < 3; i++)
        for (s32 j = 0; j < 17; j++)
            if (g_SabotageFrames[i][j] > 0)
                g_SabotageFrames[i][j]--;
}

void SquadCounters_Reset()
{
    for (s32 i = 0; i < 4; i++) {
        g_SquadKinds[i] = 0;
        g_SquadCounts1[i] = 0;
        g_SquadCounts2[i] = 0;
        g_SquadCounts3[i] = 0;
    }
}

void FreeUnitMeshSlots()
{
    for (s32 i = 0; i < 256; i++)
        if (g_BuildingMeshSlots[i]) {
            g_BuildingMeshSlots[i]->Delete();
            g_BuildingMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 450; i++)
        if (g_UnitMeshSlots[i]) {
            g_UnitMeshSlots[i]->Delete();
            g_UnitMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 128; i++)
        if (g_PropMeshSlots[i]) {
            g_PropMeshSlots[i]->Delete();
            g_PropMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 135; i++)
        if (g_BuildupMeshSlots[i]) {
            g_BuildupMeshSlots[i]->Delete();
            g_BuildupMeshSlots[i] = 0;
        }
}

void Sound_UnloadAll()
{
    for (s32 i = 0; i < 146; i++)
        if (g_SoundHandles[i]) {
            g_SoundHandles[i]->Delete();
            g_SoundHandles[i] = 0;
        }
}

// split: in a network game the host takes the lower half of a range, the other side the upper half
void GetPoolRange(s32 kind, s32 *first, s32 *end, bool split)
{
    switch (kind) {
    case 5:
        *first = POOL_UNITS;
        *end = POOL_BUILDINGS;
        break;
    case 6:
        *first = POOL_BUILDINGS;
        *end = POOL_PROJECTILES;
        break;
    case 0:
        *first = POOL_DECORATORS;
        *end = POOL_GARRISONS;
        break;
    case 11:
        *first = POOL_GARRISONS;
        *end = POOL_BRIDGES;
        break;
    case 8:
        *first = POOL_BRIDGES;
        *end = POOL_CONTROL_BRIDGES;
        break;
    case 9:
        *first = POOL_CONTROL_BRIDGES;
        *end = POOL_EXPANSION_POINTS;
        break;
    case 10:
        *first = POOL_EXPANSION_POINTS;
        *end = POOL_SUPER_WEAPONS;
        break;
    case 14:
        *first = POOL_SUPER_WEAPONS;
        *end = POOL_ANIM_DECORATORS;
        break;
    case 2:
        *first = POOL_ANIM_DECORATORS;
        *end = POOL_SIZE;
        break;
    default:
        *first = POOL_PROJECTILES;
        *end = POOL_DECORATORS;
        break;
    }
    if (split) {
        if (g_MultiplayerFlag == 1)
            *end = *first + (*end - *first) / 2;
        else if (g_MultiplayerFlag == 2)
            *first += (*end - *first) / 2;
    }
}

// The 60 garrison slots are shared with the expansion bases: the upper 30 belong to the other side of a network game.
s32 FindGarrisonSlot(s32 owner)
{
    s32 first = POOL_GARRISONS, end = POOL_BRIDGES;
    if (g_RedAlert3->online == 1) {
        if ((owner == 0 && g_MultiplayerFlag != 2) || (owner != 0 && g_MultiplayerFlag == 2))
            end = POOL_GARRISONS + 30;
        else
            first = POOL_GARRISONS + 30;
    }
    for (s32 i = first; i < end; i++)
        if (!g_EntitySlotInUse[i])
            return i;
    return -1;
}

s32 Level_GetUnusedEntityIndex(s32 kind, bool split)
{
    s32 first = 0, end = 0;
    GetPoolRange(kind, &first, &end, split);
    if ((kind == 0 || (kind == 5 || kind == 6)) || kind == 2 || kind == 11 || kind == 8 || kind == 9 || kind == 10 || kind == 14) {
        for (s32 i = first; i < end; i++)
            if (!g_EntitySlotInUse[i])
                return i;
        return -1;
    }
    s32 found = -1;
    for (s32 i = POOL_PROJECTILES; i < POOL_DECORATORS; i++)
        if (!g_EntitySlotInUse[i]) {
            if (found == -1)
                found = i;
            if (g_EntityPool[i]->kind == kind)
                return i;
        }
    return found;
}

bool Level_IsDownloadedMap()
{
    return g_LevelIndex == 24 && g_DownloadedMapId >= 3000;
}

s32 GetProductionClockDegrees(s32 job)
{
    if (g_BuildSlots[job] <= 0)
        return -1;
    return 360 - (s32)(g_BuildSlots[job] * 360.0f / GetBuildTime(BUILD(job, JOB_OWNER), BUILD(job, JOB_FACTION), BUILD(job, JOB_TYPE)));
}

s32 Level_GetRepairStatus(s32 job)
{
    if (g_RepairJobs[job * 2] <= 0)
        return -1;
    return 1;
}

s32 Level_GetBuildingBoundingBox(s32 type)
{
    s16 *entry = (s16 *)GetBuildingAnimEntry(type, 0, g_PlayerFaction);
    if (*entry != -1)
        return g_UnitMeshSlots[*entry]->GetCollisionBox();
    return 0;
}

void RefundBuilding(s32 job, s32 a)
{
    s64 cost = GetBuildingStat(BUILD(job, JOB_FACTION), BUILD(job, JOB_TYPE), 16);
    if (BUILD(job, JOB_OWNER) == 0)
        g_PlayerMoney += cost;
    BUILD(job, JOB_TYPE) = -1;
    BUILD(job, JOB_OWNER) = -1;
    g_BuildSlots[job] = -1;
}

void Level_UnpauseBuild(s32 job)
{
    BUILD(job, JOB_RUNNING) = 1;
}

void RefundUnit(s32 job)
{
    if (job < 0)
        return;
    g_PlayerMoney += g_UnitStats[TRAIN(job, UNIT_TYPE) * 45 + 10];
    TRAIN(job, UNIT_TYPE) = -1;
    TRAIN(job, UNIT_PRODUCER) = -1;
    g_UnitSlots[job] = -1;
}

void Level_RemRepairTask(s32 job)
{
    g_RepairJobs[job * 2] = -1;
}

bool Level_Group_Select(s32 squad)
{
    bool any = false;
    if (squad == 0 || squad == -1) {
        g_ActiveSquad = 0;
        return any;
    }
    for (s32 i = 0; i < POOL_BUILDINGS; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *unit = g_EntityPool[i];
            if (unit->GetGroup() == squad && unit->GetAllegiance() == 0 && !(unit->flags & FLAG_NOT_SELECTABLE)) {
                if (!unit->IsSelected())
                    unit->GetSubType();
                unit->SetSelected(true);
                any = true;
            } else
                unit->SetSelected(false);
        }
    g_ActiveSquad = squad;
    return any;
}

// by the number the level file or a script gave it; kind: 5 units, 6 buildings, -1 any
CEntity *Level_GetEntityById(s32 kind, s32 id)
{
    if (id == 0 || id == -1)
        return 0;
    if (kind == -1 || kind == 5)
        for (s32 i = 0; i < POOL_BUILDINGS; i++)
            if (g_EntitySlotInUse[i] == 1 && g_EntityPool[i]->id == id)
                return g_EntityPool[i];
    if (kind == 6 || kind == -1)
        for (s32 i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++)
            if (g_EntitySlotInUse[i] == 1 && g_EntityPool[i]->id == id)
                return g_EntityPool[i];
    for (s32 i = POOL_PROJECTILES; i < POOL_SIZE; i++)
        if (g_EntitySlotInUse[i] == 1 && g_EntityPool[i]->id == id)
            return g_EntityPool[i];
    return 0;
}

// the construction yard of a side
CBuilding *FindFirstBuilding(s32 owner)
{
    for (s32 i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *b = g_EntityPool[i];
            if (b->owner == owner && b->type == 0 && b->status != BUILDING_CONSTRUCTING)
                return (CBuilding *)b;
        }
    return 0;
}

// the primary building that can make this type, or the last other one that can
CBuilding *Level_FindSpawnBuilding(s32 type, s32 owner)
{
    CBuilding *found = 0;
    for (s32 i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CBuilding *b = (CBuilding *)g_EntityPool[i];
            if (b->owner == owner && b->status != BUILDING_CONSTRUCTING) {
                if ((u32)type >= 64) {
                    found = 0;
                    break;
                }
                if (type < 32) {
                    if (!(b->producible[3] & (1 << type)))
                        continue;
                } else if (!(b->producible[4] & (1 << (type - 32)))) {
                    continue;
                }
                if (b->IsPrimary()) {
                    found = b;
                    break;
                }
                found = b;
            }
        }
    return found;
}

void ClearPrimaryFlags(s32 type, s32 owner)
{
    for (s32 i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CBuilding *b = (CBuilding *)g_EntityPool[i];
            if (b->owner == owner && b->type == type)
                ((CPrimary *)b)->SetPrimary(false);
        }
}

void Level_EndLevel()
{
}

s32 Level_Group_GetLeader(s32 choice)
{
    return -1;
}

// as written it answers no for a building that needs nothing
bool CheckBuildPrerequisites(s32 owner, s32 faction, s32 job)
{
    s32 need = GetBuildingStat(faction, BUILD(job, JOB_TYPE), 3);
    if (need == 0)
        return false;
    while (need > 0) {
        if ((need & 1) && !(need & g_SelectionManager->owner_flags[owner]))
            return false;
        need >>= 1;
    }
    return true;
}

void Level_RepairBuilding(s32 slot, s32 ms)
{
    CBuilding *b = (CBuilding *)Level_GetEntity(slot);
    if (!b)
        return;
    if (b->GetLife() >= b->GetInitialLife())
        return;
    s32 hp = (s32)(float)GetBuildingStat(b->GetFaction(), b->GetSubType(), 25);
    s32 cost = (s32)(float)GetBuildingStat(b->GetFaction(), b->GetSubType(), 27);
    if (b->owner == 0) {
        if (g_PlayerMoney - cost > 0) {
            if (!(g_CheatBits & 4))
                g_PlayerMoney -= cost;
            if (b->GetLife() + hp < b->GetInitialLife()) {
                b->AddLife(hp);
                if (b->kind == 6 && b->damaged && b->GetLife() > b->GetInitialLife() / 2) {
                    b->SetAnim(0, 0);
                    b->damaged = 0;
                }
            } else
                b->SetLife(b->GetInitialLife());
        }
    } else if (b->owner == 1) {
        if (g_AiMoney - cost > 0) {
            if (!(g_CheatBits & 4))
                g_AiMoney -= cost;
            if (b->GetLife() + hp < b->GetInitialLife()) {
                b->AddLife(hp);
                if (b->kind == 6 && b->damaged && b->GetLife() > b->GetInitialLife() / 2) {
                    b->SetAnim(0, 0);
                    b->damaged = 0;
                }
            } else
                b->SetLife(b->GetInitialLife());
        }
    }
    if (b->kind == 6)
        b->repaired_at = PGetTime();
}

void Level_DeleteEntity(s32 slot)
{
    CEntity *entity = Level_GetEntity(slot);
    if (!entity)
        return;
    if (entity->kind == 5) {
        CUnit *unit = (CUnit *)entity;
        SOUND->StopChannel(unit->sound_channel);
        if (unit->container >= 0) {
            CEntity *container = Level_GetEntity(unit->container);
            if (container)
                container->GarrisonBld_RemoveUnitByLevelId(unit->slot);
        }
        if (unit->GetGroup() > 0) {
            unit->GetGroup();
            if (unit->GetAllegiance() == 1) {
                s32 group = unit->GetGroup();
                if (g_RedAlert3->GetOpponent()->groups[group].members > 0)
                    g_RedAlert3->GetOpponent()->groups[group].members--;
            }
        }
    }
    g_EntitySlotInUse[slot] = 0;
    entity->Destructor();
}

CUnit *Level_TrainUnit(s32 type, s32 producer)
{
    if (g_PlayerUnitCount >= g_PlayerUnitCap)
        return 0;
    CUnit *unit = 0;
    CBuilding *building = 0;
    if (producer > 0)
        building = (CBuilding *)Level_GetEntityById(6, producer);
    if (!building)
        building = Level_FindSpawnBuilding(type, 0);
    if (building) {
        unit = building->SpawnNewUnit(type);
        building->SetState(6);
    }
    return unit;
}

// all the rule tables, then the level's own description
void Level_InitStats()
{
    PFile file;
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[11], 1);
    else
        file.Open(g_StatsFileNames[0], 1);
    file.Read(g_BuildingStatsSoviet, sizeof(s32[17][37]));
    file.Close();
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[12], 1);
    else
        file.Open(g_StatsFileNames[1], 1);
    file.Read(g_BuildingStatsAllied, sizeof(s32[17][37]));
    file.Close();
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[13], 1);
    else
        file.Open(g_StatsFileNames[2], 1);
    file.Read(g_BuildingStatsJapan, sizeof(s32[17][37]));
    file.Close();
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[15], 1);
    else
        file.Open(g_StatsFileNames[4], 1);
    file.Read(g_UnitStats, 39 * 45 * 2);
    file.Close();
    if (g_LevelIndex != 24)
        g_CurrentLevelInfo->LoadInfo(g_LevelInfoPaths[g_LevelIndex]);
    else if (g_DownloadedMapId >= 3000)
        g_CurrentLevelInfo->LoadInfo(g_DownloadedMapPaths[MapIndex_FindById(g_DownloadedMapId)]);
    else {
        char path[256] = {0};
        _PStrCpy(path, g_MenuManager->level_name);
        _PStrCat(path, "_level_info.xml");
        g_CurrentLevelInfo->LoadInfo(path);
    }
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[16], 1);
    else
        file.Open(g_StatsFileNames[6], 1);
    file.Read(g_SuperWeaponStats, 4 * 5 * 2);
    file.Close();
    file.Open(g_StatsFileNames[5], 1);
    s32 size = file.Size();
    g_AnimTable = (s8 *)new u8[size];
    file.Read(g_AnimTable, size);
    file.Close();
    if (g_RedAlert3->online == 1)
        file.Open(g_StatsFileNames[14], 1);
    else
        file.Open(g_StatsFileNames[3], 1);
    g_BulletStats = (s16 *)new u8[32 * 11 * 2];
    file.Read(g_BulletStats, 32 * 11 * 2);
    file.Close();
    file.Open(g_StatsFileNames[7], 1);
    size = file.Size();
    g_UnitAnimStats = new s16[size / 2];
    file.Read(g_UnitAnimStats, size);
    file.Close();
    file.Open(g_StatsFileNames[8], 1);
    size = file.Size() * 2;
    g_BuildingAnimsAllied = (BuildAnim (*)[9])new s16[size / 2];
    file.Read(g_BuildingAnimsAllied, size);
    file.Close();
    file.Open(g_StatsFileNames[9], 1);
    size = file.Size() * 2;
    g_BuildingAnimsSoviet = (BuildAnim (*)[9])new s16[size / 2];
    file.Read(g_BuildingAnimsSoviet, size);
    file.Close();
    file.Open(g_StatsFileNames[10], 1);
    size = file.Size() * 2;
    g_BuildingAnimsJapan = (BuildAnim (*)[9])new s16[size / 2];
    file.Read(g_BuildingAnimsJapan, size);
    file.Close();
}

CEntity *Level_SpawnEntity(s32 kind, bool split)
{
    CEntity *entity = 0;
    s32 slot = Level_GetUnusedEntityIndex(kind, split);
    if (slot >= 0) {
        entity = g_EntityPool[slot];
        entity->EntityConstructor(kind);
        g_EntitySlotInUse[slot] = 1;
    }
    return entity;
}

CEntity *Level_SpawnBuilding(s32 type, s32 x, s32 z, s32 a, s32 owner, s32 faction, bool keep_units)
{
    CBuilding *b = (CBuilding *)Level_SpawnEntity(6, true);
    if (b) {
        b->type = type;
        b->SetPosition(IntToFix(x), 0, IntToFix(z));
        b->owner = owner;
        b->faction = faction;
        b->Init();
        b->Init2(false);
        if (!keep_units)
            b->ScatterUnitsFromFootprint();
    }
    return b;
}

// the player's own placement: nothing above the building limit or while the construction yard is sabotaged
CBuilding *Level_BuildStructure(s32 type, s32 x, s32 z, s32 a)
{
    if (g_PlayerBuildCount >= g_PlayerBuildCap)
        return 0;
    if (g_SabotageFrames[0][0] > 0)
        return 0;
    CEntity *b = Level_SpawnBuilding(type, x, z, a, 0, g_PlayerFaction, 0);
    if (b) {
        CBuilding *yard = FindFirstBuilding(0);
        if (yard)
            yard->SetState(BUILDING_STATUS_6);
        g_StatisticsInts[0]++;
        if (g_RedAlert3->online == 1)
            g_RedAlert3->GetOpponent()->WriteBuildingSpawn(NetPacker_EncapsulateBuildingSpawn(b->slot, type, x, z, a, 0, g_PlayerFaction));
    }
    return (CBuilding *)b;
}

// a finished building is put down: it starts with a quarter of its hit points
CBuilding *ReleasePlacedBuilding(s32 job, s32 x, s32 z, s32 slot)
{
    CEntity *entity = 0;
    if (slot != -1)
        entity = g_EntityPool[slot];
    BUILD(job, JOB_X) = x;
    BUILD(job, JOB_Z) = z;
    if (!entity)
        entity = Level_BuildStructure(BUILD(job, JOB_TYPE), BUILD(job, JOB_X), z, 0);
    if (entity) {
        entity->SetState(BUILDING_CONSTRUCTING);
        ((CBuilding *)entity)->hp_last_update = 0;
        ((CBuilding *)entity)->hp = ((CBuilding *)entity)->max_hp / 4;
        BUILD(job, JOB_SLOT) = entity->slot;
    }
    return (CBuilding *)entity;
}

// the level's entities: one tag byte, then a record
void LoadEntitiesFile()
{
    const char *path = g_CurrentLevelInfo->entities_path, *again;
    PFile *file = new PFile(path, 1);
    char tag = 0;
    if (file->IsOpen()) {
        file->Seek(0, 2);
        file->Seek(0, 0);
    }
    for (;;) {
        if (Level_IsDownloadedMap()) {
            g_EntitiesFilePos = file->Seek(0, 1);
            file->Close();
            delete file;
            again = g_CurrentLevelInfo->entities_path;
            file = new PFile(again, 1);
            file->Seek(g_EntitiesFilePos, 0);
        }
        if (file->Read(&tag, 1) <= 0)
            break;
        if (!(tag == 10 || tag == 6 || tag == 5 || tag == 0 || tag == 2 || tag == 4 || tag == 108 || tag == 8 ||
            tag == 9 || tag == 11))
            break;
        switch (tag) {
        case 4:
            UtilEntity_Load_WayPoint(file);
            break;
        case 108:
            UtilEntity_Load_Trigger(file);
            break;
        case 12: case 101: case 102: case 116:
            break;
        default: {
            CEntity *entity = Level_SpawnEntity(tag, false);
            if (entity)
                entity->Load((CStream *)file);
        }
        }
    }
    file->Close();
    delete file;
}

void LoadVoiceFolders(s32 faction, u32 language)
{
    char folder[64];
    const char **names;
    if (language > 4)
        language = 0;
    switch (faction) {
    case 0:
        _PSprintf(folder, "audio/UI_Soviets/%s", g_LanguageDirs[language]);
        names = g_SovietVoiceNames;
        break;
    case 1:
        _PSprintf(folder, "audio/UI_Allies/%s", g_LanguageDirs[language]);
        names = g_AlliedVoiceNames;
        break;
    case 2:
        _PSprintf(folder, "audio/UI_Japanese/%s", g_LanguageDirs[language]);
        names = g_JapaneseVoiceNames;
        break;
    default:
        names = 0;
    }
    CSoundSystem *sound = SOUND;
    for (s32 i = 0; i < 49; i++)
        g_SoundHandles[i] = names[i] ? sound->Load(folder, names[i]) : 0;
    for (s32 i = 0; i < 97; i++)
        g_SoundHandles[49 + i] = g_FxNames[i] ? sound->Load("audio/FX", g_FxNames[i]) : 0;
    sound->SetVolume(0);
    sound->SetVolume(1);
    __PDebug("Sounds OK\n");
}

// the models of one stage of the loading screen
void Level_LoadLevelMeshes(s32 stage)
{
    float scale;
    switch (stage) {
    case 1:
        g_UnitMeshSlots[4] = new CMeshKeyFrame_3DS("Meshes/", "soviet_barrack.sme", 1.0f, 2000, false, false);
        g_UnitMeshSlots[5] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_tower.sme", 1.0f, 2000, false, false);
        g_UnitMeshSlots[6] = new CMeshKeyFrame_3DS("Meshes/", "war_factory.sme", 1.2f, 2000, false, false);
        g_UnitMeshSlots[7] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry.sme", 1.2f, 5000, false, false);
        g_UnitMeshSlots[12] = new CMeshKeyFrame_3DS("Meshes/", "kirov_idle.sme", 0.6f, 300, true, false);
        g_UnitMeshSlots[13] = new CMeshKeyFrame_3DS("Meshes/", "kirov_move.sme", 0.6f, 300, true, false);
        g_UnitMeshSlots[14] = new CMeshKeyFrame_3DS("Meshes/", "kirov_die.sme", 0.6f, 3000, true, false);
        g_UnitMeshSlots[15] = new CMeshKeyFrame_3DS("Meshes/", "natasha_idle_cycle.sme", 0.8f, 2000, false, false);
        g_UnitMeshSlots[16] = new CMeshKeyFrame_3DS("Meshes/", "natasha_move_cycle.sme", 0.8f, 500, false, false);
        g_UnitMeshSlots[18] = new CMeshKeyFrame_3DS("Meshes/", "conscript_idle_cycle.sme",
            0.6f, 2000, false, false);
        g_UnitMeshSlots[19] = new CMeshKeyFrame_3DS("Meshes/", "conscript_move_cycle.sme", 0.6f, 800, false, false);
        g_UnitMeshSlots[21] = new CMeshKeyFrame_3DS("Meshes/", "rocket_squad_stay_cycle.sme",
            6.0f, 2000, false, false);
        g_UnitMeshSlots[22] = new CMeshKeyFrame_3DS("Meshes/", "rocket_squad_move_cycle.sme",
            6.0f, 800, false, false);
        g_UnitMeshSlots[42] = new CMeshKeyFrame_3DS("Meshes/", "rocket_squad_fire_cycle.sme",
            6.0f, 2150, false, false);
        g_UnitMeshSlots[101] = new CMeshKeyFrame_3DS("Meshes/", "rocket_squad_death_cycle.sme",
            0.6f, 1500, false, false);
        g_UnitMeshSlots[187] = new CMeshKeyFrame_3DS("Meshes/", "allies_power_plant_base_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[188] = new CMeshKeyFrame("Meshes/", "allies_power_plant_pillars_100H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[187], true, 0, false);
        g_UnitMeshSlots[189] = new CMeshKeyFrame("Meshes/", "allies_power_plant_fans_100H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[187], true, 0, false);
        g_UnitMeshSlots[330] = new CMeshKeyFrame_3DS("Meshes/", "japan_shinobi_attack.sme",
            0.75f, 2250, false, false);
        g_UnitMeshSlots[331] = new CMeshKeyFrame_3DS("Meshes/", "japan_shinobi_death.sme",
            0.75f, 1400, false, false);
        g_UnitMeshSlots[332] = new CMeshKeyFrame_3DS("Meshes/", "japan_shinobi_idle.sme", 0.75f, 500, false, false);
        g_UnitMeshSlots[333] = new CMeshKeyFrame_3DS("Meshes/", "japan_shinobi_run.sme", 0.75f, 1000, false, false);
        g_UnitMeshSlots[334] = new CMeshKeyFrame_3DS("Meshes/", "japan_izumi_attack1.sme",
            0.4f, 3300, false, false);
        g_UnitMeshSlots[335] = new CMeshKeyFrame_3DS("Meshes/", "japan_izumi_attack2.sme",
            0.4f, 4550, false, false);
        g_UnitMeshSlots[336] = new CMeshKeyFrame_3DS("Meshes/", "japan_izumi_die.sme", 0.4f, 2550, false, false);
        g_UnitMeshSlots[337] = new CMeshKeyFrame_3DS("Meshes/", "japan_izumi_idle.sme", 0.4f, 2000, false, false);
        g_UnitMeshSlots[338] = new CMeshKeyFrame_3DS("Meshes/", "japan_izumi_move.sme", 0.4f, 4550, false, false);
        scale = 1.7f / g_SuperWeaponStats[16] * 2.0f;
        g_UnitMeshSlots[432] = new CMeshKeyFrame_3DS("Meshes/", "izumi_blast.sme", scale, 2000, false, false);
        g_UnitMeshSlots[433] = new CMeshKeyFrame_3DS("Meshes/", "izumi_fire_sphere.sme", 0.5f, 1000, false, false);
        g_UnitMeshSlots[434] = new CMeshKeyFrame_3DS("Meshes/", "izumi_fire_sphere_glow.sme",
            0.5f, 1000, false, false);
        g_UnitMeshSlots[339] = new CMeshKeyFrame_3DS("Meshes/", "japan_imperial_warrior_attack.sme",
            0.75f, 550, false, false);
        g_UnitMeshSlots[340] = new CMeshKeyFrame_3DS("Meshes/", "japan_imperial_warrior_death.sme",
            0.75f, 1500, false, false);
        g_UnitMeshSlots[341] = new CMeshKeyFrame_3DS("Meshes/", "japan_imperial_warrior_idle.sme",
            0.75f, 500, false, false);
        g_UnitMeshSlots[342] = new CMeshKeyFrame_3DS("Meshes/", "japan_imperial_warrior_run.sme",
            0.75f, 850, false, false);
        scale = 8.2f / g_SuperWeaponStats[11] * 4.0f;
        g_UnitMeshSlots[436] = new CMeshKeyFrame_3DS("Meshes/", "decimator_fx.sme", scale, 2000, false, false);
        g_UnitMeshSlots[437] = new CMeshKeyFrame_3DS("Meshes/", "decimator_glow.sme", scale, 2000, false, false);
        break;
    case 2:
        g_UnitMeshSlots[29] = new CMeshKeyFrame_3DS("Meshes/", "natasha_fire.sme", 0.8f, 2150, false, false);
        g_UnitMeshSlots[30] = new CMeshKeyFrame_3DS("Meshes/", "conscript_attack.sme", 0.6f, 1300, false, false);
        g_UnitMeshSlots[33] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_body_idle.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[34] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_turet_idle.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[35] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_body_move.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[36] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_turet_move.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[37] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_body_fire.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[38] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_turet_fire_VC_ANIM.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[39] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_turet_muzzle_flash.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[191] = new CMeshKeyFrame_3DS("Meshes/", "allies_power_plant_base_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[192] = new CMeshKeyFrame("Meshes/", "allies_power_plant_pillars_66H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[191], true, 0, false);
        g_UnitMeshSlots[193] = new CMeshKeyFrame("Meshes/", "allies_power_plant_fans_66H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[191], true, 0, false);
        g_UnitMeshSlots[195] = new CMeshKeyFrame_3DS("Meshes/", "allies_power_plant_base_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[196] = new CMeshKeyFrame("Meshes/", "allies_power_plant_pillars_33H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[195], true, 0, false);
        g_UnitMeshSlots[197] = new CMeshKeyFrame("Meshes/", "allies_power_plant_fans_33H.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[195], true, 0, false);
        g_UnitMeshSlots[198] = new CMeshKeyFrame("Meshes/", "allies_power_plant_rays.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[195], true, 0, false);
        g_UnitMeshSlots[343] = new CMeshKeyFrame_3DS("Meshes/", "japan_tankbuster_attack.sme",
            0.75f, 700, false, false);
        g_UnitMeshSlots[344] = new CMeshKeyFrame_3DS("Meshes/", "japan_tankbuster_death.sme",
            0.75f, 1550, false, false);
        g_UnitMeshSlots[345] = new CMeshKeyFrame_3DS("Meshes/", "japan_tankbuster_idle.sme",
            0.75f, 500, false, false);
        g_UnitMeshSlots[346] = new CMeshKeyFrame_3DS("Meshes/", "japan_tankbuster_run.sme",
            0.75f, 850, false, false);
        g_UnitMeshSlots[347] = new CMeshKeyFrame_3DS("Meshes/", "japan_engineer_death.sme",
            0.75f, 1050, false, false);
        g_UnitMeshSlots[348] = new CMeshKeyFrame_3DS("Meshes/", "japan_engineer_idle.sme",
            0.75f, 500, false, false);
        g_UnitMeshSlots[349] = new CMeshKeyFrame_3DS("Meshes/", "japan_engineer_walk.sme",
            0.75f, 750, false, false);
        g_UnitMeshSlots[350] = new CMeshKeyFrame_3DS("Meshes/", "japan_rocket_angel_attack.sme",
            0.75f, 1000, false, false);
        g_UnitMeshSlots[351] = new CMeshKeyFrame_3DS("Meshes/", "japan_rocket_angel_die.sme",
            0.75f, 1050, false, false);
        g_UnitMeshSlots[352] = new CMeshKeyFrame_3DS("Meshes/", "japan_rocket_angel_idle.sme",
            0.75f, 500, false, false);
        g_UnitMeshSlots[353] = new CMeshKeyFrame_3DS("Meshes/", "japan_rocket_angel_move.sme",
            0.75f, 1050, false, false);
        break;
    case 3:
        g_UnitMeshSlots[51] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_body_fire.mesh",
            0.8f, 500, 0, true, 0, false);
        g_UnitMeshSlots[52] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_turet_fire.mesh",
            0.8f, 500, (CMeshKeyFrame *)g_UnitMeshSlots[51], true, 0, false);
        g_UnitMeshSlots[53] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_turet_muzzle_flash.mesh",
            0.8f, 500, (CMeshKeyFrame *)g_UnitMeshSlots[51], true, 0, false);
        g_UnitMeshSlots[54] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_body_idle.mesh",
            0.8f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[55] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_turet_idle.mesh",
            0.8f, 2000, (CMeshKeyFrame *)g_UnitMeshSlots[54], true, 0, false);
        g_UnitMeshSlots[58] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_body_move.mesh",
            0.8f, 500, 0, true, 0, false);
        g_UnitMeshSlots[59] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_turet_move.mesh",
            0.8f, 500, (CMeshKeyFrame *)g_UnitMeshSlots[58], true, 0, false);
        g_UnitMeshSlots[74] = new CMeshKeyFrame_3DS("Meshes/", "soviet_barrack33.sme", 1.0f, 2000, false, false);
        g_UnitMeshSlots[75] = new CMeshKeyFrame_3DS("Meshes/", "soviet_barrack66.sme", 1.0f, 2000, false, false);
        g_UnitMeshSlots[76] = new CMeshKeyFrame_3DS("Meshes/", "natasha_death.sme", 1.0f, 3500, false, false);
        g_UnitMeshSlots[199] = new CMeshKeyFrame("Meshes/", "allies_sentry_gun_body_100H.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[201] = new CMeshKeyFrame("Meshes/", "allies_sentry_gun_body_66H.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[202] = new CMeshKeyFrame("Meshes/", "allies_sentry_gun_body_33H.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[203] = new CMeshKeyFrame("Meshes/", "allies_sentry_gun_turet.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[204] = new CMeshKeyFrame_3DS("Meshes/", "allies_sentry_gun_barrels_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[205] = new CMeshKeyFrame_3DS("Meshes/", "allies_sentry_gun_barrels_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[206] = new CMeshKeyFrame_3DS("Meshes/", "allies_sentry_gun_barrels_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[354] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_body_idle.sme",
            0.75f, 2000, false, false);
        g_UnitMeshSlots[355] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_turret_idle.sme",
            0.75f, 2000, false, false);
        g_UnitMeshSlots[356] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_body_walk.sme",
            0.75f, 850, false, false);
        g_UnitMeshSlots[357] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_turret_walk.sme",
            0.75f, 850, false, false);
        g_UnitMeshSlots[358] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_body_fire.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[359] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_turret_fire.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[360] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_body_death.sme",
            0.75f, 1300, false, false);
        g_UnitMeshSlots[361] = new CMeshKeyFrame_3DS("Meshes/", "japan_tsunami_tank_turret_death.sme",
            0.75f, 1300, false, false);
        g_UnitMeshSlots[362] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_body_idle.sme",
            0.75f, 2000, false, false);
        g_UnitMeshSlots[363] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_turret_idle.sme",
            0.75f, 2000, false, false);
        g_UnitMeshSlots[364] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_body_move.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[365] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_turret_move.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[366] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_body_fire.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[367] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_turret_fire.sme",
            0.75f, 650, false, false);
        g_UnitMeshSlots[368] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_body_death.sme",
            0.75f, 1300, false, false);
        g_UnitMeshSlots[369] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_turret_death.sme",
            0.75f, 1300, false, false);
        break;
    case 4:
        g_UnitMeshSlots[81] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_tower33.sme",
            1.0f, 2000, false, false);
        g_UnitMeshSlots[82] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_tower66.sme",
            1.0f, 2000, false, false);
        g_UnitMeshSlots[83] = new CMeshKeyFrame_3DS("Meshes/", "war_factory33.sme", 1.2f, 2000, false, false);
        g_UnitMeshSlots[84] = new CMeshKeyFrame_3DS("Meshes/", "war_factory66.sme", 1.2f, 2000, false, false);
        g_UnitMeshSlots[85] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry33.sme", 1.2f, 5000, false, false);
        g_UnitMeshSlots[86] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry66.sme", 1.2f, 5000, false, false);
        g_UnitMeshSlots[93] = new CMeshKeyFrame_3DS("Meshes/", "soviet_power_plant100H.sme",
            1.0f, 2000, false, false);
        g_UnitMeshSlots[94] = new CMeshKeyFrame_3DS("Meshes/", "soviet_power_plant33H.sme",
            1.0f, 2000, false, false);
        g_UnitMeshSlots[95] = new CMeshKeyFrame_3DS("Meshes/", "soviet_power_plant66H.sme",
            1.0f, 2000, false, false);
        g_UnitMeshSlots[211] = new CMeshKeyFrame("Meshes/", "allies_prism_tank_body_idle.mesh",
            0.7f, 700, 0, true, 0, false);
        g_UnitMeshSlots[212] = new CMeshKeyFrame("Meshes/", "allies_prism_tank_turet_idle.mesh",
            0.7f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[211], true, 0, false);
        g_UnitMeshSlots[213] = new CMeshKeyFrame("Meshes/", "allies_prism_tank_body_move.mesh",
            0.7f, 700, 0, true, 0, false);
        g_UnitMeshSlots[214] = new CMeshKeyFrame("Meshes/", "allies_prism_tank_turet_move.mesh",
            0.7f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[213], true, 0, false);
        g_UnitMeshSlots[215] = new CMeshKeyFrame("Meshes/", "allies_prism_tank_body_fire.mesh",
            0.7f, 700, 0, true, 0, false);
        g_UnitMeshSlots[216] = new CMeshKeyFrame_3DS("Meshes/", "allies_prism_tank_turet_fire.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[217] = new CMeshKeyFrame_3DS("Meshes/", "tania_stay.sme", 0.65f, 800, false, false);
        g_UnitMeshSlots[218] = new CMeshKeyFrame_3DS("Meshes/", "tania_move.sme", 0.65f, 2000, false, false);
        g_UnitMeshSlots[219] = new CMeshKeyFrame_3DS("Meshes/", "tania_attack.sme", 0.65f, 700, false, false);
        g_UnitMeshSlots[220] = new CMeshKeyFrame_3DS("Meshes/", "tania_death.sme", 0.65f, 1500, false, false);
        g_UnitMeshSlots[370] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_idle.sme",
            0.65f, 1650, false, false);
        g_UnitMeshSlots[371] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_move.sme",
            0.65f, 2000, false, false);
        g_UnitMeshSlots[372] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_die.sme",
            0.65f, 1050, false, false);
        g_UnitMeshSlots[373] = new CMeshKeyFrame_3DS("Meshes/", "japan_skywing_idle.sme", 0.6f, 2300, false, false);
        g_UnitMeshSlots[374] = new CMeshKeyFrame_3DS("Meshes/", "japan_skywing_move.sme", 0.6f, 2000, false, false);
        g_UnitMeshSlots[375] = new CMeshKeyFrame_3DS("Meshes/", "japan_skywing_death.sme",
            0.6f, 1050, false, false);
        break;
    case 5:
        g_UnitMeshSlots[96] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_body_die.mesh",
            0.8f, 1000, 0, true, 0, false);
        g_UnitMeshSlots[97] = new CMeshKeyFrame("Meshes/", "soviet_apocalypse_turet_die.mesh",
            0.8f, 1000, (CMeshKeyFrame *)g_UnitMeshSlots[96], true, 0, false);
        g_UnitMeshSlots[98] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_body_die.sme",
            7.0f, 1000, false, false);
        g_UnitMeshSlots[99] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_turet_die.sme",
            7.0f, 1000, false, false);
        g_UnitMeshSlots[100] = new CMeshKeyFrame_3DS("Meshes/", "conscript_death.sme", 0.6f, 1500, false, false);
        g_UnitMeshSlots[102] = new CMeshKeyFrame("Meshes/", "soviet_tesla_activate.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[104] = new CMeshKeyFrame("Meshes/", "soviet_power_plant_activate.mesh",
            1.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[105] = new CMeshKeyFrame("Meshes/", "bear_move_cycle.mesh", 47.0f, 400, 0, true, 0, false);
        g_UnitMeshSlots[106] = new CMeshKeyFrame("Meshes/", "bear_death.mesh", 47.0f, 1000, 0, true, 0, false);
        g_UnitMeshSlots[107] = new CMeshKeyFrame("Meshes/", "bear_atack_cycle.mesh",
            47.0f, 1000, 0, true, 0, false);
        g_UnitMeshSlots[108] = new CMeshKeyFrame("Meshes/", "bear_ydle_cycle1.mesh",
            47.0f, 1500, 0, true, 0, false);
        g_UnitMeshSlots[221] = new CMeshKeyFrame("Meshes/", "allies_prism_tower.mesh",
            1.0f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[222] = new CMeshKeyFrame("Meshes/", "allies_prism_tower.mesh",
            1.0f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[223] = new CMeshKeyFrame("Meshes/", "allies_prism_tower.mesh",
            1.0f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[224] = new CMeshKeyFrame("Meshes/", "jet_fighter_idle.mesh", 1.2f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[225] = new CMeshKeyFrame("Meshes/", "jet_fighter_af_idle.mesh",
            1.2f, 2000, (CMeshKeyFrame *)g_UnitMeshSlots[224], true, 0, false);
        g_UnitMeshSlots[226] = new CMeshKeyFrame("Meshes/", "jet_fighter_turbine_idle.mesh",
            1.2f, 2000, (CMeshKeyFrame *)g_UnitMeshSlots[224], true, 0, false);
        g_UnitMeshSlots[227] = new CMeshKeyFrame("Meshes/", "jet_fighter_walk.mesh", 1.2f, 700, 0, true, 0, false);
        g_UnitMeshSlots[228] = new CMeshKeyFrame("Meshes/", "jet_fighter_af_walk.mesh",
            1.2f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[227], true, 0, false);
        g_UnitMeshSlots[229] = new CMeshKeyFrame("Meshes/", "jet_fighter_turbine_walk.mesh",
            1.2f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[227], true, 0, false);
        g_UnitMeshSlots[230] = new CMeshKeyFrame("Meshes/", "allied_engineer_death.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[231] = new CMeshKeyFrame("Meshes/", "allied_engineer_move.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[232] = new CMeshKeyFrame("Meshes/", "allied_engineer_idle.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[233] = new CMeshKeyFrame_3DS("Meshes/", "allies_ore_refinery_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[234] = new CMeshKeyFrame("Meshes/", "allies_ore_refinery_boiler.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[233], true, 0, false);
        g_UnitMeshSlots[235] = new CMeshKeyFrame("Meshes/", "allies_ore_refinery_fans_conveyor.mesh",
            1.0f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[233], true, 0, false);
        g_UnitMeshSlots[376] = new CMeshKeyFrame_3DS("Meshes/", "japan_jet_tengu_idle.sme",
            0.95f, 2300, false, false);
        g_UnitMeshSlots[377] = new CMeshKeyFrame_3DS("Meshes/", "japan_jet_tengu_move.sme",
            0.95f, 800, false, false);
        g_UnitMeshSlots[378] = new CMeshKeyFrame_3DS("Meshes/", "japan_jet_tengu_death.sme",
            0.95f, 1050, false, false);
        g_UnitMeshSlots[379] = new CMeshKeyFrame_3DS("Meshes/", "japan_chopper_vx_idle.sme",
            1.0f, 2300, false, false);
        g_UnitMeshSlots[380] = new CMeshKeyFrame_3DS("Meshes/", "japan_chopper_vx_move.sme",
            1.0f, 800, false, false);
        g_UnitMeshSlots[381] = new CMeshKeyFrame_3DS("Meshes/", "japan_chopper_vx_death.sme",
            1.0f, 2050, false, false);
        g_UnitMeshSlots[382] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_base_33H.sme",
            1.1f, 1000, false, false);
        g_UnitMeshSlots[383] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_base_66H.sme",
            1.1f, 1000, false, false);
        g_UnitMeshSlots[384] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_base_100H.sme",
            1.1f, 1000, false, false);
        g_UnitMeshSlots[385] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_crane.sme",
            1.1f, 4550, false, false);
        break;
    case 6:
        g_UnitMeshSlots[139] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sentry_gun_body_100H.sme",
            1.0f, 300, false, false);
        g_UnitMeshSlots[140] = new CMeshKeyFrame("Meshes/", "soviet_sentry_gun_turet_main_100H.mesh",
            1.0f, 300, 0, true, 0, false);
        g_UnitMeshSlots[141] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sentry_gun_body_66H.sme",
            1.0f, 300, false, false);
        g_UnitMeshSlots[142] = new CMeshKeyFrame("Meshes/", "soviet_sentry_gun_turet_main_66H.mesh",
            1.0f, 300, 0, true, 0, false);
        g_UnitMeshSlots[143] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sentry_gun_body_33H.sme",
            1.0f, 300, false, false);
        g_UnitMeshSlots[144] = new CMeshKeyFrame("Meshes/", "soviet_sentry_gun_turet_main_33H.mesh",
            1.0f, 300, 0, true, 0, false);
        g_UnitMeshSlots[145] = new CMeshKeyFrame("Meshes/", "soviet_sentry_gun_turet_idle.mesh",
            1.0f, 300, 0, true, 0, false);
        g_UnitMeshSlots[146] = new CMeshKeyFrame("Meshes/", "soviet_sentry_gun_turet_fire.mesh",
            1.0f, 300, 0, true, 0, false);
        g_UnitMeshSlots[149] = new CMeshKeyFrame_3DS("Meshes/", "soviet_battle_lab_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[150] = new CMeshKeyFrame_3DS("Meshes/", "soviet_battle_lab_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[151] = new CMeshKeyFrame_3DS("Meshes/", "soviet_battle_lab_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[161] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry_activate_furnal.sme",
            1.2f, 700, false, false);
        g_UnitMeshSlots[162] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry_activate_minerals.sme",
            1.2f, 700, false, false);
        g_UnitMeshSlots[163] = new CMeshKeyFrame("Meshes/", "soviet_spoutnik_idle.mesh",
            0.75f, 700, 0, true, 0, false);
        g_UnitMeshSlots[165] = new CMeshKeyFrame("Meshes/", "soviet_spoutnik_move.mesh",
            0.75f, 700, 0, true, 0, false);
        g_UnitMeshSlots[167] = new CMeshKeyFrame("Meshes/", "soviet_spoutnik_die.mesh",
            0.75f, 700, 0, true, 0, false);
        g_UnitMeshSlots[252] = new CMeshKeyFrame_3DS("Meshes/", "allied_dog_move.sme", 0.5f, 400, false, false);
        g_UnitMeshSlots[253] = new CMeshKeyFrame_3DS("Meshes/", "allied_dog_death.sme", 0.5f, 1000, false, false);
        g_UnitMeshSlots[254] = new CMeshKeyFrame_3DS("Meshes/", "allied_dog_idle.sme", 0.5f, 1500, false, false);
        g_UnitMeshSlots[255] = new CMeshKeyFrame_3DS("Meshes/", "allied_dog_attack.sme", 0.5f, 1000, false, false);
        g_UnitMeshSlots[270] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_body_idle.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[271] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_turret_idle.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[272] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_body_walk.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[273] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_turret_walk.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[274] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_body_fire.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[275] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_turret_fire.sme",
            7.0f, 1500, false, false);
        g_UnitMeshSlots[276] = new CMeshKeyFrame_3DS("Meshes/", "peacemaker_stay.sme", 0.6f, 1500, false, false);
        g_UnitMeshSlots[277] = new CMeshKeyFrame_3DS("Meshes/", "peacemaker_move.sme", 0.6f, 700, false, false);
        g_UnitMeshSlots[278] = new CMeshKeyFrame_3DS("Meshes/", "peacemaker_attack.sme", 0.6f, 1500, false, false);
        g_UnitMeshSlots[279] = new CMeshKeyFrame_3DS("Meshes/", "peacemaker_death.sme", 0.6f, 1500, false, false);
        g_UnitMeshSlots[386] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_base_33H.sme",
            1.3f, 1000, false, false);
        g_UnitMeshSlots[387] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_base_66H.sme",
            1.3f, 1000, false, false);
        g_UnitMeshSlots[388] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_base_100H.sme",
            1.3f, 1000, false, false);
        g_UnitMeshSlots[389] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_crowns_33H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[390] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_crowns_66H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[391] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_crowns_100H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[392] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_lava_33H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[393] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_lava_66H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[394] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_lava_100H.sme",
            1.3f, 1550, false, false);
        g_UnitMeshSlots[395] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_base_33H.sme",
            1.2f, 1550, false, false);
        g_UnitMeshSlots[396] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_piramids_33H.sme",
            1.2f, 1550, false, false);
        g_UnitMeshSlots[397] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_base_66H.sme",
            1.2f, 1550, false, false);
        g_UnitMeshSlots[398] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_piramids_66H.sme",
            1.2f, 1550, false, false);
        g_UnitMeshSlots[399] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_base_100H.sme",
            1.2f, 1550, false, false);
        g_UnitMeshSlots[400] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_piramids_100H.sme",
            1.2f, 1550, false, false);
        break;
    case 7:
        g_UnitMeshSlots[168] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_transform.sme",
            0.5f, 5000, false, false);
        g_UnitMeshSlots[169] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_building_100H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[170] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_antena_100H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[171] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_building_66H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[172] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_antena_66H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[173] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_building_33H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[174] = new CMeshKeyFrame_3DS("Meshes/", "soviet_spoutnik_antena_33H.sme",
            0.5f, 700, false, false);
        g_UnitMeshSlots[175] = new CMeshKeyFrame("Meshes/", "soviet_mig_AIRPLANE.mesh",
            0.9f, 700, 0, true, 0, false);
        g_UnitMeshSlots[176] = new CMeshKeyFrame("Meshes/", "soviet_mig_IDLE_JET_FIRE.mesh",
            0.9f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[175], true, 0, false);
        g_UnitMeshSlots[177] = new CMeshKeyFrame("Meshes/", "soviet_mig_AIRPLANE.mesh",
            0.9f, 700, 0, true, 0, false);
        g_UnitMeshSlots[178] = new CMeshKeyFrame("Meshes/", "soviet_mig_WALK_JET_FIRE.mesh",
            0.9f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[177], true, 0, false);
        g_UnitMeshSlots[179] = new CMeshKeyFrame_3DS("Meshes/", "soviet_mig_DIE.sme", 9.0f, 700, false, false);
        g_UnitMeshSlots[180] = new CMeshKeyFrame("Meshes/", "soviet_engineer_death.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[181] = new CMeshKeyFrame("Meshes/", "soviet_engineer_move.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[182] = new CMeshKeyFrame("Meshes/", "soviet_engineer_idle.mesh",
            15.0f, 700, 0, true, 0, false);
        g_UnitMeshSlots[183] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_move.sme", 1.95f, 700, false, false);
        g_UnitMeshSlots[184] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_idle.sme", 1.95f, 700, false, false);
        g_UnitMeshSlots[185] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_attack.sme",
            1.95f, 700, false, false);
        g_UnitMeshSlots[186] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_death.sme", 1.95f, 700, false, false);
        g_UnitMeshSlots[280] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_bunker_100H.sme",
            0.15f, 1500, false, false);
        g_UnitMeshSlots[281] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_bunker_33H.sme",
            0.15f, 1500, false, false);
        g_UnitMeshSlots[282] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_bunker_66H.sme",
            0.15f, 1500, false, false);
        g_UnitMeshSlots[283] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_idle.sme",
            0.16f, 1500, false, false);
        g_UnitMeshSlots[284] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_move.sme",
            0.16f, 1500, false, false);
        g_UnitMeshSlots[285] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_die.sme",
            0.16f, 1500, false, false);
        g_UnitMeshSlots[286] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_transform.sme",
            0.16f, 5000, false, false);
        g_UnitMeshSlots[287] = new CMeshKeyFrame_3DS("Meshes/", "allied_battle_lab_100H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[288] = new CMeshKeyFrame_3DS("Meshes/", "allied_battle_lab_66H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[289] = new CMeshKeyFrame_3DS("Meshes/", "allied_battle_lab_33H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[401] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_33H.sme",
            0.95f, 1000, false, false);
        g_UnitMeshSlots[402] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_66H.sme",
            0.95f, 1000, false, false);
        g_UnitMeshSlots[403] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_100H.sme",
            0.95f, 1000, false, false);
        g_UnitMeshSlots[404] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_base_33H.sme",
            1.1f, 1650, false, false);
        g_UnitMeshSlots[405] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_base_66H.sme",
            1.1f, 1650, false, false);
        g_UnitMeshSlots[406] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_base_100H.sme",
            1.1f, 1650, false, false);
        g_UnitMeshSlots[407] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_antena.sme",
            1.1f, 1650, false, false);
        break;
    case 8:
        g_UnitMeshSlots[238] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_base_100H.sme",
            1.2f, 1000, false, false);
        g_UnitMeshSlots[239] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_crane_100H.sme",
            1.2f, 5000, false, false);
        g_UnitMeshSlots[242] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_base_66H.sme",
            1.2f, 1000, false, false);
        g_UnitMeshSlots[243] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_crane_66H.sme",
            1.2f, 5000, false, false);
        g_UnitMeshSlots[246] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_base_33H.sme",
            1.2f, 1000, false, false);
        g_UnitMeshSlots[247] = new CMeshKeyFrame_3DS("Meshes/", "soviet_construction_yard_crane_33H.sme",
            1.2f, 5000, false, false);
        g_UnitMeshSlots[256] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_base_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[257] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_antena_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[258] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_R_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[259] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_L_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[260] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_base_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[261] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_antena_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[262] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_R_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[263] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_L_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[290] = new CMeshKeyFrame_3DS("Meshes/", "allied_airfield_100H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[291] = new CMeshKeyFrame_3DS("Meshes/", "allied_airfield_66H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[292] = new CMeshKeyFrame_3DS("Meshes/", "allied_airfield_33H.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[295] = new CMeshKeyFrame_3DS("Meshes/", "allies_construction_yard_base_100H.sme",
            1.1f, 700, false, false);
        g_UnitMeshSlots[296] = new CMeshKeyFrame_3DS("Meshes/", "allies_construction_yard_base_66H.sme",
            1.1f, 700, false, false);
        g_UnitMeshSlots[297] = new CMeshKeyFrame_3DS("Meshes/", "allies_construction_yard_base_33H.sme",
            1.1f, 700, false, false);
        g_UnitMeshSlots[298] = new CMeshKeyFrame("Meshes/", "allies_construction_yard_fans.mesh",
            1.1f, 700, (CMeshKeyFrame *)g_UnitMeshSlots[295], true, 0, false);
        g_UnitMeshSlots[299] = new CMeshKeyFrame_3DS("Meshes/", "allies_construction_yard_carne.sme",
            1.1f, 4000, false, false);
        g_UnitMeshSlots[300] = new CMeshKeyFrame_3DS("Meshes/", "allied_legionaire_stay.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[301] = new CMeshKeyFrame_3DS("Meshes/", "allied_legionaire_walk.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[302] = new CMeshKeyFrame_3DS("Meshes/", "allied_legionaire_fire.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[303] = new CMeshKeyFrame_3DS("Meshes/", "allied_legionaire_die.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[308] = new CMeshKeyFrame_3DS("Meshes/", "allies_hellicopter_idle.sme",
            0.7f, 700, true, false);
        g_UnitMeshSlots[309] = new CMeshKeyFrame_3DS("Meshes/", "allies_hellicopter_move.sme",
            0.7f, 700, true, false);
        g_UnitMeshSlots[310] = new CMeshKeyFrame_3DS("Meshes/", "allies_hellicopter_die.sme",
            0.7f, 700, true, false);
        g_UnitMeshSlots[408] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_base_33H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[409] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_turret_33H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[410] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_base_66H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[411] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_turret_66H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[412] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_base_100H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[413] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_turret_100H.sme",
            1.0f, 1000, false, false);
        g_UnitMeshSlots[414] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_charger.sme",
            1.0f, 1050, false, false);
        g_UnitMeshSlots[415] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_33H.sme",
            1.2f, 1000, false, false);
        g_UnitMeshSlots[416] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_66H.sme",
            1.2f, 1000, false, false);
        g_UnitMeshSlots[417] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_100H.sme",
            1.2f, 1000, false, false);
        break;
    case 9:
        g_UnitMeshSlots[264] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_base_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[265] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_antena_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[266] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_R_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[267] = new CMeshKeyFrame_3DS("Meshes/", "soviet_airfield_door_L_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[268] = new CMeshKeyFrame_3DS("Meshes/", "soviet_twinblade_idle.sme",
            0.6f, 200, false, false);
        g_UnitMeshSlots[269] = new CMeshKeyFrame_3DS("Meshes/", "soviet_twinblade_death.sme",
            0.6f, 1000, false, false);
        g_UnitMeshSlots[304] = new CMeshKeyFrame_3DS("Meshes/", "soviet_flak_stay.sme", 0.6f, 700, false, false);
        g_UnitMeshSlots[305] = new CMeshKeyFrame_3DS("Meshes/", "soviet_flak_move.sme", 0.6f, 700, false, false);
        g_UnitMeshSlots[306] = new CMeshKeyFrame_3DS("Meshes/", "soviet_flak_fire.sme", 0.6f, 700, false, false);
        g_UnitMeshSlots[307] = new CMeshKeyFrame_3DS("Meshes/", "soviet_flak_die.sme", 0.6f, 700, false, false);
        g_UnitMeshSlots[312] = new CMeshKeyFrame_3DS("Meshes/", "allies_century_bomber_idle.sme",
            0.2f, 700, false, false);
        g_UnitMeshSlots[313] = new CMeshKeyFrame_3DS("Meshes/", "allies_century_bomber_move.sme",
            0.2f, 700, false, false);
        g_UnitMeshSlots[314] = new CMeshKeyFrame_3DS("Meshes/", "allies_century_bomber_die.sme",
            0.2f, 700, false, false);
        g_UnitMeshSlots[316] = new CMeshKeyFrame_3DS("Meshes/", "allies_barracks_main_100H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[317] = new CMeshKeyFrame_3DS("Meshes/", "allies_barracks_main_66H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[318] = new CMeshKeyFrame_3DS("Meshes/", "allies_barracks_main_33H.sme",
            1.0f, 700, false, false);
        g_UnitMeshSlots[319] = new CMeshKeyFrame_3DS("Meshes/", "allies_war_factory_100H.sme",
            9.9f, 700, false, false);
        g_UnitMeshSlots[320] = new CMeshKeyFrame_3DS("Meshes/", "allies_war_factory_66H.sme",
            9.9f, 700, false, false);
        g_UnitMeshSlots[321] = new CMeshKeyFrame_3DS("Meshes/", "allies_war_factory_33H.sme",
            9.9f, 700, false, false);
        g_UnitMeshSlots[322] = new CMeshKeyFrame_3DS("Meshes/", "allies_war_factory_fans.sme",
            9.9f, 700, false, false);
        g_UnitMeshSlots[323] = new CMeshKeyFrame_3DS("Meshes/", "allied_airfield_antena.sme",
            1.0f, 1500, false, false);
        g_UnitMeshSlots[324] = new CMeshKeyFrame_3DS("Meshes/", "allies_prism_tank_body_die.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[325] = new CMeshKeyFrame_3DS("Meshes/", "allies_prism_tank_turet_die.sme",
            0.7f, 700, false, false);
        g_UnitMeshSlots[326] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_body_die.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[327] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_turret_die.sme",
            7.0f, 2000, false, false);
        g_UnitMeshSlots[418] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_base_33H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[419] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_base_66H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[420] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_base_100H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[421] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_turret_33H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[422] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_turret_66H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[423] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_turret_100H.sme",
            0.8f, 1000, false, false);
        g_UnitMeshSlots[424] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_pistols.sme",
            0.8f, 450, false, false);
        g_UnitMeshSlots[425] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_33H.sme", 1.3f, 1000, false, false);
        g_UnitMeshSlots[426] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_66H.sme", 1.3f, 1000, false, false);
        g_UnitMeshSlots[427] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_100H.sme",
            1.3f, 1000, false, false);
        g_UnitMeshSlots[428] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_transform.sme",
            0.65f, 1800, false, false);
        g_UnitMeshSlots[429] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_building_33H.sme",
            0.65f, 2000, false, false);
        g_UnitMeshSlots[430] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_building_66H.sme",
            0.65f, 2000, false, false);
        g_UnitMeshSlots[431] = new CMeshKeyFrame_3DS("Meshes/", "japan_expander_building_100H.sme",
            0.65f, 2000, false, false);
        break;
    case 10:
        g_PropMeshSlots[0] = new CMeshKeyFrame_3DS("Meshes/", "soviet_cy_shadow.sme", 1.2f, 2000, false, false);
        g_PropMeshSlots[1] = new CMeshKeyFrame_3DS("Meshes/", "soviet_power_plant_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[2] = new CMeshKeyFrame_3DS("Meshes/", "soviet_foundry_shadow.sme",
            1.2f, 2000, false, false);
        g_PropMeshSlots[3] = new CMeshKeyFrame_3DS("Meshes/", "soviet_barracks_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[4] = new CMeshKeyFrame_3DS("Meshes/", "soviet_war_factory_shadow.sme",
            1.2f, 2000, false, false);
        g_PropMeshSlots[5] = new CMeshKeyFrame_3DS("Meshes/", "soviet_tesla_coil_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[7] = new CMeshKeyFrame_3DS("Meshes/", "soviet_battle_lab_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[8] = new CMeshKeyFrame_3DS("Meshes/", "radar_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[10] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sentry_gun_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[13] = new CMeshKeyFrame_3DS("Meshes/", "soviet_air_field_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[14] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sputnik_building_shadow.sme",
            0.5f, 2000, false, false);
        g_PropMeshSlots[15] = new CMeshKeyFrame_3DS("Meshes/", "academy_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[16] = new CMeshKeyFrame_3DS("Meshes/", "hospital_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[17] = new CMeshKeyFrame_3DS("Meshes/", "allied_cy_shadow.sme", 1.2f, 2000, false, false);
        g_PropMeshSlots[18] = new CMeshKeyFrame_3DS("Meshes/", "allied_power_plant_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[19] = new CMeshKeyFrame_3DS("Meshes/", "allied_foundry_shadow.sme",
            1.2f, 2000, false, false);
        g_PropMeshSlots[20] = new CMeshKeyFrame_3DS("Meshes/", "allied_barracks_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[21] = new CMeshKeyFrame_3DS("Meshes/", "allied_warfactory_shadow.sme",
            0.9f, 2000, false, false);
        g_PropMeshSlots[22] = new CMeshKeyFrame_3DS("Meshes/", "allied_tower_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[24] = new CMeshKeyFrame_3DS("Meshes/", "allied_battle_lab_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[25] = new CMeshKeyFrame_3DS("Meshes/", "radar_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[27] = new CMeshKeyFrame_3DS("Meshes/", "allied_sentry_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[30] = new CMeshKeyFrame_3DS("Meshes/", "allied_airfield_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[31] = new CMeshKeyFrame_3DS("Meshes/", "allied_prospector_building_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[32] = new CMeshKeyFrame_3DS("Meshes/", "academy_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[33] = new CMeshKeyFrame_3DS("Meshes/", "hospital_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[34] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_construction_yard.sme",
            1.1f, 2000, false, false);
        g_PropMeshSlots[35] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_instant_generator.sme",
            1.2f, 2000, false, false);
        g_PropMeshSlots[36] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_refinery.sme",
            1.3f, 2000, false, false);
        g_PropMeshSlots[37] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_instant_dojo.sme",
            0.95f, 2000, false, false);
        g_PropMeshSlots[38] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_mecha_bay.sme",
            1.1f, 2000, false, false);
        g_PropMeshSlots[39] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_waveforce_tower.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[41] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_nanotech_mainframe.sme",
            1.2f, 2000, false, false);
        g_PropMeshSlots[42] = new CMeshKeyFrame_3DS("Meshes/", "radar_shadow.sme", 1.2f, 2000, false, false);
        g_PropMeshSlots[44] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_defender.sme",
            0.8f, 2000, false, false);
        g_PropMeshSlots[47] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_airfield.sme",
            1.3f, 2000, false, false);
        g_PropMeshSlots[48] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_expander_building.sme",
            0.65f, 2000, false, false);
        g_PropMeshSlots[49] = new CMeshKeyFrame_3DS("Meshes/", "academy_shadow.sme", 1.2f, 2000, false, false);
        g_PropMeshSlots[50] = new CMeshKeyFrame_3DS("Meshes/", "hospital_shadow.sme", 1.2f, 2000, false, false);
        break;
    case 11:
        g_PropMeshSlots[51] = new CMeshKeyFrame_3DS("Meshes/", "infantery_shadow.sme", 0.7f, 2000, false, false);
        g_PropMeshSlots[52] = new CMeshKeyFrame_3DS("Meshes/", "soviet_rhino_shadow.sme", 0.8f, 2000, false, false);
        g_PropMeshSlots[53] = new CMeshKeyFrame_3DS("Meshes/", "infantery_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[54] = new CMeshKeyFrame_3DS("Meshes/", "soviet_apocalipse_shadow.sme",
            0.7f, 2000, false, false);
        g_PropMeshSlots[55] = new CMeshKeyFrame_3DS("Meshes/", "infantery_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[56] = new CMeshKeyFrame_3DS("Meshes/", "infantery_shadow.sme", 1.0f, 2000, false, false);
        g_PropMeshSlots[58] = new CMeshKeyFrame_3DS("Meshes/", "soviet_bear_shadow.sme", 0.5f, 2000, false, false);
        g_PropMeshSlots[59] = 0;
        g_PropMeshSlots[75] = new CMeshKeyFrame_3DS("Meshes/", "infantery_shadow.sme", 0.7f, 2000, false, false);
        g_PropMeshSlots[66] = new CMeshKeyFrame_3DS("Meshes/", "soviet_sputnik_shadow.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[67] = new CMeshKeyFrame_3DS("Meshes/", "kirov_shadow.sme", 0.5f, 2000, false, false);
        g_PropMeshSlots[68] = new CMeshKeyFrame_3DS("Meshes/", "mig_shadow.sme", 0.7f, 2000, false, false);
        g_PropMeshSlots[71] = new CMeshKeyFrame_3DS("Meshes/", "soviet_twinblade_shadow.sme",
            0.45f, 2000, false, false);
        g_PropMeshSlots[72] = new CMeshKeyFrame_3DS("Meshes/", "soviet_apocalipse_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[57] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_infantery.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[60] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_infantery.sme",
            0.7f, 2000, false, false);
        g_PropMeshSlots[61] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_infantery.sme",
            0.7f, 2000, false, false);
        g_PropMeshSlots[62] = new CMeshKeyFrame_3DS("Meshes/", "allied_prism_shadow.sme", 0.7f, 2000, false, false);
        g_PropMeshSlots[63] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_dog.sme", 0.8f, 2000, false, false);
        g_PropMeshSlots[64] = new CMeshKeyFrame_3DS("Meshes/", "allied_paladin_shadow.sme",
            0.5f, 2000, false, false);
        g_PropMeshSlots[65] = 0;
        g_PropMeshSlots[69] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_infantery.sme",
            0.7f, 2000, false, false);
        g_PropMeshSlots[70] = new CMeshKeyFrame_3DS("Meshes/", "allied_fighter_shadow.sme",
            1.0f, 2000, false, false);
        g_PropMeshSlots[73] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_century_bomber.sme",
            0.5f, 2000, false, false);
        g_PropMeshSlots[74] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_prospector.sme",
            0.6f, 2000, false, false);
        g_PropMeshSlots[76] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_infantery.sme",
            0.7f, 2000, false, false);
        g_PropMeshSlots[77] = new CMeshKeyFrame_3DS("Meshes/", "allies_shadow_helli.sme",
            0.45f, 2000, false, false);
        g_PropMeshSlots[78] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_ground.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[79] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_flying.sme",
            0.6f, 2000, false, false);
        g_PropMeshSlots[80] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_ground.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[81] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_ground.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[82] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_ground.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[83] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_infantery_flying.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[84] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_tsunami_tank.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[85] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_waveforce.sme",
            0.75f, 2000, false, false);
        g_PropMeshSlots[86] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_expander.sme",
            0.65f, 2000, false, false);
        g_PropMeshSlots[87] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_skywing.sme",
            0.55f, 2000, false, false);
        g_PropMeshSlots[88] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_jet_tengu.sme",
            0.6f, 2000, false, false);
        g_PropMeshSlots[89] = new CMeshKeyFrame_3DS("Meshes/", "japan_shadow_chopper_vx.sme",
            0.4f, 2000, false, false);
        break;
    case 12:
        g_BuildupMeshSlots[0] = new CMeshKeyFrame_3DS("Meshes/", "s_CY_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[1] = new CMeshKeyFrame_3DS("Meshes/", "s_CY_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[2] = new CMeshKeyFrame_3DS("Meshes/", "s_CY_crane.sme", 1.0f, 8000, false, false);
        g_BuildupMeshSlots[3] = new CMeshKeyFrame_3DS("Meshes/", "s_PP_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[4] = new CMeshKeyFrame_3DS("Meshes/", "s_PP_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[6] = new CMeshKeyFrame_3DS("Meshes/", "s_FDRY_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[7] = new CMeshKeyFrame_3DS("Meshes/", "s_FDRY_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[8] = new CMeshKeyFrame_3DS("Meshes/", "s_FDRY_crane.sme", 1.0f, 8000, false, false);
        g_BuildupMeshSlots[9] = new CMeshKeyFrame_3DS("Meshes/", "s_BRK_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[10] = new CMeshKeyFrame_3DS("Meshes/", "s_BRK_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[12] = new CMeshKeyFrame_3DS("Meshes/", "s_war_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[13] = new CMeshKeyFrame_3DS("Meshes/", "s_war_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[14] = new CMeshKeyFrame_3DS("Meshes/", "s_war_crane.sme", 1.0f, 8000, false, false);
        g_BuildupMeshSlots[15] = new CMeshKeyFrame_3DS("Meshes/", "s_SGUN_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[16] = new CMeshKeyFrame_3DS("Meshes/", "s_SGUN_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[21] = new CMeshKeyFrame_3DS("Meshes/", "s_BL_fenceUP.sme", 0.95f, 1500, false, false);
        g_BuildupMeshSlots[22] = new CMeshKeyFrame_3DS("Meshes/", "s_BL_fenceDOWN.sme", 0.95f, 1500, false, false);
        g_BuildupMeshSlots[23] = new CMeshKeyFrame_3DS("Meshes/", "s_BL_crane.sme", 0.95f, 8000, false, false);
        g_BuildupMeshSlots[30] = new CMeshKeyFrame_3DS("Meshes/", "s_SGUN_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[31] = new CMeshKeyFrame_3DS("Meshes/", "s_SGUN_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[39] = new CMeshKeyFrame_3DS("Meshes/", "s_AIR_fenceUP.sme", 0.9f, 1500, false, false);
        g_BuildupMeshSlots[40] = new CMeshKeyFrame_3DS("Meshes/", "s_AIR_fenceDOWN.sme", 0.9f, 1500, false, false);
        g_BuildupMeshSlots[41] = new CMeshKeyFrame_3DS("Meshes/", "s_AIR_crane.sme", 0.9f, 8000, false, false);
        g_BuildupMeshSlots[45] = new CMeshKeyFrame_3DS("Meshes/", "a_CY_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[46] = new CMeshKeyFrame_3DS("Meshes/", "a_CY_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[48] = new CMeshKeyFrame_3DS("Meshes/", "a_PP_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[49] = new CMeshKeyFrame_3DS("Meshes/", "a_PP_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[51] = new CMeshKeyFrame_3DS("Meshes/", "a_FDRY_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[52] = new CMeshKeyFrame_3DS("Meshes/", "a_FDRY_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[54] = new CMeshKeyFrame_3DS("Meshes/", "a_BRK_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[55] = new CMeshKeyFrame_3DS("Meshes/", "a_BRK_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[57] = new CMeshKeyFrame_3DS("Meshes/", "a_war_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[58] = new CMeshKeyFrame_3DS("Meshes/", "a_war_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[60] = new CMeshKeyFrame_3DS("Meshes/", "a_SGUN_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[61] = new CMeshKeyFrame_3DS("Meshes/", "a_SGUN_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[66] = new CMeshKeyFrame_3DS("Meshes/", "a_BL_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[67] = new CMeshKeyFrame_3DS("Meshes/", "a_BL_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[75] = new CMeshKeyFrame_3DS("Meshes/", "a_SGUN_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[76] = new CMeshKeyFrame_3DS("Meshes/", "a_SGUN_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[84] = new CMeshKeyFrame_3DS("Meshes/", "a_AIR_fenceUP.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[85] = new CMeshKeyFrame_3DS("Meshes/", "a_AIR_fenceDOWN.sme", 1.0f, 1500, false, false);
        g_BuildupMeshSlots[90] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_bats_up.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[91] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_bats_down.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[92] = new CMeshKeyFrame_3DS("Meshes/", "japan_construction_yard_bats_rays.sme",
            1.2f, 150, true, false);
        g_BuildupMeshSlots[93] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_bats_up.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[94] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_bats_down.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[95] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_generator_bats_rays.sme",
            1.2f, 150, true, false);
        g_BuildupMeshSlots[96] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_bats_up.sme",
            1.3f, 1500, false, false);
        g_BuildupMeshSlots[97] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_bats_down.sme",
            1.3f, 1500, false, false);
        g_BuildupMeshSlots[98] = new CMeshKeyFrame_3DS("Meshes/", "japan_refinery_bats_rays.sme",
            1.3f, 150, true, false);
        g_BuildupMeshSlots[99] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_bats_up.sme",
            0.95f, 1500, false, false);
        g_BuildupMeshSlots[100] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_bats_down.sme",
            0.95f, 1500, false, false);
        g_BuildupMeshSlots[101] = new CMeshKeyFrame_3DS("Meshes/", "japan_instant_dojo_bats_rays.sme",
            0.95f, 150, true, false);
        g_BuildupMeshSlots[102] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_bats_up.sme",
            1.1f, 1500, false, false);
        g_BuildupMeshSlots[103] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_bats_down.sme",
            1.1f, 1500, false, false);
        g_BuildupMeshSlots[104] = new CMeshKeyFrame_3DS("Meshes/", "japan_mecha_bay_bats_rays.sme",
            1.1f, 400, true, false);
        g_BuildupMeshSlots[105] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_up.sme",
            1.0f, 1500, false, false);
        g_BuildupMeshSlots[106] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_down.sme",
            1.0f, 1500, false, false);
        g_BuildupMeshSlots[107] = new CMeshKeyFrame_3DS("Meshes/", "japan_waveforce_tower_rays.sme",
            1.0f, 150, true, false);
        g_BuildupMeshSlots[111] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_bats_up.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[112] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_bats_down.sme",
            1.2f, 1500, false, false);
        g_BuildupMeshSlots[113] = new CMeshKeyFrame_3DS("Meshes/", "japan_nanotech_mainframe_bats_rays.sme",
            1.2f, 150, true, false);
        g_BuildupMeshSlots[120] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_up.sme",
            0.8f, 1500, false, false);
        g_BuildupMeshSlots[121] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_down.sme",
            0.8f, 1500, false, false);
        g_BuildupMeshSlots[122] = new CMeshKeyFrame_3DS("Meshes/", "japan_defender_rays.sme",
            0.8f, 150, true, false);
        g_BuildupMeshSlots[129] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_bats_up.sme",
            1.3f, 1500, false, false);
        g_BuildupMeshSlots[130] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_bats_down.sme",
            1.3f, 1500, false, false);
        g_BuildupMeshSlots[131] = new CMeshKeyFrame_3DS("Meshes/", "japan_airfield_bats_rays.sme",
            1.3f, 150, true, false);
        break;
    case 13:
        g_UnitMeshSlots[24] = new CMeshKeyFrame("Meshes/", "tank_shell.mesh", 0.5f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[43] = new CMeshKeyFrame_3DS("Meshes/", "special_transporter_idle.sme",
            9.6f, 2150, false, false);
        g_UnitMeshSlots[44] = new CMeshKeyFrame_3DS("Meshes/", "special_transporter_move.sme",
            9.6f, 2150, false, false);
        g_UnitMeshSlots[87] = new CMeshKeyFrame_3DS("Meshes/", "soviet_radar_base.sme", 1.0f, 2000, false, false);
        g_UnitMeshSlots[88] = new CMeshKeyFrame_3DS("Meshes/", "soviet_radar_antena_active.sme",
            1.0f, 5000, false, false);
        g_UnitMeshSlots[250] = new CMeshKeyFrame_3DS("Meshes/", "special_hospital.sme", 1.0f, 5000, false, false);
        g_UnitMeshSlots[251] = new CMeshKeyFrame_3DS("Meshes/", "special_academy.sme", 1.0f, 5000, false, false);
        g_UnitMeshSlots[328] = new CMeshKeyFrame_3DS("Meshes/", "bullet_century_bomber.sme",
            0.5f, 2000, false, false);
        g_UnitMeshSlots[329] = new CMeshKeyFrame_3DS("Meshes/", "bullet_kirov.sme", 0.5f, 2000, false, false);
        g_UnitMeshSlots[435] = new CMeshKeyFrame("Meshes/", "tank_shell.mesh", 2.0f, 2000, 0, true, 0, false);
        g_UnitMeshSlots[438] = new CMeshKeyFrame_3DS("Meshes/", "tsunami_shell.sme", 5.0f, 2000, false, false);
        break;
    }
}

// the model of one kind of prop
void Level_LoadStatic(s32 type)
{
    float scale;
    switch (type) {
    case 0:
        g_BuildingMeshSlots[0] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_3_6_bridge.sme",
            1.0f, 700, false, false);
        break;
    case 1:
        g_BuildingMeshSlots[1] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_3_8_bridge.sme",
            0.9f, 700, false, false);
        break;
    case 2:
        g_BuildingMeshSlots[2] = new CMeshKeyFrame("Meshes/", "prop_winter_barrel_A.mesh",
            0.6f, 700, 0, true, 0, false);
        break;
    case 3:
        g_BuildingMeshSlots[3] = new CMeshKeyFrame("Meshes/", "prop_winter_barrel_B.mesh",
            0.6f, 700, 0, true, 0, false);
        break;
    case 4:
        g_BuildingMeshSlots[4] = new CMeshKeyFrame("Meshes/", "prop_winter_barrel_C.mesh",
            0.6f, 700, 0, true, 0, false);
        break;
    case 5:
        g_BuildingMeshSlots[5] = new CMeshKeyFrame("Meshes/", "prop_winter_barrel_D.mesh",
            0.6f, 700, 0, true, 0, false);
        break;
    case 6:
        g_BuildingMeshSlots[6] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_cabin_01.sme",
            1.0f, 2000, false, false);
        break;
    case 7:
        g_BuildingMeshSlots[7] = new CMeshKeyFrame("Meshes/", "prop_winter_dead_tree_A.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 8:
        g_BuildingMeshSlots[8] = new CMeshKeyFrame("Meshes/", "prop_winter_dead_tree_B.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 9:
        g_BuildingMeshSlots[9] = new CMeshKeyFrame("Meshes/", "prop_winter_dead_tree_C.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 10:
        g_BuildingMeshSlots[10] = new CMeshKeyFrame("Meshes/", "prop_winter_pine_tree_A.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 11:
        g_BuildingMeshSlots[11] = new CMeshKeyFrame("Meshes/", "prop_winter_pine_tree_B.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 12:
        g_BuildingMeshSlots[12] = new CMeshKeyFrame("Meshes/", "prop_winter_pine_tree_C.mesh",
            0.7f, 700, 0, true, 0, false);
        break;
    case 13:
        g_BuildingMeshSlots[13] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black0.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 14:
        g_BuildingMeshSlots[14] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black1.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 15:
        g_BuildingMeshSlots[15] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black2.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 16:
        g_BuildingMeshSlots[16] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black3.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 17:
        g_BuildingMeshSlots[17] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black4.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 18:
        g_BuildingMeshSlots[18] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black5.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 19:
        g_BuildingMeshSlots[19] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_black6.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 20:
        g_BuildingMeshSlots[20] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey0.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 21:
        g_BuildingMeshSlots[21] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey1.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 22:
        g_BuildingMeshSlots[22] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey2.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 23:
        g_BuildingMeshSlots[23] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey3.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 24:
        g_BuildingMeshSlots[24] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey4.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 25:
        g_BuildingMeshSlots[25] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey5.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 26:
        g_BuildingMeshSlots[26] = new CMeshKeyFrame("Meshes/", "prop_winter_rocks_grey6.mesh",
            0.8f, 700, 0, true, 0, false);
        break;
    case 27:
        g_BuildingMeshSlots[27] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_corner_BACK_LEFT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 28:
        g_BuildingMeshSlots[28] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_corner_BACK_RIGHT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 29:
        g_BuildingMeshSlots[29] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_corner_FRONT_RIGHT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 30:
        g_BuildingMeshSlots[30] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_corner_FRONT_LEFT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 31:
        g_BuildingMeshSlots[31] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_CURVED_BACK.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 32:
        g_BuildingMeshSlots[32] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_CURVED_FRONT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 33:
        g_BuildingMeshSlots[33] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_CURVED_LEFT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 34:
        g_BuildingMeshSlots[34] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_CURVED_RIGHT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 35:
        g_BuildingMeshSlots[35] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_FRONT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 36:
        g_BuildingMeshSlots[36] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SEMICIRCLE_BACK.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 37:
        g_BuildingMeshSlots[37] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SEMICIRCLE_FRONT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 38:
        g_BuildingMeshSlots[38] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SEMICIRCLE_LEFT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 39:
        g_BuildingMeshSlots[39] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SEMICIRCLE_RIGHT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 40:
        g_BuildingMeshSlots[40] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SHORT_FRONT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 41:
        g_BuildingMeshSlots[41] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SHORT_SIDE.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 42:
        g_BuildingMeshSlots[42] = new CMeshKeyFrame("Meshes/", "prop_winter_sandbags_SIDE.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 43:
        g_BuildingMeshSlots[43] = new CMeshKeyFrame("Meshes/", "prop_winter_snowman.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 44:
        g_BuildingMeshSlots[44] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_CORNER_BL.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 45:
        g_BuildingMeshSlots[45] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_wire_fence_CORNER_BR.sme",
            1.0f, 700, false, false);
        break;
    case 46:
        g_BuildingMeshSlots[46] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_CORNER_FL.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 47:
        g_BuildingMeshSlots[47] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_CORNER_FR.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 48:
        g_BuildingMeshSlots[48] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_FRONT.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 49:
        g_BuildingMeshSlots[49] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_FRONT_DOOR.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 50:
        g_BuildingMeshSlots[50] = new CMeshKeyFrame("Meshes/", "prop_winter_wire_fence_SIDE.mesh",
            1.0f, 700, 0, true, 0, false);
        break;
    case 51:
        g_BuildingMeshSlots[51] = new CMeshKeyFrame("Meshes/", "prop_winter_wood_crate_A.mesh",
            0.9f, 700, 0, true, 0, false);
        break;
    case 52:
        g_BuildingMeshSlots[52] = new CMeshKeyFrame("Meshes/", "prop_winter_wood_crate_B.mesh",
            0.9f, 700, 0, true, 0, false);
        break;
    case 53:
        g_BuildingMeshSlots[53] = new CMeshKeyFrame("Meshes/", "prop_winter_wood_crate_C.mesh",
            0.9f, 700, 0, true, 0, false);
        break;
    case 54:
        g_BuildingMeshSlots[54] = new CMeshKeyFrame("Meshes/", "conifer_tree.mesh", 5.0f, 700, 0, true, 0, false);
        break;
    case 56:
        g_BuildingMeshSlots[56] = new CMeshKeyFrame_3DS("Meshes/", "prop_mineral_rocks.sme",
            0.9f, 700, false, false);
        break;
    case 57:
        g_BuildingMeshSlots[57] = new CMeshKeyFrame_3DS("Meshes/", "prop_huge_bridge_colapse56.sme",
            1.0f, 2000, false, false);
        break;
    case 58:
        g_BuildingMeshSlots[58] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_block_A_straight_01.sme",
            1.1f, 2000, false, false);
        break;
    case 59:
        g_BuildingMeshSlots[59] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_block_A_straight_02.sme",
            1.1f, 2000, false, false);
        break;
    case 60:
        g_BuildingMeshSlots[60] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_block_A_straight_03.sme",
            1.1f, 2000, false, false);
        break;
    case 61:
        g_BuildingMeshSlots[61] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_B_straight_01.sme",
            1.2f, 2000, false, false);
        break;
    case 62:
        g_BuildingMeshSlots[62] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_B_straight_02.sme",
            1.2f, 2000, false, false);
        break;
    case 63:
        g_BuildingMeshSlots[63] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_B_straight_03.sme",
            1.2f, 2000, false, false);
        break;
    case 64:
        g_BuildingMeshSlots[64] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_C_straight_01.sme",
            1.2f, 2000, false, false);
        break;
    case 65:
        g_BuildingMeshSlots[65] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_C_straight_02.sme",
            1.2f, 2000, false, false);
        break;
    case 66:
        g_BuildingMeshSlots[66] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_blocks_C_straight_03.sme",
            1.2f, 2000, false, false);
        break;
    case 67:
        g_BuildingMeshSlots[67] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_cabin_01.sme",
            1.0f, 2000, false, false);
        break;
    case 68:
        g_BuildingMeshSlots[68] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_cabin_02.sme",
            1.0f, 2000, false, false);
        break;
    case 69:
        g_BuildingMeshSlots[69] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_cabin_03.sme",
            1.0f, 2000, false, false);
        break;
    case 70:
        g_BuildingMeshSlots[70] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_gater_01.sme",
            1.0f, 2000, false, false);
        break;
    case 71:
        g_BuildingMeshSlots[71] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_gater_02.sme",
            1.0f, 2000, false, false);
        break;
    case 72:
        g_BuildingMeshSlots[72] = new CMeshKeyFrame_3DS("Meshes/", "special_bridge_controller_barrier.sme",
            1.0f, 2000, false, false);
        break;
    case 73:
        g_BuildingMeshSlots[73] = new CMeshKeyFrame_3DS("Meshes/", "special_bridge_controller_base.sme",
            1.0f, 2000, false, false);
        break;
    case 74:
        g_BuildingMeshSlots[74] = new CMeshKeyFrame_3DS("Meshes/", "prop_tree_green.sme", 1.2f, 500, false, false);
        break;
    case 75:
        g_BuildingMeshSlots[75] = new CMeshKeyFrame_3DS("Meshes/", "prop_tree_red.sme", 1.2f, 500, false, false);
        break;
    case 76:
        g_BuildingMeshSlots[76] = new CMeshKeyFrame_3DS("Meshes/", "prop_tree_yellow.sme", 1.2f, 500, false, false);
        break;
    case 77:
        g_BuildingMeshSlots[77] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_dead_tree_A.sme",
            1.0f, 500, false, false);
        break;
    case 78:
        g_BuildingMeshSlots[78] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_dead_tree_B.sme",
            1.0f, 500, false, false);
        break;
    case 79:
        g_BuildingMeshSlots[79] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_dead_tree_C.sme",
            1.0f, 500, false, false);
        break;
    case 80:
        g_BuildingMeshSlots[80] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_pine_tree_A.sme",
            0.75f, 500, false, false);
        break;
    case 81:
        g_BuildingMeshSlots[81] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_pine_tree_B.sme",
            1.0f, 500, false, false);
        break;
    case 82:
        g_BuildingMeshSlots[82] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_pine_tree_C.sme",
            1.0f, 500, false, false);
        break;
    case 83:
        g_BuildingMeshSlots[83] = new CMeshKeyFrame_3DS("Meshes/", "prop_pine_frozen_00.sme",
            0.85f, 500, false, false);
        break;
    case 84:
        g_BuildingMeshSlots[84] = new CMeshKeyFrame_3DS("Meshes/", "prop_pine_frozen_01.sme",
            0.75f, 500, false, false);
        break;
    case 85:
        g_BuildingMeshSlots[85] = new CMeshKeyFrame_3DS("Meshes/", "prop_pine_frozen_02.sme",
            1.0f, 500, false, false);
        break;
    case 86:
        g_BuildingMeshSlots[86] = new CMeshKeyFrame_3DS("Meshes/", "prop_large_truck.sme", 1.0f, 500, false, false);
        break;
    case 87:
        g_BuildingMeshSlots[87] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_3_6_bridge_collapsing.sme",
            10.0f, 700, false, false);
        break;
    case 88:
        g_BuildingMeshSlots[88] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_3_7_bridge_static.sme",
            1.0f, 700, false, false);
        break;
    case 89:
        g_BuildingMeshSlots[89] = new CMeshKeyFrame_3DS("Meshes/", "prop_winter_3_9_bridge_static.sme",
            1.0f, 700, false, false);
        break;
    case 90:
        g_BuildingMeshSlots[90] = new CMeshKeyFrame_3DS("Meshes/", "water.sme", 1.0f, 4000, false, false);
        break;
    case 91:
        g_BuildingMeshSlots[91] = new CMeshKeyFrame_3DS("Meshes/", "prop_palmtree_1.sme", 1.0f, 4000, false, true);
        break;
    case 92:
        g_BuildingMeshSlots[92] = new CMeshKeyFrame_3DS("Meshes/", "prop_palmtree_2.sme", 1.0f, 4000, false, true);
        break;
    case 93:
        g_BuildingMeshSlots[93] = new CMeshKeyFrame_3DS("Meshes/", "prop_palmtree_3.sme", 1.0f, 4000, false, true);
        break;
    case 94:
        g_BuildingMeshSlots[94] = new CMeshKeyFrame_3DS("Meshes/", "prop_palmtree_dead_a.sme",
            1.0f, 4000, false, true);
        break;
    case 95:
        g_BuildingMeshSlots[95] = new CMeshKeyFrame_3DS("Meshes/", "prop_palmtree_dead_b.sme",
            1.0f, 4000, false, true);
        break;
    case 96:
        g_BuildingMeshSlots[96] = new CMeshKeyFrame_3DS("Meshes/", "prop_bush_1.sme", 1.0f, 4000, false, true);
        break;
    case 97:
        g_BuildingMeshSlots[97] = new CMeshKeyFrame_3DS("Meshes/", "prop_bush_2.sme", 1.0f, 4000, false, true);
        break;
    case 98:
        g_BuildingMeshSlots[98] = new CMeshKeyFrame_3DS("Meshes/", "prop_aircraft.sme", 1.0f, 4000, false, false);
        break;
    case 99:
        g_BuildingMeshSlots[99] = new CMeshKeyFrame_3DS("Meshes/", "prop_sezlong.sme", 1.0f, 4000, false, true);
        break;
    case 118:
        g_BuildingMeshSlots[118] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock1.sme", 1.0f, 4000, false, false);
        break;
    case 119:
        g_BuildingMeshSlots[119] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock2.sme", 1.0f, 4000, false, false);
        break;
    case 120:
        g_BuildingMeshSlots[120] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock3.sme", 1.0f, 4000, false, false);
        break;
    case 121:
        g_BuildingMeshSlots[121] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock4.sme", 1.0f, 4000, false, false);
        break;
    case 122:
        g_BuildingMeshSlots[122] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock5.sme", 1.0f, 4000, false, false);
        break;
    case 123:
        g_BuildingMeshSlots[123] = new CMeshKeyFrame_3DS("Meshes/", "prop_rock6.sme", 1.0f, 4000, false, false);
        break;
    case 124:
        g_BuildingMeshSlots[124] = new CMeshKeyFrame_3DS("Meshes/", "prop_umbrella1.sme", 1.0f, 4000, false, true);
        break;
    case 125:
        g_BuildingMeshSlots[125] = new CMeshKeyFrame_3DS("Meshes/", "prop_umbrella2.sme", 1.0f, 4000, false, true);
        break;
    case 126:
        g_BuildingMeshSlots[126] = new CMeshKeyFrame_3DS("Meshes/", "prop_umbrella3.sme", 1.0f, 4000, false, true);
        break;
    case 127:
        g_BuildingMeshSlots[127] = new CMeshKeyFrame_3DS("Meshes/", "prop_umbrella4.sme", 1.0f, 4000, false, true);
        break;
    case 128:
        g_BuildingMeshSlots[128] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_hut1.sme",
            1.0f, 500, false, false);
        break;
    case 129:
        g_BuildingMeshSlots[129] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_hut2.sme",
            1.0f, 500, false, false);
        break;
    case 130:
        g_BuildingMeshSlots[130] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_hut3.sme",
            1.2f, 500, false, false);
        break;
    case 131:
        g_BuildingMeshSlots[131] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_hut4.sme",
            1.0f, 500, false, false);
        break;
    case 132:
        g_BuildingMeshSlots[132] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_hut5.sme",
            1.0f, 500, false, false);
        break;
    case 133:
        g_BuildingMeshSlots[133] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_soviet_flag.sme",
            10.0f, 500, false, false);
        break;
    case 134:
        g_BuildingMeshSlots[134] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_A_red.sme",
            1.0f, 500, false, false);
        break;
    case 135:
        g_BuildingMeshSlots[135] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_B_red.sme",
            1.0f, 500, false, false);
        break;
    case 136:
        g_BuildingMeshSlots[136] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_C_red.sme",
            1.0f, 500, false, false);
        break;
    case 137:
        g_BuildingMeshSlots[137] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab1_red.sme",
            1.0f, 500, false, false);
        break;
    case 138:
        g_BuildingMeshSlots[138] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab2_red.sme",
            1.0f, 500, false, false);
        break;
    case 139:
        g_BuildingMeshSlots[139] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab3_red.sme",
            1.0f, 500, false, false);
        break;
    case 140:
        g_BuildingMeshSlots[140] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater1_red.sme",
            1.0f, 500, false, false);
        break;
    case 141:
        g_BuildingMeshSlots[141] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater2_red.sme",
            1.0f, 500, false, false);
        break;
    case 142:
        g_BuildingMeshSlots[142] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu1_red.sme",
            1.0f, 500, false, false);
        break;
    case 143:
        g_BuildingMeshSlots[143] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu2_red.sme",
            1.0f, 500, false, false);
        break;
    case 144:
        g_BuildingMeshSlots[144] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu3_red.sme",
            1.0f, 500, false, false);
        break;
    case 145:
        g_BuildingMeshSlots[145] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu4_red.sme",
            1.0f, 500, false, false);
        break;
    case 146:
        g_BuildingMeshSlots[146] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu5_red.sme",
            1.0f, 500, false, false);
        break;
    case 147:
        g_BuildingMeshSlots[147] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_allied_flag.sme",
            10.0f, 500, false, false);
        break;
    case 148:
        g_BuildingMeshSlots[148] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_A_blue.sme",
            1.0f, 500, false, false);
        break;
    case 149:
        g_BuildingMeshSlots[149] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_B_blue.sme",
            1.0f, 500, false, false);
        break;
    case 150:
        g_BuildingMeshSlots[150] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_C_blue.sme",
            1.0f, 500, false, false);
        break;
    case 151:
        g_BuildingMeshSlots[151] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab1_blue.sme",
            1.0f, 500, false, false);
        break;
    case 152:
        g_BuildingMeshSlots[152] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab2_blue.sme",
            1.0f, 500, false, false);
        break;
    case 153:
        g_BuildingMeshSlots[153] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab3_blue.sme",
            1.0f, 500, false, false);
        break;
    case 154:
        g_BuildingMeshSlots[154] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater1_blue.sme",
            1.0f, 500, false, false);
        break;
    case 155:
        g_BuildingMeshSlots[155] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater2_blue.sme",
            1.0f, 500, false, false);
        break;
    case 156:
        g_BuildingMeshSlots[156] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu1_blue.sme",
            1.0f, 500, false, false);
        break;
    case 157:
        g_BuildingMeshSlots[157] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu2_blue.sme",
            1.0f, 500, false, false);
        break;
    case 158:
        g_BuildingMeshSlots[158] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu3_blue.sme",
            1.0f, 500, false, false);
        break;
    case 159:
        g_BuildingMeshSlots[159] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu4_blue.sme",
            1.0f, 500, false, false);
        break;
    case 160:
        g_BuildingMeshSlots[160] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu5_blue.sme",
            1.0f, 500, false, false);
        break;
    case 161:
        g_BuildingMeshSlots[161] = new CMeshKeyFrame_3DS("Meshes/", "garissonable_jap_flag.sme",
            10.0f, 500, false, false);
        break;
    case 162:
        g_BuildingMeshSlots[162] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_A_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 163:
        g_BuildingMeshSlots[163] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_B_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 164:
        g_BuildingMeshSlots[164] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_C_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 165:
        g_BuildingMeshSlots[165] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab1_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 166:
        g_BuildingMeshSlots[166] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab2_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 167:
        g_BuildingMeshSlots[167] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_cab3_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 168:
        g_BuildingMeshSlots[168] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater1_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 169:
        g_BuildingMeshSlots[169] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_gater2_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 170:
        g_BuildingMeshSlots[170] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu1_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 171:
        g_BuildingMeshSlots[171] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu2_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 172:
        g_BuildingMeshSlots[172] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu3_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 173:
        g_BuildingMeshSlots[173] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu4_yellow.sme",
            1.0f, 500, false, false);
        break;
    case 174:
        g_BuildingMeshSlots[174] = new CMeshKeyFrame_3DS("Meshes/", "garrisonable_barricade_hu5_yellow.sme",
            1.0f, 500, false, false);
        break;
    }
}

void Level_UnLoadTexture(const char *name)
{
    PTextureManager *textures = ((SceneTextures *)CSceneManager::GetInstance())->textures;
    if (g_TextureCache) {
        cHNod *entry = g_TextureCache->Get(name);
        if (entry) {
            textures->FreeTexture(entry->value);
            g_TextureCache->Delete(entry);
        }
    }
}

// the two sides' team colours
void Level_UnLoadLevelTextures()
{
    const s32 *colours = g_TeamColourTable[g_PlayerFaction][g_AiFaction];
    s32 a = colours[0], b = colours[1], c = colours[2];
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][a]);
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][b]);
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][c]);
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][a]);
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][b]);
    Level_UnLoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][c]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[g_PlayerFaction][a]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[g_PlayerFaction][c]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[g_AiFaction][b]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[g_AiFaction][c]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[1][1]);
    Level_UnLoadTexture(g_TeamTextureNamesUnits[1][3]);
    for (s32 i = 0; i < 3; i++)
        for (s32 j = 0; j < 4; j++) {
            g_BuildingTeamTextures[i][j] = -1;
            g_SmeTeamTextureTableA[i][j] = -1;
        }
    Level_UnLoadTexture("Meshes/allies_shadows_256.pvr");
    Level_UnLoadTexture("Meshes/conifer_tree.pvr");
    Level_UnLoadTexture("Meshes/generic_props_alpha.pvr");
    Level_UnLoadTexture("Meshes/raza.pvr");
    Level_UnLoadTexture("Meshes/razaAttack.pvr");
    Level_UnLoadTexture("Meshes/razaSight.pvr");
    Level_UnLoadTexture("Meshes/risingsun_shadows.pvr");
    Level_UnLoadTexture("Meshes/soviet_building_crane.pvr");
    Level_UnLoadTexture("Meshes/soviet_shadow_256.pvr");
    Level_UnLoadTexture("Meshes/special_buildings_shadows.pvr");
    Level_UnLoadTexture("Meshes/special_vehicle_transportor.pvr");
    Level_UnLoadTexture("Meshes/water.pvr");
}

void FreeLevelTextures()
{
    Level_UnLoadTexture("Meshes/winter_props.png");
    Level_UnLoadTexture("Meshes/winter_props_alpha.png");
    Level_UnLoadTexture("Meshes/summer_props.png");
    Level_UnLoadTexture("Meshes/summer_props_alpha.png");
    Level_UnLoadTexture("Meshes/special_buildings_WINTER.png");
    Level_UnLoadTexture("Meshes/special_buildings_SUMMER.png");
    Level_UnLoadTexture("Meshes/garissonable_buildings_A_WINTER.png");
    Level_UnLoadTexture("Meshes/garissonable_buildings_A_SUMMER.png");
    Level_UnLoadTexture("Meshes/units_effects.png");
    g_EffectsTexture = -1;
    Level_UnLoadTexture("Meshes/risingsun_units_effects.png");
    g_RisingSunEffectsTexture = -1;
}

void FreeLevelAssets()
{
    FreeLevelTextures();
    for (s32 i = 0; i < 450; i++)
        if (g_UnitMeshSlots[i]) {
            g_UnitMeshSlots[i]->Delete();
            g_UnitMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 256; i++)
        if (g_BuildingMeshSlots[i]) {
            g_BuildingMeshSlots[i]->Delete();
            g_BuildingMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 128; i++)
        if (g_PropMeshSlots[i]) {
            g_PropMeshSlots[i]->Delete();
            g_PropMeshSlots[i] = 0;
        }
    for (s32 i = 0; i < 135; i++)
        if (g_BuildupMeshSlots[i]) {
            g_BuildupMeshSlots[i]->Delete();
            g_BuildupMeshSlots[i] = 0;
        }
    if (g_TextureCache) {
        delete g_TextureCache;
        g_TextureCache = 0;
    }
    for (s32 i = 0; i < 146; i++)
        if (g_SoundHandles[i]) {
            g_SoundHandles[i]->Delete();
            g_SoundHandles[i] = 0;
        }
}

void ResetLevelEntities()
{
    for (s32 i = 0; i < POOL_BUILDINGS; i++)
        if (g_EntitySlotInUse[i] == 1) {
            g_EntitySlotInUse[i] = 0;
            g_EntityPool[i]->Reset();
        }
    for (s32 i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++)
        if (g_EntitySlotInUse[i] == 1) {
            g_EntitySlotInUse[i] = 0;
            g_EntityPool[i]->Reset();
        }
    for (s32 i = POOL_PROJECTILES; i < POOL_SIZE; i++) {
        g_EntitySlotInUse[i] = 0;
        g_EntityPool[i]->Release();
    }
}

// Everything a level counts starts at zero. The money and the unit and building limits come from the level's own
// description; on the eight skirmish maps and in downloaded maps the player's money is the menu's setting, and on
// hard the computer gets 50,000 more.
void Level_LoadLevel(bool from_save)
{
    Pathfinder_Init();
    g_GameClock = 0;
    g_FrameCounter = 0;
    g_DebugDtMs = 0;
    Level_ClearOffTimes();
    ResetMissionStats();
    g_ActiveSquad = 0;
    _PMemSet(g_EntityCountTable, 0, 3 * 5012 * sizeof(s32));
    SquadCounters_Reset();
    g_PlayerEconomy = 0;
    g_PlayerPowerUsed = 0;
    g_AiPowerOutput = 0;
    g_AiPowerUsed = 0;
    g_PlayerUnitCount = 0;
    g_PlayerBuildCount = 0;
    g_AiUnitCount = 0;
    g_AiBuildCount = 0;
    g_PlayerMoney = g_CurrentLevelInfo->player_money;
    g_AiMoney = g_CurrentLevelInfo->ai_money;
    if ((g_LevelIndex >= 1 && g_LevelIndex <= 8) || (g_LevelIndex == 24 && g_DownloadedMapId >= 3000)) {
        g_PlayerMoney = g_MenuManager->GetVar(10);
        if (g_RedAlert3->online != 1 && g_Difficulty == 2)
            g_AiMoney += 50000;
    }
    g_PlayerUnitCap = g_CurrentLevelInfo->player_unit_cap;
    g_AiUnitCap = g_CurrentLevelInfo->ai_unit_cap;
    g_PlayerBuildCap = g_CurrentLevelInfo->player_build_cap;
    g_AiBuildCap = g_CurrentLevelInfo->ai_build_cap;
    ResetLevelEntities();
    ResetScriptRunners();
    Script_LoadScripts();
    ResetWaypoints();
    UtilEntity_Triggers_Clean();
    UtilEntity_Objectives_Clean();
    LoadEntitiesFile();
    if (g_SkirmishByte) {
        for (s32 i = 0; i < POOL_PROJECTILES - POOL_BUILDINGS; i++) {
            if (g_EntitySlotInUse[POOL_BUILDINGS + i] == 1) {
                CEntity *entity = g_EntityPool[POOL_BUILDINGS + i];
                if (entity->owner == 0)
                    entity->faction = g_PlayerFaction;
                else if (entity->owner == 1)
                    entity->faction = g_AiFaction;
            }
        }
    }
    LoadVoiceFolders(g_PlayerFaction, SDKUtils_getCurrentLanguage());
    StartScript(g_CurrentLevelInfo->script, 0, 0, 0, 0);
    g_RedAlert3->GetOpponent()->ai_script_slot = StartAiScript(g_CurrentLevelInfo->ai_script, 0, 0, 0, 0);
    g_RedAlert3->GetOpponent()->ai_script_on = true;
    __PDebug("Scripts Initialized\n");
    if (!from_save) {
        for (s32 i = 0; i < POOL_SIZE; i++)
            if (g_EntitySlotInUse[i] == 1) {
                g_EntityPool[i]->Init();
                g_EntityPool[i]->Init2(false);
                if (g_EntityPool[i]->kind == 6) {
                    g_EntityPool[i]->BuildComplete(true);
                    ((CBuilding *)g_EntityPool[i])->UpdateCaptureFlag();
                }
            }
    }
    __PDebug("Entityes ok\n");
    ParticleManager_DeleteAllEffects(g_ParticleEngine);
    Stub_66f34(g_ParticleEngine);
}

void Level_InitLevel()
{
    g_CinematicSkipFast = false;
    ResetProductionSlots();
    g_CurrentLevelInfo = new CLevelInfo;
    LevelStore_Create();
}

// one fixed object for every slot; the ranges are the limits: 128 units, 128 buildings, 60 garrisons and bases
void Level_InitEntities()
{
    s32 i;
    for (i = POOL_UNITS; i < POOL_BUILDINGS; i++) {
        g_EntityPool[i] = new CUnit(0, i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_BUILDINGS; i < POOL_PROJECTILES; i++) {
        g_EntityPool[i] = new CBuilding(i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_PROJECTILES; i < POOL_DECORATORS; i++) {
        g_EntityPool[i] = new CEntity(0, i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_DECORATORS; i < POOL_GARRISONS; i++) {
        g_EntityPool[i] = new CDecorator(i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_GARRISONS; i < POOL_BRIDGES; i++) {
        g_EntityPool[i] = new CGarrison(i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_BRIDGES; i < POOL_CONTROL_BRIDGES; i++) {
        g_EntityPool[i] = new CBridge(i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_CONTROL_BRIDGES; i < POOL_EXPANSION_POINTS; i++) {
        CControlBridge *entity = new CControlBridge(i);
        g_EntityPool[i] = entity;
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_EXPANSION_POINTS; i < POOL_SUPER_WEAPONS; i++) {
        g_EntityPool[i] = new CExpansionPoint(i);
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_SUPER_WEAPONS; i < POOL_ANIM_DECORATORS; i++) {
        CSWeapon *entity = new CSWeapon(i);
        g_EntityPool[i] = entity;
        g_EntitySlotInUse[i] = 0;
    }
    for (i = POOL_ANIM_DECORATORS; i < POOL_SIZE; i++) {
        g_EntityPool[i] = new CAnimDecorator(i);
        g_EntitySlotInUse[i] = 0;
    }
}

void DestroyEntityPool()
{
    for (s32 i = 0; i < POOL_SIZE; i++) {
        if (g_EntitySlotInUse[i] == 1)
            g_EntityPool[i]->Destructor();
        if (g_EntityPool[i]) {
            delete g_EntityPool[i];
            g_EntityPool[i] = 0;
        }
        g_EntitySlotInUse[i] = 0;
    }
    delete[] g_BuildingAnimsAllied;
    g_BuildingAnimsAllied = 0;
    delete[] g_BuildingAnimsSoviet;
    g_BuildingAnimsSoviet = 0;
    delete[] g_BuildingAnimsJapan;
    g_BuildingAnimsJapan = 0;
    delete[] g_UnitAnimStats;
    g_UnitAnimStats = 0;
    delete[] g_AnimTable;
    g_AnimTable = 0;
    delete[] g_BulletStats;
    g_BulletStats = 0;
    Script_Scripts_Release();
    Pathfinder_Shutdown();
    if (g_CurrentLevelInfo) {
        g_CurrentLevelInfo->Delete();
        g_CurrentLevelInfo = 0;
    }
    LevelStore_Release();
    Sound_UnloadAll();
}

// everything on the ground within the radius, whoever's it is; some bullet (18) spares aircraft and some entities
// IsAirUnit (virtual function 67) gives a number here, not a bool: it is compared with 1.
static inline s32 AircraftNumber(CEntity *e)
{
    typedef s32 (*Test)(CEntity *);
    return (*(Test **)e)[67](e);
}

void SplashDamage(PVector3 at, s32 radius, s32 damage, s32 bullet, s32 attacker, s32 kind)
{
    s64 reach = FixMul(IntToFix(radius), IntToFix(radius));
    for (s32 i = 0; i < POOL_SIZE; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CEntity *e = g_EntityPool[i];
        if (!(e->kind == 5 || e->kind == 6 || e->kind == 0 || e->kind == 2))
            continue;
        if (DistanceSq(e->position, at) >= reach)
            continue;
        if (kind == 18 && e->flags & 0x2000)
            continue;
        if (AircraftNumber(e) == 1 && kind == 18)
            continue;
        e->TakeDamage(damage, bullet, attacker, 0);
    }
}

// the mean position of one of the computer's groups, or with -1 of its selected units; (-1, -1) when there is none
void GetAiGroupCentre(s32 group, s32 owner)
{
    g_AiCentreX = -1;
    g_AiCentreZ = -1;
    s32 x = 0, z = 0, i = 0, count = 0;
    for (; i < POOL_BUILDINGS; i++)
        if (g_EntitySlotInUse[i] == 1) {
            CUnit *unit = (CUnit *)g_EntityPool[i];
            if (unit->GetAllegiance() == owner && unit->hp > 0) {
                if ((group == -1 && unit->IsSelected()) || (group != -1 && unit->GetGroup() == group)) {
                    count++;
                    x += unit->position.x;
                    z += unit->position.z;
                }
            }
        }
    if (count > 0) {
        g_AiCentreX = x / count;
        g_AiCentreZ = z / count;
    }
}

void Squad_RemoveUnit(CUnit *unit)
{
    if (unit->GetAllegiance() == 0) {
        s8 old = unit->GetGroup();
        if (unit->GetGroup() == g_ActiveSquad)
            unit->SetSelected(false);
        s8 group = unit->GetGroup();
        unit->group = 0;
        Selection_GetGroupCounts(old);
        unit->group = group;
    }
}

void Level_DropSWeapon(s32 owner, s32 type, s32 x, s32 z, s32 layer, bool remote)
{
    CEntity *weapon = Level_SpawnEntity(14, true);
    if (weapon) {
        ((CSWeapon *)weapon)->weapon = type;
        weapon->SetPosition(x, 0, z);
        weapon->Init();
        weapon->Init2(false);
        weapon->SetLevelY(layer);
        weapon->owner = owner;
    }
    if (!remote && g_RedAlert3->online == 1)
        g_RedAlert3->GetOpponent()->WriteDropSuperWeapon(NetPacker_EncapsulatePacketDropSuperweapon(type, x, z, layer));
}

// "random" (3) becomes a real faction; Japan is among them only with the expansion, the opponent's in a network game
void ResolveRandomFaction()
{
    if (!g_SkirmishByte)
        return;
    if (g_PlayerFaction == 3) {
        if (g_ExpansionOwned) {
            g_PlayerFaction = Utils_Random(2) % 3;
            g_MenuManager->SetParam(11, g_PlayerFaction);
        } else {
            g_PlayerFaction = Utils_Random(1) % 2;
            g_MenuManager->SetParam(11, g_PlayerFaction);
        }
    }
    if (g_AiFaction == 3) {
        s32 expansion = g_ExpansionOwned;
        if (g_RedAlert3->online == 1)
            expansion = ((u8 *)g_RedAlert3->GetOpponent()->GetConnection())[0x27];
        if (expansion) {
            g_AiFaction = Utils_Random(2) % 3;
            g_MenuManager->SetParam(12, g_AiFaction);
        } else {
            g_AiFaction = Utils_Random(1) % 2;
            g_MenuManager->SetParam(12, g_AiFaction);
        }
    }
}

void Level_LoadTexture(const char *name, s32 *texture)
{
    TextureLoader *textures = (TextureLoader *)((SceneTextures *)CSceneManager::GetInstance())->textures;
    if (!g_TextureCache)
        g_TextureCache = new cStrHash(16);
    cHNod *node = g_TextureCache->Get(name);
    if (!node) {
        *texture = textures->AddTexture(name, 0xc80, 0);
        g_TextureCache->Add(name, *texture);
    } else
        *texture = node->value;
}

void LoadTeamTextures()
{
    const s32 *colours = g_TeamColourTable[g_PlayerFaction][g_AiFaction];
    s32 a = colours[0], b = colours[1], c = colours[2];
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][a], &g_BuildingTeamTextures[g_PlayerFaction][a]);
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][b], &g_BuildingTeamTextures[g_PlayerFaction][b]);
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_PlayerFaction][c], &g_BuildingTeamTextures[g_PlayerFaction][c]);
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][a], &g_BuildingTeamTextures[g_AiFaction][a]);
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][b], &g_BuildingTeamTextures[g_AiFaction][b]);
    Level_LoadTexture(g_TeamTextureNamesBuildings[g_AiFaction][c], &g_BuildingTeamTextures[g_AiFaction][c]);
    Level_LoadTexture(g_TeamTextureNamesUnits[g_PlayerFaction][a], &g_SmeTeamTextureTableA[g_PlayerFaction][a]);
    Level_LoadTexture(g_TeamTextureNamesUnits[g_PlayerFaction][c], &g_SmeTeamTextureTableA[g_PlayerFaction][c]);
    Level_LoadTexture(g_TeamTextureNamesUnits[g_AiFaction][b], &g_SmeTeamTextureTableA[g_AiFaction][b]);
    Level_LoadTexture(g_TeamTextureNamesUnits[g_AiFaction][c], &g_SmeTeamTextureTableA[g_AiFaction][c]);
    s32 season = *(u8 *)&g_CurrentLevelInfo->winter != 0;
    Level_LoadTexture(g_SeasonTexturePairs[0][season], &g_SeasonTextures[0][season]);
    Level_LoadTexture(g_SeasonTexturePairs[1][season], &g_SeasonTextures[1][season]);
    Level_LoadTexture(g_SeasonTexturePairs[2][season], &g_SeasonTextures[2][season]);
    Level_LoadTexture(g_SeasonTexturePairs[3][season], &g_SeasonTextures[3][season]);
    Level_LoadTexture(g_TeamTextureNamesUnits[2][2], &g_SmeTeamTextureTableA[2][2]);
    Level_LoadTexture(g_TeamTextureNamesUnits[2][3], &g_SmeTeamTextureTableA[2][3]);
}

static inline void ClearDrawLists(CSelectionManager *manager)
{
    manager->on_screen_count = 0;
    manager->remembered_count = 0;
}
void Level_ReloadLevel(s32 stage, bool from_save)
{
    switch (stage) {
    case 0:
        Level_UnLoadLevelTextures();
        LoadTeamTextures();
        DestroyEntityPool();
        FreeUnitMeshSlots();
        Level_InitLevel();
        Level_InitStats();
        break;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
        Level_LoadLevelMeshes(stage);
        break;
    case 14: {
        SelectionReset *selection = (SelectionReset *)g_SelectionManager;
        selection->count_4 = 0;
        selection->v1a34 = 0;
        for (s32 i = 0; i < 3; i++) {
            selection->old_flags[i] = selection->owner_flags[i];
            selection->owner_flags[i] = 0;
        }
        ClearDrawLists(g_SelectionManager);
        g_SelectionManager->pickable_count = 0;
        break;
    }
    case 15:
        ((CSelectionHud *)g_Hud)->ResetForLevelEnd();
        g_RedAlert3->GetOpponent()->AI_Clean();
        break;
    case 16:
    case 17:
        break;
    case 18:
        Level_InitEntities();
        break;
    case 19:
        if (CSceneManager::GetInstance() && CSceneManager::GetInstance()->world &&
            CSceneManager::GetInstance()->world->terrain) {
            ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->Cleanup();
            CTerrainEOS_CheckUnits(CSceneManager::GetInstance()->world->terrain);
        }
        break;
    case 20:
        CSceneManager::GetInstance()->LoadLevel();
        break;
    case 21:
        g_RedAlert3->GetOpponent()->Init_Seeds();
        break;
    case 22:
        Level_LoadLevel(from_save);
        break;
    case 23:
        CSceneManager::GetInstance()->camera->Init();
        break;
    default:
        for (s32 i = 0; i < 25; i++)
            Level_ReloadLevel(i, from_save);
        break;
    }
}

// what the start of the game loads ahead, one part a call
void PreloadAssetsSlice(s32 part)
{
    switch (part) {
    case 1:
        Level_LoadTexture("Meshes/units_effects.pvr", &g_EffectsTexture);
        Level_LoadTexture("Meshes/risingsun_units_effects.pvr", &g_RisingSunEffectsTexture);
        for (s32 i = 0; i < 450; i++)
            if (g_UnitMeshSlots[i]) {
                g_UnitMeshSlots[i]->Delete();
                g_UnitMeshSlots[i] = 0;
            }
        break;
    case 2:
        for (s32 i = 0; i < 256; i++)
            if (g_BuildingMeshSlots[i]) {
                g_BuildingMeshSlots[i]->Delete();
                g_BuildingMeshSlots[i] = 0;
            }
        break;
    case 6:
        for (s32 i = 0; i < 128; i++)
            if (g_PropMeshSlots[i]) {
                g_PropMeshSlots[i]->Delete();
                g_PropMeshSlots[i] = 0;
            }
        break;
    case 7:
        for (s32 i = 0; i < 135; i++)
            if (g_BuildupMeshSlots[i]) {
                g_BuildupMeshSlots[i]->Delete();
                g_BuildupMeshSlots[i] = 0;
            }
        break;
    }
}

s32 GetUnitBuildDegrees(s32 job)
{
    if (g_UnitSlots[job] > 0) {
        float left = (float)g_UnitSlots[job] * 360.0f;
        return 360 - (s32)(left / (float)(g_UnitStats[TRAIN(job, UNIT_TYPE) * 45 + 28] * 1000));
    }
    return -1;
}

CUnit *SpawnUnit(s32 type, s32 x, s32 z, s32 layer, s32 owner, s32 octant, s8 group, bool stay)
{
    CUnit *unit = (CUnit *)Level_SpawnEntity(5, 1);
    if (unit) {
        unit->type = type;
        unit->SetAllegiance(owner);
        unit->octant = octant;
        unit->SetPosition(IntToFix(x), 0, IntToFix(z));
        PVector3 at = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, unit->position);
        unit->SetPosition(at);
        unit->rank = 0;
        unit->group = group;
        if (g_SelectionManager->owner_flags[owner] & 0x8000)
            unit->rank = 1;
        unit->Init();
        unit->Init2(0);
        unit->SetLevelY(layer);
        Level_Group_Add(unit, group);
        if (!stay && !unit->IsAirUnit()) {
            fixed to_x, to_z;
            s32 tries = 60;
            do {
                PVector3 dir = ZERO;
                s32 a = Utils_Random(-64, 64);
                s32 b = Utils_Random(-64, 64);
                dir.x = IntToFix(a);
                dir.y = 0;
                dir.z = IntToFix(b);
                dir.Normalize();
                to_x = unit->position.x + FixMul(dir.x, IntToFix(2));
                to_z = unit->position.z + FixMul(dir.z, IntToFix(2));
                if (unit->IsAirUnit())
                    break;
                if (!CEntity_IsCollidingWithTerrain(to_x, to_z, unit->layer))
                    break;
            } while (--tries);
            unit->DoAction(2, -1, to_x, 0, to_z, layer, 0);
        }
        switch (unit->type) {
        case 1: case 3: case 11: case 13: case 33: case 34:
            unit->FireOnMove(true);
            break;
        default:
            unit->FireOnMove(false);
        }
    }
    return unit;
}

s32 StartBuilding(s32 type, s32 x, s32 z, s32 owner, s32 faction, s32 quick, CBuildItem *item)
{
    s32 cost = GetBuildingStat(faction, type, 16);
    if (owner == 0) {
        if (cost > g_PlayerMoney) {
            PlayEvaEvent(20, 4);
            return -1;
        }
        if (g_PlayerBuildCount >= g_PlayerBuildCap) {
            PlayEvaEvent(24, 4);
            return -2;
        }
        if (!(g_CheatBits & 4))
            g_PlayerMoney -= cost;
    }
    for (s32 i = 0; i < 4; i++)
        if (BUILD(i, JOB_OWNER) == owner) {
            if (owner == 0 && !(g_CheatBits & 4))
                g_PlayerMoney += cost;
            return -1;
        }
    s16 i;
    for (i = 0; i < 4; i++)
        if (BUILD(i, JOB_TYPE) < 0)
            goto found;
    goto full;
found:
    {
    BUILD(i, JOB_TYPE) = type;
    BUILD(i, JOB_RUNNING) = owner != 0;
    BUILD(i, JOB_OWNER) = owner;
    BUILD(i, JOB_FACTION) = faction;
    BUILD(i, JOB_X) = x;
    BUILD(i, JOB_Z) = z;
    BUILD(i, JOB_SLOT) = -1;
    if (item) {
        BUILD(i, JOB_INDEX) = item->index;
        BUILD(i, JOB_LIST) = item->list;
    } else {
        BUILD(i, JOB_INDEX) = -1;
        BUILD(i, JOB_LIST) = -1;
    }
    if (!quick)
        g_BuildSlots[i] = GetBuildTime(owner, faction, type);
    else
        g_BuildSlots[i] = 2000;
    return i;
    }
full:
    if (owner == 0 && !(g_CheatBits & 4))
        g_PlayerMoney += cost;
    return -1;
}

s32 Level_AddRepairTask(s32 slot)
{
    for (s16 i = 0; i < 10; i++)
        if (REPAIR(i, REPAIR_SLOT) == -1) {
            CEntity *building = Level_GetEntity(slot);
            if (building && *(s32 *)((u8 *)building + 0x154) < *(s32 *)((u8 *)building + 0x15c))
                PlayEvaEvent(14, 3);
            REPAIR(i, REPAIR_SLOT) = slot;
            REPAIR(i, REPAIR_MS) = 0;
            return i;
        }
    return -1;
}

void ProductionComplete(s32 job)
{
    if (BUILD(job, JOB_INDEX) != -1) {
        CBuildItem *item = g_Hud->GetHUDItem(BUILD(job, JOB_LIST), BUILD(job, JOB_INDEX));
        item->SetProgress(-1);
        item->SetBusy(0);
        if (BUILD(job, JOB_OWNER) == 0) {
            item = g_Hud->GetHUDItem(BUILD(job, JOB_LIST), BUILD(job, JOB_INDEX));
            if (BUILD(job, JOB_SLOT) != -1) {
                CEntity *building = g_EntityPool[BUILD(job, JOB_SLOT)];
                if (building)
                    Event_building_completed(item->GetName(), building->position);
            }
        }
    }
    BUILD(job, JOB_TYPE) = -1;
    BUILD(job, JOB_OWNER) = -1;
    g_BuildSlots[job] = -1;
}

void Level_SolveTasks(u32 ms)
{
    for (s32 i = 0; i < 4; i++) {
        if (!BUILD(i, JOB_RUNNING))
            continue;
        s32 left = g_BuildSlots[i];
        if (left < 0) {
            if (BUILD(i, JOB_OWNER) == -1)
                continue;
        } else if (BUILD(i, JOB_TYPE) < 0) {
            continue;
        }
        if (!Level_HasPower(BUILD(i, JOB_OWNER)))
            g_BuildSlots[i] = left - (ms >> 1);
        else
            g_BuildSlots[i] = left - ms;
        CEntity *building = 0;
        if (BUILD(i, JOB_SLOT) != -1) {
            building = g_EntityPool[BUILD(i, JOB_SLOT)];
            if (building) {
                if (building->GetLife() <= 0) {
                    RefundBuilding(i, 0);
                    continue;
                }
                building->body->PlayOnce();
                ((CProducing *)building)->SetBuildStatus(GetProductionClockDegrees(i), i);
            }
        }
        if (g_BuildSlots[i] <= 0) {
            if (building) {
                ((CProducing *)building)->BuildComplete(0);
                if (!((u8 *)building)[0x11c])
                    building->SetLife(building->GetInitialLife());
            }
            ProductionComplete(i);
            g_BuildSlots[i] = 0;
        }
    }
    for (s32 i = 0; i < 10; i++) {
        s32 left = g_UnitSlots[i];
        if (left < 0) {
            if (TRAIN(i, UNIT_OWNER) == -1)
                continue;
        } else if (TRAIN(i, UNIT_TYPE) < 0) {
            continue;
        }
        s32 owner = TRAIN(i, UNIT_OWNER);
        s32 producers = EntityCount_Get(6, TRAIN(i, UNIT_PRODUCER_TYPE), owner, 0);
        s32 step = Level_HasPower(owner) ? ms : ms >> 1;
        if (producers > 1) {
            if (producers == 2)
                step = step * 1.5f;
            else
                step <<= 1;
        }
        left -= step;
        g_UnitSlots[i] = left;
        if (left > 0)
            continue;
        s32 type = TRAIN(i, UNIT_TYPE), producer = TRAIN(i, UNIT_PRODUCER);
        CUnit *unit = 0;
        if (owner == 1)
            g_RedAlert3->GetOpponent()->TrainUnit(type, producer);
        else
            unit = Level_TrainUnit(type, producer);
        TRAIN(i, UNIT_TYPE) = -1;
        TRAIN(i, UNIT_PRODUCER) = -1;
        TRAIN(i, UNIT_OWNER) = -1;
        g_UnitSlots[i] = -1;
        CBuildItem *item = 0;
        if (TRAIN(i, UNIT_INDEX) != -1)
            item = g_Hud->GetHUDItem(TRAIN(i, UNIT_LIST), TRAIN(i, UNIT_INDEX));
        if (item) {
            item->SetProgress(-1);
            if (item->queued) {
                item->queued--;
                if (item->queued < 0)
                    item->queued = 0;
                item->Refresh();
            }
            if (unit) {
                s32 value = item->GetValue(32);
                ShowUnitReadyLine(value, unit->position, item->GetName());
            }
        }
    }
    for (s32 i = 0; i < 10; i++) {
        if (REPAIR(i, REPAIR_SLOT) < 0)
            continue;
        CEntity *building = Level_GetEntity(REPAIR(i, REPAIR_SLOT));
        // asks whether the other side has power: repairs run at half speed while it does
        if (building && Level_HasPower(!building->GetAllegiance()))
            REPAIR(i, REPAIR_MS) += ms >> 1;
        else
            REPAIR(i, REPAIR_MS) += ms;
        if (REPAIR(i, REPAIR_MS) > 1000) {
            Level_RepairBuilding(REPAIR(i, REPAIR_SLOT), REPAIR(i, REPAIR_MS));
            REPAIR(i, REPAIR_MS) -= 1000;
            if (g_RedAlert3->online == 1) {
                Player *opponent = g_RedAlert3->GetOpponent();
                opponent->WriteRepairBuilding(NetPacker_EncapsulateRepairBuilding(REPAIR(i, REPAIR_SLOT), REPAIR(i, REPAIR_MS)));
            }
        }
        if (building) {
            if (building->GetLife() < building->GetInitialLife())
                continue;
            if (building->GetLife() > 0)
                PlayEvaEvent(15, 3);
        }
        REPAIR(i, REPAIR_SLOT) = -1;
    }
}

s32 Level_AddTrainTasks(s32 type, s32 producer, s32 owner, CBuildItem *item)
{
    s16 cost = g_UnitStats[type * 45 + 10];
    if (owner == 0) {
        if (cost > g_PlayerMoney) {
            PlayEvaEvent(20, 4);
            return -1;
        }
        if (g_PlayerUnitCount >= g_PlayerUnitCap) {
            PlayEvaEvent(24, 4);
            return -2;
        }
        if (!(g_CheatBits & 4))
            g_PlayerMoney -= cost;
    }
    CBuilding *building = Level_FindSpawnBuilding(type, owner);
    if (!building)
        return -1;
    for (s32 i = 0; i < 10; i++)
        if (producer >= 0 && TRAIN(i, UNIT_PRODUCER_TYPE) == building->GetSubType() && TRAIN(i, UNIT_OWNER) == owner)
            return -1;
    for (s16 i = 0; i < 10; i++)
        if (TRAIN(i, UNIT_TYPE) < 0) {
            TRAIN(i, UNIT_TYPE) = type;
            TRAIN(i, UNIT_PRODUCER) = producer;
            TRAIN(i, UNIT_PRODUCER_TYPE) = building->GetSubType();
            TRAIN(i, UNIT_OWNER) = owner;
            if (item) {
                TRAIN(i, UNIT_INDEX) = item->index;
                TRAIN(i, UNIT_LIST) = item->list;
            } else {
                TRAIN(i, UNIT_INDEX) = -1;
                TRAIN(i, UNIT_LIST) = -1;
            }
            g_UnitSlots[i] = g_UnitStats[type * 45 + 28] * 1000;
            if (owner == 0)
                PlayEvaEvent(25, 4);
            return i;
        }
    return -1;
}

// These two constructors stand apart from their classes: they reach the vtable through a pointer.
CControlBridge::CControlBridge(s32 at_slot) : CDecorator(at_slot)
{
    selected = false;
    bridges[0] = -1;
    bridges[1] = -1;
}

CSWeapon::CSWeapon(s32 a) : CEntity(0, a)
{
    weapon = 0;
    effect = 0;
    model = 0;
    second_model = 0;
    elapsed_ms = 0;
    pulses = 0;
}

void ShowUnitReadyLine(s32 value, const PVector3 &at, s32 name)
{
    CSelectionManager *selection = g_SelectionManager;
    HudMessage message;
    message.text = 587;
    message.name = name;
    message.ms = 5000;
    cFastCQueue_tHUDText_EnQ((u8 *)selection + 0x1a44, &message);
    cHUDData_AddBlip(g_SelectionManager, at, 6);
}

void Event_building_completed(s32 name, const PVector3 &at)
{
    CSelectionManager *selection = g_SelectionManager;
    HudMessage message;
    message.text = 478;
    message.name = name;
    message.ms = 5000;
    cFastCQueue_tHUDText_EnQ((u8 *)selection + 0x1a44, &message);
    PlayEvaEvent(4, 3);
    cHUDData_AddBlip(g_SelectionManager, at, 6);
}
