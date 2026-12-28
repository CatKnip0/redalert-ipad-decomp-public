// The saved game, level_store.sav. In the order of the original addresses.
#include "level.h"

extern "C" void *PMemCopy(void *to, const void *from, u32 size);
void Crc16_Init(u16 *crc);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
u16 Crc16_OneShot(const void *data, s32 size);

class cHUDData;
class CLevelStore {               // also in script_ops.h, which clashes with level.h
public:
    void Restore();
    void SaveToLevelStore();
    bool IsSaveValid();
    void LoadEssentialInfo();
    s32 pad_0;
    u8 save_allowed;
};

void UtilEntity_LoadMembersFromFile(CStream *stream);
u16 Objectives_Save(CStream *stream, u16 crc);
void Script_LoadScriptMembersFromFile(CStream *stream);
u16 Script_SaveScriptMembersToFile(CStream *stream, u16 crc);
u16 Pathfinder_SaveState(CStream *stream, u16 crc);
void Pathfinder_RestoreFromSave(CStream *stream, s32 version);
Player *MasterAI_GetInstance();
void cHUDData_LoadHUDDataMembersFromFile(cHUDData *data, CStream *stream);
u16 cHUDData_SaveHUDDataMembersToFile(cHUDData *data, CStream *stream, u16 crc);
void ResolveRandomFaction();

extern s32 g_InvalidateSaves;
extern bool g_LowDiskSpace;
extern const char *g_LevelInfoPathTable[];
extern const char **g_DownloadedMapPaths;
extern s32 g_LevelStoreUnknown1037A4, g_LevelStoreUnknown1037A8, g_LevelStoreUnknown1019A4;
extern s32 g_LevelStoreUnknown107DD8, g_LevelStoreUnknown103838;
extern s32 g_PlayerEconomy, g_PlayerPowerUsed, g_AiPowerOutput, g_AiPowerUsed;
extern s32 g_EntityCountTable[];
extern u64 g_ScriptTimers[], g_FrameCounter;
extern s32 g_DebugDtMs;
extern bool g_CinematicSkipFast;
extern s32 g_SquadCounters[4], g_SquadAircraft[4], g_SquadArmour0[4], g_SquadArmourOther[4];
extern s32 g_BuildSlots[], g_BuildJobs[], g_UnitSlots[], g_UnitJobs[], g_RepairJobs[];

#define BLOCK 0x20004
#define STREAM ((CStream *)&file)
#define PUT(from, size) p = (u8 *)PMemCopy(p, from, size)
#define GET(to, size) PMemCopy(to, p, size); p += size

// The reverse of Save. The CRC is not looked at again here.
// The same address as STREAM. Written the plain way, the compiler keeps the address from the loop for the calls
// after it, which the game does not do; the original spelling that prevents this is not known.
#define SAME_FILE ((CStream *)(file.pad_4 - 4))

void CLevelStore::Restore()
{
    if (g_RedAlert3->online != 1) {
        PFile file;
        file.Open("level_store.sav", 1);
        s32 size = 0;
        file.Read(&size, 4);
        u8 buffer[BLOCK];
        file.Read(buffer, size);
        u8 level = 0;
        s32 skipped = 0;
        bool skirmish = true;
        u8 *p = buffer;
        GET(&level, 1);
        p += 3;
        GET(&skipped, 4);
        GET(&skipped, 4);
        GET(&skipped, 4);
        GET(&skirmish, 1);
        GET(g_EntitySlotInUse, POOL_SIZE);
        for (s32 i = 0; i < POOL_SIZE; i++) {
            GET(&g_EntityPool[i]->type, 4);
        }
        for (s32 i = 0; i < POOL_SIZE; i++)
            if (g_EntitySlotInUse[i] == 1)
                g_EntityPool[i]->Init();
        GET(&g_LevelStoreUnknown1037A4, 4);
        GET(&g_LevelStoreUnknown1037A8, 4);
        GET(&g_LevelStoreUnknown1019A4, 4);
        GET(&g_LevelStoreUnknown107DD8, 4);
        GET(&g_PlayerEconomy, 4);
        GET(&g_PlayerPowerUsed, 4);
        GET(&g_PlayerMoney, 4);
        GET(&g_PlayerUnitCount, 4);
        GET(&g_PlayerUnitCap, 4);
        GET(&g_PlayerBuildCount, 4);
        GET(&g_PlayerBuildCap, 4);
        GET(&g_AiPowerOutput, 4);
        GET(&g_AiPowerUsed, 4);
        GET(&g_AiMoney, 4);
        GET(&g_AiUnitCount, 4);
        GET(&g_AiUnitCap, 4);
        GET(&g_AiBuildCount, 4);
        GET(&g_AiBuildCap, 4);
        GET(g_StatisticsInts, 0x28);
        GET(g_SabotageFrames, sizeof(g_SabotageFrames[0]) * 3);
        GET(g_EntityCountTable, 0xeaf0);
        GET(&g_GameClock, 8);
        GET(g_ScriptTimers, 0x100);
        GET(&g_FrameCounter, 8);
        GET(&g_DebugDtMs, 4);
        GET(&g_ActiveSquad, 4);
        GET(g_SquadCounters, 0x10);
        GET(g_SquadAircraft, 0x10);
        GET(g_SquadArmour0, 0x10);
        GET(g_SquadArmourOther, 0x10);
        GET(g_BuildSlots, 0x10);
        GET(g_BuildJobs, 0x90);
        GET(g_UnitSlots, 0x28);
        GET(g_UnitJobs, 0xf0);
        GET(g_RepairJobs, 0x50);
        GET(&g_CheatBits, 4);
        GET(&g_LevelStoreUnknown103838, 4);
        GET(&g_CinematicSkipFast, 1);
        GET(&skipped, 4);
        g_CurrentLevelInfo->superweapons_restricted = skipped;
        for (s32 i = 0; i < POOL_SIZE; i++) {
            g_EntityPool[i]->LoadFromFile(STREAM);
            CEntity *entity = g_EntityPool[i];
            s32 status = entity->status;
            s32 used = g_EntitySlotInUse[i];
            if (used == 1) {
                entity->Init2(true);
                entity = g_EntityPool[i];
                if (entity->kind == CLASS_UNIT) {
                    entity->status = 0;
                    entity->SetState(status);
                } else if (entity->kind == CLASS_BUILDING) {
                    CBuilding *building = (CBuilding *)entity;
                    building->status = 1;
                    building->SetState(status);
                    if (building->GetSubType() == 16 || building->GetSubType() == 15 || building->GetSubType() == 8)
                        building->UpdateCaptureFlag();
                } else if (entity->kind == 11) {
                    ((CGarrison *)entity)->SetFlagColour();
                }
            }
        }
        CSceneManager::GetInstance()->camera->LoadCameraMembers(SAME_FILE);
        UtilEntity_LoadMembersFromFile(SAME_FILE);
        Script_LoadScriptMembersFromFile(SAME_FILE);
        Pathfinder_RestoreFromSave(SAME_FILE, 0);
        MasterAI_GetInstance()->LoadVariablesFromFile(SAME_FILE);
        g_Hud->LoadHUDMembersFromFile(SAME_FILE);
        cHUDData_LoadHUDDataMembersFromFile((cHUDData *)g_SelectionManager, SAME_FILE);
        file.Close();
    }
}

// The file ends in a CRC of everything before it.
bool CLevelStore::IsSaveValid()
{
    PFile file;
    u32 size;
    s32 result = file.Open("level_store.sav", 1);
    if (!result) {
        if (g_InvalidateSaves == 1) {
            PFile::Delete("level_store.sav", 0);
            return false;
        }
        size = file.Size();
        if (size <= 2) {
            file.Close();
            return false;
        }
        u16 crc = 0, stored = 0;
        Crc16_Init(&crc);
        u8 buffer[BLOCK];
        u32 done = 0;
        s32 got;
        while ((got = file.Read(buffer, size - done - 2 < BLOCK ? size - done - 2 : BLOCK)) > 0) {
            crc = Crc16_Update(buffer, got, crc);
            done += got;
        }
        if (got != 0) {
            file.Close();
        } else {
            if (file.Read(&stored, 2) != 2) {
                file.Close();
                return false;
            }
            file.Close();
            if (crc == stored)
                return true;
        }
    }
    return false;
}

// What must be known before the level can be loaded: which one, and the two factions.
void CLevelStore::LoadEssentialInfo()
{
    if (g_RedAlert3->online != 1) {
        PFile file;
        file.Open("level_store.sav", 1);
        s32 size = 0;
        file.Read(&size, 4);
        u8 header[0x200];
        file.Read(header, size < 0x200 ? size : 0x200);
        PMemCopy(&g_LevelIndex, header, 4);
        PMemCopy(&g_DownloadedMapId, header + 4, 4);
        if (Level_IsDownloadedMap())
            g_CurrentLevelInfo->LoadInfo(g_DownloadedMapPaths[MapIndex_FindById(g_DownloadedMapId)]);
        else
            g_CurrentLevelInfo->LoadInfo(g_LevelInfoPathTable[g_LevelIndex]);
        PMemCopy(&g_PlayerFaction, header + 8, 4);
        PMemCopy(&g_AiFaction, header + 12, 4);
        PMemCopy(&g_SkirmishByte, header + 16, 1);
        g_MenuManager->SetParam(11, g_PlayerFaction);
        g_MenuManager->SetParam(12, g_AiFaction);
        g_MenuManager->SetParam(3, g_LevelIndex);
        ResolveRandomFaction();
    }
}

void CLevelStore::SaveToLevelStore()
{
    if (g_RedAlert3->online != 1 && save_allowed && !g_LowDiskSpace) {
        PFile file;
        file.Open("level_store.sav", 0xe);
        u8 buffer[BLOCK];
        u8 *p = buffer;
        PUT(&g_LevelIndex, 4);
        PUT(&g_DownloadedMapId, 4);
        PUT(&g_PlayerFaction, 4);
        PUT(&g_AiFaction, 4);
        PUT(&g_SkirmishByte, 1);
        PUT(g_EntitySlotInUse, POOL_SIZE);
        for (s32 i = 0; i < POOL_SIZE; i++)
            PUT(&g_EntityPool[i]->type, 4);
        PUT(&g_LevelStoreUnknown1037A4, 4);
        PUT(&g_LevelStoreUnknown1037A8, 4);
        PUT(&g_LevelStoreUnknown1019A4, 4);
        PUT(&g_LevelStoreUnknown107DD8, 4);
        PUT(&g_PlayerEconomy, 4);
        PUT(&g_PlayerPowerUsed, 4);
        PUT(&g_PlayerMoney, 4);
        PUT(&g_PlayerUnitCount, 4);
        PUT(&g_PlayerUnitCap, 4);
        PUT(&g_PlayerBuildCount, 4);
        PUT(&g_PlayerBuildCap, 4);
        PUT(&g_AiPowerOutput, 4);
        PUT(&g_AiPowerUsed, 4);
        PUT(&g_AiMoney, 4);
        PUT(&g_AiUnitCount, 4);
        PUT(&g_AiUnitCap, 4);
        PUT(&g_AiBuildCount, 4);
        PUT(&g_AiBuildCap, 4);
        PUT(g_StatisticsInts, 0x28);
        PUT(g_SabotageFrames, sizeof(g_SabotageFrames[0]) * 3);
        PUT(g_EntityCountTable, 0xeaf0);
        PUT(&g_GameClock, 8);
        PUT(g_ScriptTimers, 0x100);
        PUT(&g_FrameCounter, 8);
        PUT(&g_DebugDtMs, 4);
        PUT(&g_ActiveSquad, 4);
        PUT(g_SquadCounters, 0x10);
        PUT(g_SquadAircraft, 0x10);
        PUT(g_SquadArmour0, 0x10);
        PUT(g_SquadArmourOther, 0x10);
        PUT(g_BuildSlots, 0x10);
        PUT(g_BuildJobs, 0x90);
        PUT(g_UnitSlots, 0x28);
        PUT(g_UnitJobs, 0xf0);
        PUT(g_RepairJobs, 0x50);
        PUT(&g_CheatBits, 4);
        PUT(&g_LevelStoreUnknown103838, 4);
        PUT(&g_CinematicSkipFast, 1);
        s32 value = g_CurrentLevelInfo->superweapons_restricted;
        PUT(&value, 4);
        s32 length = p - buffer;
        s32 size = length;
        file.Write(&size, 4);
        u16 crc = Crc16_OneShot(&size, 4);
        file.Write(buffer, length);
        crc = Crc16_Update(buffer, length, crc);
        for (s32 i = 0; i < POOL_SIZE; i++)
            crc = g_EntityPool[i]->SaveToFile(STREAM, crc);
        crc = CSceneManager::GetInstance()->camera->SaveCameraMembers(STREAM, crc);
        crc = Objectives_Save(STREAM, crc);
        crc = Script_SaveScriptMembersToFile(STREAM, crc);
        crc = Pathfinder_SaveState(STREAM, crc);
        crc = MasterAI_GetInstance()->SaveVariablesToFile(STREAM, crc);
        crc = g_Hud->SaveHUDMembersToFile(STREAM, crc);
        crc = cHUDData_SaveHUDDataMembersToFile((cHUDData *)g_SelectionManager, STREAM, crc);
        file.Write(&crc, 2);
        file.Close();
        g_InvalidateSaves = 0;
    }
}
