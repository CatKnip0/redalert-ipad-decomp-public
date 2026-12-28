// Production and repairs: the queues, and the tables they are priced from.
#ifndef MATCHING_ECONOMY_H
#define MATCHING_ECONOMY_H
#include "player.h"
#include "game.h"

// The queues are flat arrays of words. Four buildings under construction: type (-1: free), running, the placed
// building's slot (-1: none yet), owner, its button in the build lists (index, list; -1: none), faction, x, z.
enum { JOB_TYPE, JOB_RUNNING, JOB_SLOT, JOB_OWNER, JOB_INDEX, JOB_LIST, JOB_FACTION, JOB_X, JOB_Z, JOB_WORDS };
// Ten units in training: type, the building asked for, its type, owner, button.
enum { UNIT_TYPE, UNIT_PRODUCER, UNIT_PRODUCER_TYPE, UNIT_OWNER, UNIT_INDEX, UNIT_LIST, UNIT_WORDS };
// Ten repairs: the building's slot (-1: free) and the time gathered.
enum { REPAIR_SLOT, REPAIR_MS, REPAIR_WORDS };
#define BUILD(i, field) g_BuildJobs[(i) * JOB_WORDS + (field)]
#define TRAIN(i, field) g_UnitJobs[(i) * UNIT_WORDS + (field)]
#define REPAIR(i, field) g_RepairJobs[(i) * REPAIR_WORDS + (field)]
struct BuildAnim { s16 slot; u8 pad_2[22]; };
struct EntityCounts { s32 units[128][39]; s32 buildings[17]; s32 others[3]; };
struct HudMessage { s32 text, name, ms; };

#define SLOTS10(p) virtual void p##0(); virtual void p##1(); virtual void p##2(); virtual void p##3(); virtual void p##4(); \
    virtual void p##5(); virtual void p##6(); virtual void p##7(); virtual void p##8(); virtual void p##9();

class CBuildItem {                      // a button in the build lists
public:
    SLOTS10(a) virtual void b0(); virtual void b1(); virtual void b2(); virtual void b3();
    virtual void Refresh();                                                         // vt+0x38
    virtual void c0(); virtual void c1(); virtual void c2(); virtual void c3(); virtual void c4(); virtual void c5();
    virtual void c6(); virtual void c7();
    virtual void SetProgress(s32 degrees);                                          // vt+0x5c
    virtual void d0(); virtual void d1();
    virtual s32 GetName();                                                          // vt+0x68
    SLOTS10(e) virtual void f0(); virtual void f1(); virtual void f2(); virtual void f3(); virtual void f4();
    virtual void f5(); virtual void f6(); virtual void f7(); virtual void f8();
    virtual void SetBusy(s32 busy);                                                 // vt+0xb8
    virtual void g0(); virtual void g1();
    virtual s32 GetValue(s32 which);                                                // vt+0xc4
    u8 pad_4[0x18 - 4];
    s32 index, list;                    // 0x18
    u8 pad_20[0x34 - 0x20];
    s32 queued;                         // 0x34
};
class CProducing {                      // the entity slots production calls with arguments
public:
    SLOTS10(a) SLOTS10(b) SLOTS10(c) SLOTS10(d)
    virtual void SetBuildStatus(s32 degrees, s32 job);                                  // vt+0xa0
    SLOTS10(e) virtual void f0(); virtual void f1(); virtual void f2(); virtual void f3(); virtual void f4();
    virtual void f5(); virtual void f6(); virtual void f7(); virtual void f8(); virtual void f9(); virtual void g0();
    virtual void h0();
    virtual void BuildComplete(s32 a);                                       // vt+0xfc
};
class cHUD { public: CBuildItem *GetHUDItem(s32 list, s32 index); u16 SaveHUDMembersToFile(CStream *stream, u16 crc); void LoadHUDMembersFromFile(CStream *stream); static void Create(); void StartLevel(); s32 WantDrag(s32 x, s32 y, s32 dx, s32 dy); };
extern cHUD *g_Hud;

s32 Level_HasPower(s32 owner);
CEntity *Level_GetEntityById(s32 kind, s32 id);
CBuilding *Level_FindSpawnBuilding(s32 type, s32 owner);
CEntity *Level_SpawnEntity(s32 kind, s32 a);
PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &at);
bool CEntity_IsCollidingWithTerrain(fixed x, fixed z, s32 layer);
s32 EntityCount_Get(s32 kind, s32 type, s32 owner, s32 sub);
s32 GetProductionClockDegrees(s32 job);
s32 GetBuildTime(s32 owner, s32 faction, s32 type);
void Level_RepairBuilding(s32 slot, s32 ms);
void *NetPacker_EncapsulateRepairBuilding(s32 slot, s32 ms);
void PlayEvaEvent(s32 event, s32 priority);
void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message);
void cHUDData_AddBlip(CSelectionManager *selection, const PVector3 &at, s32 kind);
void ShowUnitReadyLine(s32 value, const PVector3 &at, s32 name);
void Event_building_completed(s32 name, const PVector3 &at);
#endif
