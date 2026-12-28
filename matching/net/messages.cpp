// The data of each game message: one static record per type, filled and returned.
#include "netgame.h"

extern "C" void *PMemCopy(void *to, const void *from, u32 size);

static MsgOrder s_order;
static MsgUnitSpawn s_unitSpawn;
static MsgBuildingPlaced s_buildingPlaced;
static MsgSell s_sell;
static MsgProduction s_production;
static MsgMoveTo s_moveTo;
static MsgPath s_path;
static MsgUnitUpdate s_unitUpdate;
static MsgBuildingUpdate s_buildingUpdate;
static MsgLobby s_lobby;
static MsgDamage s_damage;
static MsgSuperWeapon s_superWeapon;
static MsgSlot s_ejectGarrison;
static MsgEnterGarrison s_enterGarrison;
static MsgSlot s_cancelBuilding;
static MsgFlag s_gameOver;
static MsgSlot s_moveStep;
static MsgCapture s_captureBuilding;

void *NetPacker_EncapsulateActionPacket(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g)
{
    s_order.entity = a;
    s_order.order = b;
    s_order.target = c;
    s_order.x = d;
    s_order.y = e;
    s_order.z = f;
    s_order.layer = g;
    return &s_order;
}

void *NetPacker_EncapsulateUnitSpawn(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s8 h)
{
    s_unitSpawn.slot = a;
    s_unitSpawn.type = b;
    s_unitSpawn.x = c;
    s_unitSpawn.z = d;
    s_unitSpawn.layer = e;
    s_unitSpawn.unused = f;
    s_unitSpawn.octant = g;
    s_unitSpawn.group = h;
    return &s_unitSpawn;
}

void *NetPacker_EncapsulateBuildingSpawn(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g)
{
    s_buildingPlaced.slot = a;
    s_buildingPlaced.type = b;
    s_buildingPlaced.x = c;
    s_buildingPlaced.z = d;
    s_buildingPlaced.unused_10 = e;
    s_buildingPlaced.unused_14 = f;
    s_buildingPlaced.faction = g;
    return &s_buildingPlaced;
}

void *NetPacker_EncapsulateSellBuilding(s32 a)
{
    s_sell.slot = a;
    return &s_sell;
}

void *NetPacker_EncapsulateRepairBuilding(s32 a, s32 b)
{
    s_production.slot = a;
    s_production.ms = b;
    return &s_production;
}

void *NetPacker_EncapsulateRequestPathQuerry(s32 a, s32 b, s32 c, s32 d, s32 e)
{
    s_moveTo.slot = a;
    s_moveTo.x = b;
    s_moveTo.y = c;
    s_moveTo.z = d;
    s_moveTo.layer = e;
    return &s_moveTo;
}

void *NetPacker_EncapsulatePacketUnitUpdate(s32 a, s16 h, s32 b, s32 c, s32 d, s8 e, s8 f, s16 g)
{
    s_unitUpdate.slot = a;
    s_unitUpdate.target = h;
    s_unitUpdate.x = b;
    s_unitUpdate.y = c;
    s_unitUpdate.z = d;
    s_unitUpdate.status = e;
    s_unitUpdate.order = f;
    s_unitUpdate.hp = g;
    return &s_unitUpdate;
}

void *NetPacker_EncapsulatePacketBuildingUpdate(s32 a, s16 b, s16 c)
{
    s_buildingUpdate.slot = a;
    s_buildingUpdate.hp = b;
    s_buildingUpdate.status = c;
    return &s_buildingUpdate;
}

void *NetPacker_EncapsulateSetFaction(s8 a, s8 b)
{
    s_lobby.who = a;
    s_lobby.faction = b;
    return &s_lobby;
}

void *NetPacker_EncapsulatePacketTakeDamage(s32 a, s32 b, s32 c, s32 d)
{
    s_damage.slot = a;
    s_damage.damage = b;
    s_damage.bullet = c;
    s_damage.attacker = d;
    return &s_damage;
}

void *NetPacker_EncapsulatePacketDropSuperweapon(s32 a, s32 b, s32 c, s32 d)
{
    s_superWeapon.type = a;
    s_superWeapon.x = b;
    s_superWeapon.z = c;
    s_superWeapon.a = d;
    return &s_superWeapon;
}

void *NetPacker_EncapsulatePacketGarrisonBuildingEvacuate(s32 a)
{
    s_ejectGarrison.slot = a;
    return &s_ejectGarrison;
}

void *NetPacker_EncapsulatePacketGarrisonBuildingAddUnit(s32 a, s32 b)
{
    s_enterGarrison.slot = a;
    s_enterGarrison.unit = b;
    return &s_enterGarrison;
}

void *NetPacker_EncapsulatePacketCancelBuild(s32 a)
{
    s_cancelBuilding.slot = a;
    return &s_cancelBuilding;
}

void *NetPacker_EncapsulatePacketGameOver(s8 a)
{
    s_gameOver.lost = a;
    return &s_gameOver;
}

void *NetPacker_EncapsulatePacketUnitReady(s32 a)
{
    s_moveStep.slot = a;
    return &s_moveStep;
}

void *BuildMsg_CaptureBuilding(s32 a, s32 b, s32 c)
{
    s_captureBuilding.engineer = a;
    s_captureBuilding.building = b;
    s_captureBuilding.owner = c;
    return &s_captureBuilding;
}

void *NetPacker_EncapsulateRequestPathResponse(s32 a, const s32 *points, s32 count)
{
    s_path.slot = a;
    PMemCopy(s_path.points, points, sizeof(s_path.points));
    s_path.index = count;
    return &s_path;
}
