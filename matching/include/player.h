// Player: one side of a game. The computer (MasterAI) and the network opponent (OnlinePlayer) derive from it.
#ifndef MATCHING_PLAYER_H
#define MATCHING_PLAYER_H
#include "entity.h"

struct AiGroup {
    s32 members;
    s32 active;                         // 1 after a group order
    s32 arrived;
    s32 path_waypoint;                  // -1: a plain point
};

class Player {
public:
    Player();
    virtual ~Player();
    virtual void AI_Init() = 0;                                                       // vt+0x08
    virtual void AI_Clean() = 0;
    virtual void AI_Release() = 0;
    virtual void Update() = 0;
    virtual void Init_Seeds() {}                                                      // vt+0x18
    virtual void AI_BuildStructure(s32 type, s32 x, s32 z, s32 id) {}
    virtual void TrainUnit(s32 type, s32 producer) {}                               // vt+0x20
    virtual void Attack(s32 group, s32 waypoint, fixed x, fixed z, s32 layer, s32 only_order) {}
    virtual void UseSW(s32 which, s32 x, s32 z) {}
    virtual void SetConnection(void *connection) {}
    virtual void *GetConnection() { return 0; }                                     // vt+0x30
    virtual void ReadUnitAction(void *message) {}
    virtual void WriteUnitAction(void *message) {}
    virtual void WriteUnitSpawn(void *message) {}
    virtual void ReadUnitSpawn(void *message) {}
    virtual void WriteBuildingSpawn(void *message) {}
    virtual void ReadBuildingSpawn(void *message) {}
    virtual void WriteSellBuilding(void *message) {}
    virtual void ReadSellBuilding(void *message) {}
    virtual void WriteRepairBuilding(void *message) {}                                   // vt+0x54
    virtual void ReadRepairBuilding(void *message) {}
    virtual void WriteRequestPathQuerry(void *message) {}
    virtual void ReadRequestPathQuerry(void *message) {}
    virtual void WriteRequestPathResponse(void *message) {}
    virtual void ReadRequestPathResponse(void *message) {}
    virtual void WriteUnitUpdate(void *message) {}
    virtual void ReadUnitUpdate(void *message) {}
    virtual void WriteBuildingUpdate(void *message) {}
    virtual void ReadBuildingUpdate(void *message) {}
    virtual void WriteSetFaction(void *message) {}
    virtual void WriteTakeDamage(void *message) {}
    virtual void ReadTakeDamage(void *message) {}
    virtual void WriteDropSuperWeapon(void *message) {}
    virtual void ReadDropSuperWeapon(void *message) {}
    virtual void WriteGarrisonBuildingEvacuate(void *message) {}
    virtual void ReadGarrisonBuildingEvacuate(void *message) {}
    virtual void WriteGarrisonBuildingAddUnit(void *message) {}
    virtual void ReadGarrisonBuildingAddUnit(void *message) {}
    virtual void WriteCancelBuild(void *message) {}
    virtual void ReadCancelBuild(void *message) {}
    virtual void SendGameOver(void *message) {}
    virtual void RecvGameOver(void *message) {}
    virtual void SendMoveStep(void *message) {}
    virtual void RecvMoveStep(void *message) {}
    virtual void SendCaptureBuilding(void *message) {}
    virtual void RecvCaptureBuilding(void *message) {}                              // vt+0xbc
    virtual u16 SaveVariablesToFile(CStream *stream, u16 crc);
    virtual void LoadVariablesFromFile(CStream *stream);

    s32 frame_counter;                  // 0x04
    AiGroup groups[128];                // 0x08
    s32 ai_script_slot;                 // 0x808, -1 none
    bool defence_response_on;           // 0x80c
    bool ai_script_on;                  // 0x80d
    s32 superweapon_timers[4];          // 0x810
    s32 base_ref_top;                   // 0x820: the computer's buildings furthest each way, by slot
    s32 base_ref_east;
    s32 base_ref_bottom;
    s32 base_ref_west;
    s32 base_ref_search;                // 0x830: automatic placement searches around this one
};
#endif
