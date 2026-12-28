// What a network game sends: the message records, and the opponent on the other device.
#ifndef MATCHING_NETGAME_H
#define MATCHING_NETGAME_H
#include "types.h"
#include "player.h"
#include "wifi.h"

// The data of each game message.
struct MsgOrder { s32 entity, order, target, x, y, z, layer; };
struct MsgUnitSpawn { s32 slot, type, x, z, layer, unused, octant; s8 group; };
struct MsgBuildingPlaced { s32 slot, type, x, z, unused_10, unused_14, faction; };
struct MsgSell { s32 slot; };
struct MsgProduction { s32 slot, ms; };
struct MsgMoveTo { s32 slot, x, y, z, layer; };
struct MsgUnitUpdate { s32 slot, x, y, z; s8 status, order; s16 hp; s16 target; };
struct MsgBuildingUpdate { s32 slot; s16 hp, status; };
struct MsgLobby { s8 who, faction; };
struct MsgDamage { s32 slot, damage, bullet, attacker; };
struct MsgSuperWeapon { s32 type, x, z, a; };
struct MsgSlot { s32 slot; };
struct MsgEnterGarrison { s32 slot, unit; };
struct MsgCapture { s32 engineer, building, owner; };
struct MsgFlag { s8 lost; };
struct MsgPath { s32 slot, index; s32 points[600]; };

class OnlinePlayer : public Player {
public:
    OnlinePlayer();
    virtual ~OnlinePlayer();
    virtual void AI_Init();
    virtual void AI_Clean();
    virtual void AI_Release();
    virtual void Update();
    virtual void SetConnection(void *connection);
    virtual void *GetConnection();
    virtual void WriteUnitAction(void *message);
    virtual void ReadUnitAction(void *message);
    virtual void WriteUnitSpawn(void *message);
    virtual void ReadUnitSpawn(void *message);
    virtual void WriteBuildingSpawn(void *message);
    virtual void ReadBuildingSpawn(void *message);
    virtual void WriteSellBuilding(void *message);
    virtual void ReadSellBuilding(void *message);
    virtual void WriteRepairBuilding(void *message);
    virtual void ReadRepairBuilding(void *message);
    virtual void WriteRequestPathQuerry(void *message);
    virtual void ReadRequestPathQuerry(void *message);
    virtual void WriteRequestPathResponse(void *message);
    virtual void ReadRequestPathResponse(void *message);
    virtual void WriteUnitUpdate(void *message);
    virtual void ReadUnitUpdate(void *message);
    virtual void WriteBuildingUpdate(void *message);
    virtual void ReadBuildingUpdate(void *message);
    virtual void WriteSetFaction(void *message);
    virtual void WriteTakeDamage(void *message);
    virtual void ReadTakeDamage(void *message);
    virtual void WriteDropSuperWeapon(void *message);
    virtual void ReadDropSuperWeapon(void *message);
    virtual void WriteGarrisonBuildingEvacuate(void *message);
    virtual void ReadGarrisonBuildingEvacuate(void *message);
    virtual void WriteGarrisonBuildingAddUnit(void *message);
    virtual void ReadGarrisonBuildingAddUnit(void *message);
    virtual void WriteCancelBuild(void *message);
    virtual void ReadCancelBuild(void *message);
    virtual void SendGameOver(void *message);
    virtual void RecvGameOver(void *message);
    virtual void SendMoveStep(void *message);
    virtual void RecvMoveStep(void *message);
    virtual void SendCaptureBuilding(void *message);
    virtual void RecvCaptureBuilding(void *message);

    WifiInterface *link;            // 0x834
};
#endif
