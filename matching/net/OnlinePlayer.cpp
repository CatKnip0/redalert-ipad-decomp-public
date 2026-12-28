// The network opponent: each thing done on this device goes to the other one as a message.
#include "netgame.h"
#include "game.h"

extern "C" void *_PMemCopy(void *to, const void *from, u32 size);
void Level_DeleteEntity(s32 slot);
PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &at);
void Level_DropSWeapon(s32 owner, s32 type, s32 x, s32 z, s32 a, s32 b);
void RefundBuilding(s32 job, s32 a);
void Level_UnpauseBuild(s32 job);
s32 StartBuilding(s32 type, s32 x, s32 z, s32 owner, s32 faction, s32 quick, class CBuildItem *item);
s32 ReleasePlacedBuilding(s32 job, s32 x, s32 z, s32 slot);
void Level_RepairBuilding(s32 slot, s32 ms);
void cHUD_GoDefeat(class cHUD *hud, bool quit);
void cHUD_GoVictory(class cHUD *hud, bool quit);
extern class cHUD *g_Hud;
extern s32 g_BuildJobs[];       // nine words a building under construction

void OnlinePlayer::Update()
{
}

void OnlinePlayer::AI_Init()
{
}

void OnlinePlayer::WriteUnitSpawn(void *message)
{
    NetMessage m;
    m.type = 2;
    m.size = 32;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::ReadSellBuilding(void *message)
{
    MsgSell *m = (MsgSell *)message;
    CEntity *building = g_EntityPool[m->slot];
    switch (building->kind) {
    case CLASS_BUILDING:
    case 11:
        building->SellBuilding();
        break;
    }
}

void OnlinePlayer::ReadBuildingUpdate(void *message)
{
    MsgBuildingUpdate *m = (MsgBuildingUpdate *)message;
    CBuilding *building = (CBuilding *)g_EntityPool[m->slot];
    if (building->status != 5) {
        building->status = m->status;
        building->hp = m->hp;
    }
}

void OnlinePlayer::ReadTakeDamage(void *message)
{
    MsgDamage *m = (MsgDamage *)message;
    CEntity *entity = g_EntityPool[m->slot];
    if (entity->kind == CLASS_BUILDING)
        goto damage;
    if (entity->kind == CLASS_UNIT)
        goto damage;
    if (entity->kind != 11)
        return;
damage:
    entity->TakeDamage(m->damage, m->bullet, m->attacker, 1);
}

void OnlinePlayer::ReadGarrisonBuildingEvacuate(void *message)
{
    g_EntityPool[((MsgSlot *)message)->slot]->GarrisonBld_Evacuate(true);
}

void OnlinePlayer::ReadGarrisonBuildingAddUnit(void *message)
{
    MsgEnterGarrison *m = (MsgEnterGarrison *)message;
    g_EntityPool[m->slot]->GarrisonBld_AddUnit(m->unit);
}

void OnlinePlayer::RecvMoveStep(void *message)
{
    ((CUnit *)g_EntityPool[((MsgSlot *)message)->slot])->move_requested = true;
}

void OnlinePlayer::RecvCaptureBuilding(void *message)
{
    MsgCapture *m = (MsgCapture *)message;
    ((CBuilding *)g_EntityPool[m->building])->ChangeAllegiance(m->owner);
    Squad_RemoveUnit((CUnit *)g_EntityPool[m->engineer]);
    Level_DeleteEntity(m->engineer);
}

// Cancels whatever the other player has under construction.
void OnlinePlayer::ReadCancelBuild(void *message)
{
    for (s16 i = 0; i < 4; i++) {
        if (g_BuildJobs[i * 9 + 3] == 1) {
            CEntity *building = g_EntityPool[g_BuildJobs[i * 9 + 2]];
            RefundBuilding(i, 1);
            building->SetBuildStatus(360, -1);
            building->SellBuilding();
            return;
        }
    }
}

void OnlinePlayer::ReadDropSuperWeapon(void *message)
{
    MsgSuperWeapon *m = (MsgSuperWeapon *)message;
    Level_DropSWeapon(1, m->type, m->x, m->z, m->a, 1);
}

void OnlinePlayer::ReadUnitUpdate(void *message)
{
    MsgUnitUpdate *m = (MsgUnitUpdate *)message;
    CUnit *unit = (CUnit *)g_EntityPool[m->slot];
    unit->order = m->order;
    unit->SetState(m->status);
    unit->hp = m->hp;
    unit->target = m->target;
    if (m->status == STATUS_MOVE)
        return;
    unit->SetPosition(m->x, m->y, m->z);
    if (!unit->IsAirUnit())
        unit->DropOnTerrain();
}

void OnlinePlayer::ReadRequestPathQuerry(void *message)
{
    MsgMoveTo *m = (MsgMoveTo *)message;
    ((CUnit *)g_EntityPool[m->slot])->RequestPath(m->x, m->y, m->z, m->layer);
}

void OnlinePlayer::ReadRepairBuilding(void *message)
{
    MsgProduction *m = (MsgProduction *)message;
    Level_RepairBuilding(m->slot, m->ms);
}

void OnlinePlayer::ReadUnitAction(void *message)
{
    MsgOrder *m = (MsgOrder *)message;
    CEntity *entity = Level_GetEntity(m->entity);
    if (entity)
        entity->DoAction(m->order, m->target, m->x, m->y, m->z, m->layer, 1);
}

OnlinePlayer::~OnlinePlayer()
{
}

OnlinePlayer::OnlinePlayer()
{
    link = 0;
}

void OnlinePlayer::ReadUnitSpawn(void *message)
{
    MsgUnitSpawn *m = (MsgUnitSpawn *)message;
    g_AiMoney -= Level_GetUnitStats(m->type, 10);
    g_StatisticsInts[3]++;
    CUnit *unit = (CUnit *)g_EntityPool[m->slot];
    g_EntitySlotInUse[m->slot] = 1;
    unit->EntityConstructor(CLASS_UNIT);
    unit->type = m->type;
    unit->SetAllegiance(1);
    unit->octant = m->octant;
    unit->SetPosition(m->x << 16, 0, m->z << 16);
    PVector3 at = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, unit->position);
    unit->SetPosition(at);
    Level_Group_Add(unit, m->group);
    unit->rank = 0;
    unit->Init();
    unit->Init2M();
    unit->SetLevelY(m->layer);
    if (g_SelectionManager->owner_flags[1] & 0x8000)
        unit->rank++;
}

void OnlinePlayer::ReadBuildingSpawn(void *message)
{
    MsgBuildingPlaced *m = (MsgBuildingPlaced *)message;
    s32 cost = GetBuildingStat(m->faction, m->type, 16);
    g_AiMoney -= cost;
    CEntity *building = g_EntityPool[m->slot];
    g_EntitySlotInUse[m->slot] = 1;
    building->EntityConstructor(CLASS_BUILDING);
    building->type = m->type;
    building->SetPosition(m->x << 16, 0, m->z << 16);
    building->owner = 1;
    building->faction = m->faction;
    building->Init();
    building->Init2(false);
    s32 job = StartBuilding(building->type, building->position.x, building->position.z, building->owner,
                            building->faction, 0, 0);
    ReleasePlacedBuilding(job, building->position.x / 65536, building->position.z / 65536, building->slot);
    Level_UnpauseBuild(job);
}

void OnlinePlayer::ReadRequestPathResponse(void *message)
{
    MsgPath *m = (MsgPath *)message;
    CUnit *unit = (CUnit *)g_EntityPool[m->slot];
    unit->path_index = m->index;
    _PMemCopy(unit->path, m->points, m->index * 4 + 16);
    if (unit->path_index >= 0 && unit->SetDestToWaypoint(unit->path_index) != 2) {
        unit->move_start.x = unit->path[0];
        unit->move_start.y = 0;
        unit->move_start.z = unit->path[1];
        unit->move_start.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &unit->move_start,
                                                      unit->path[2]);
        unit->SetState(STATUS_MOVE);
        unit->ReSolveCollision(false);
        unit->faced_index = -1;
        unit->ComputeCinematic(unit->path_index);
    } else {
        unit->SetState(STATUS_IDLE);
    }
}

void OnlinePlayer::RecvGameOver(void *message)
{
    ((WifiInterface *)g_RedAlert3->GetOpponent()->GetConnection())->ResetConnections();
    if (((MsgFlag *)message)->lost)
        cHUD_GoDefeat(g_Hud, true);
    else
        cHUD_GoVictory(g_Hud, true);
}

void OnlinePlayer::SendCaptureBuilding(void *message)
{
    NetMessage m;
    m.type = 37;
    m.size = 12;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteUnitAction(void *message)
{
    NetMessage m;
    m.type = 21;
    m.size = 28;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::SendMoveStep(void *message)
{
    NetMessage m;
    m.type = 36;
    m.size = 4;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::SendGameOver(void *message)
{
    NetMessage m;
    m.type = 35;
    m.size = 1;
    m.data = message;
    link->SendToAll(&m, 1);
    link->SendAllBuffers();
}

void OnlinePlayer::WriteCancelBuild(void *message)
{
    NetMessage m;
    m.type = 34;
    m.size = 4;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteGarrisonBuildingAddUnit(void *message)
{
    NetMessage m;
    m.type = 33;
    m.size = 8;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteGarrisonBuildingEvacuate(void *message)
{
    NetMessage m;
    m.type = 32;
    m.size = 4;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteDropSuperWeapon(void *message)
{
    NetMessage m;
    m.type = 31;
    m.size = 16;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteTakeDamage(void *message)
{
    NetMessage m;
    m.type = 30;
    m.size = 16;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteSetFaction(void *message)
{
    NetMessage m;
    m.type = 6;
    m.size = 2;
    m.data = message;
    link->SendToAll(&m, 2);
}

void OnlinePlayer::WriteBuildingUpdate(void *message)
{
    NetMessage m;
    m.type = 29;
    m.size = 8;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteUnitUpdate(void *message)
{
    NetMessage m;
    m.type = 28;
    m.size = 24;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteRequestPathResponse(void *message)
{
    NetMessage m;
    m.type = 27;
    m.data = message;
    m.size = ((const s32 *)message)[1] * 4 + 24;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteRequestPathQuerry(void *message)
{
    NetMessage m;
    m.type = 26;
    m.size = 20;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteRepairBuilding(void *message)
{
    NetMessage m;
    m.type = 25;
    m.size = 8;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteSellBuilding(void *message)
{
    NetMessage m;
    m.type = 4;
    m.size = 4;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::WriteBuildingSpawn(void *message)
{
    NetMessage m;
    m.type = 3;
    m.size = 28;
    m.data = message;
    link->SendToAll(&m, 1);
}

void OnlinePlayer::AI_Clean()
{
}

void OnlinePlayer::AI_Release()
{
}

void OnlinePlayer::SetConnection(void *connection)
{
    link = (WifiInterface *)connection;
}

void *OnlinePlayer::GetConnection()
{
    return link;
}
