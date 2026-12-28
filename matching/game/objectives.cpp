// What a level places on the map for its scripts: trigger areas, objectives and waypoints.
#include "hud_main.h"
#include "pmath.h"

class CTextManager;
void TextStr_Release(struct TextStr *text);
struct TextStr { ~TextStr() { TextStr_Release(this); } void *rep; };
extern CTextManager *g_TextManager;
extern s32 g_Hud_4e1ab8;                // the width of the message window

class CTextManager {
public:
    static TextStr *getString(s32 id, TextStr *to);
};
void CTextManager_SetCurrentFont(CTextManager *manager, u32 style);
void SDKUtils_wrapString(TextStr *text, s16 *lines, s32 width, u16 mark);
void Stream_Read(void *stream, void *to, s32 size);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &at);
void CTerrainSceneNode_ConvertPosition(World *world, s32 *x, s32 *z);
s32 UtilEntity_IsTriggerUnit(s32 area, CEntity *unit);
bool UtilEntity_IsUnitInTrigger(s32 area, CEntity *unit, fixed x, fixed y, fixed z);
s32 StartScript(s32 id, s32 a, s32 b, s32 c, s32 d);


// Read as words: 6 a waypoint (MapWaypoint), 18 an area (Area).
s32 g_Waypoints[96 * 6];
s32 g_WaypointCount;
s32 g_AreaData[32 * 18];
Objective g_Objectives[20];
s32 g_ObjectiveCount;
s32 g_Areas;

void HUD_CreateB()
{
    g_Areas = 0;
}

void HUD_Create()
{
    g_WaypointCount = 0;
}

void Waypoints_Clear()
{
    g_WaypointCount = 0;
}

void ResetWaypoints()
{
    for (s32 i = 0; i < g_WaypointCount; i++) {
        g_Waypoints[i * 6 + 0] = -1;
        g_Waypoints[i * 6 + 1] = -1;
        g_Waypoints[i * 6 + 2] = -1;
        g_Waypoints[i * 6 + 3] = -1;
        g_Waypoints[i * 6 + 4] = -1;
        g_Waypoints[i * 6 + 5] = 0;
    }
    g_WaypointCount = 0;
}

// returns the place in the table read as words (6 a waypoint), not the waypoint's number
s32 UtilEntity_Get_WayPoint(s32 id)
{
    s32 at = 0;
    for (s32 i = 0; i < g_WaypointCount; at += 6, i++) {
        if (g_Waypoints[at] == id)
            return at;
    }
    return -1;
}

void HUD_CreateC()
{
    g_ObjectiveCount = 0;
}

void UtilEntity_Objectives_Clean()
{
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        g_Objectives[i].id = -1;
        g_Objectives[i].marker = -1;
        g_Objectives[i].text = -1;
        g_Objectives[i].state = -1;
    }
    g_ObjectiveCount = 0;
}

void Objectives_Clear()
{
    g_ObjectiveCount = 0;
}

void SetObjectiveStateRaw(s32 id, s32 state)
{
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        if (g_Objectives[i].id == id) {
            g_Objectives[i].state = state;
            return;
        }
    }
}

void SetObjectiveMarker(s32 id, s32 marker)
{
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        if (g_Objectives[i].id == id) {
            g_Objectives[i].marker = marker;
            return;
        }
    }
}

s32 UtilEntity_Objective_Find(s32 id)
{
    for (s32 i = 0; i < g_ObjectiveCount; i++) {
        if (g_Objectives[i].id == id)
            return i;
    }
    return -1;
}

void UtilEntity_LoadMembersFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    PMemCopy(g_AreaData, buffer, sizeof(g_AreaData));
    PMemCopy(g_Objectives, buffer + sizeof(g_AreaData), sizeof(g_Objectives));
    PMemCopy(&g_ObjectiveCount, buffer + sizeof(g_AreaData) + sizeof(g_Objectives), 4);
}

u16 Objectives_Save(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *p = (u8 *)PMemCopy(buffer, g_AreaData, sizeof(g_AreaData));
    p = (u8 *)PMemCopy(p, g_Objectives, sizeof(g_Objectives));
    p = (u8 *)PMemCopy(p, &g_ObjectiveCount, 4);
    s32 length = p - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

void UtilEntity_Load_Trigger(CStream *stream)
{
    s16 id, x, z, width, height, filter_type, script, group, arg0, arg1, arg2, arg3;
    s8 state, repeat, owner, kind, needed;
    stream->Read(&id, 2);
    stream->Read(&x, 2);
    stream->Read(&z, 2);
    stream->Read(&width, 2);
    stream->Read(&height, 2);
    stream->Read(&state, 1);
    stream->Read(&repeat, 1);
    stream->Read(&owner, 1);
    stream->Read(&kind, 1);
    stream->Read(&filter_type, 2);
    stream->Read(&needed, 1);
    stream->Read(&script, 2);
    stream->Read(&group, 2);
    stream->Read(&arg0, 2);
    stream->Read(&arg1, 2);
    stream->Read(&arg2, 2);
    stream->Read(&arg3, 2);
    if (g_Areas < 32) {
        s32 at = g_Areas * 18;
        PVector3 low = ZERO, high = ZERO;
        low.x = IntToFix(x);
        low.z = IntToFix(z);
        high.x = IntToFix(x + width);
        high.z = IntToFix(z + height);
        low = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, low);
        high = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, high);
        g_AreaData[at] = low.x;
        g_AreaData[at + 1] = low.z;
        g_AreaData[at + 2] = high.x;
        g_AreaData[at + 3] = high.z;
        g_AreaData[at + 4] = id;
        g_AreaData[at + 5] = state;
        g_AreaData[at + 6] = 0;
        g_AreaData[at + 7] = repeat;
        g_AreaData[at + 8] = owner;
        g_AreaData[at + 9] = kind;
        g_AreaData[at + 10] = filter_type;
        g_AreaData[at + 11] = needed;
        g_AreaData[at + 12] = script;
        g_AreaData[at + 13] = arg0;
        g_AreaData[at + 14] = arg1;
        g_AreaData[at + 15] = arg2;
        g_AreaData[at + 16] = arg3;
        g_AreaData[at + 17] = group;
        g_Areas++;
    }
}

void UtilEntity_Objectives_AddObjective(s32 id, s32 text, s32 unused, s32 state, s32 x, s32 z, s32 kind)
{
    PVector3 at, world;
    s16 lines[256];
    CTextManager_SetCurrentFont(g_TextManager, 4);
    g_Objectives[g_ObjectiveCount].id = id;
    g_Objectives[g_ObjectiveCount].text = text;
    TextStr *str = CTextManager::getString(text, 0);
    if (str)
        SDKUtils_wrapString(str, lines, g_Hud_4e1ab8, '|');
    g_Objectives[g_ObjectiveCount].lines = lines[0];
    g_Objectives[g_ObjectiveCount].kind = kind;
    g_Objectives[g_ObjectiveCount].state = state;
    at.x = IntToFix(x);
    at.y = 0;
    at.z = IntToFix(z);
    world = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, at);
    fixed height = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &world, 0);
    world.y = height;
    g_Objectives[g_ObjectiveCount].at.x = world.x;
    g_Objectives[g_ObjectiveCount].at.y = world.y;
    g_Objectives[g_ObjectiveCount].at.z = ((fixed *)&world)[2];     // decides the order of the last two stores
    g_ObjectiveCount++;
    delete str;
}

void UtilEntity_Load_WayPoint(CStream *stream)
{
    struct { s16 id; u16 x, z, angle; s16 a, b; } record;
    stream->Read(&record, 12);
    s16 id = record.id;
    u16 x = record.x, z = record.z, angle = record.angle;
    s16 a = record.a, b = record.b;
    if (g_WaypointCount < 96) {
        s32 at = g_WaypointCount * 6;
        s32 world_x, world_z;
        world_z = IntToFix(z);
        world_x = IntToFix(x);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &world_x, &world_z);
        g_Waypoints[at] = id;
        g_Waypoints[at + 1] = world_x;
        g_Waypoints[at + 2] = world_z;
        g_Waypoints[at + 3] = IntToFix(angle);
        g_Waypoints[at + 4] = a;
        g_Waypoints[at + 5] = b;
        g_WaypointCount++;
    }
}

void UtilEntity_Update_Triggers()
{
    for (s32 i = 0, area = 0; i < g_Areas; area += 18, i++) {
        Area &a = ((Area *)g_AreaData)[i];
        switch (a.state) {
        case 0:
            if (a.inside < a.needed)
                a.state = 1;
            break;
        case 1:
            if (a.inside >= a.needed) {
                if (a.group > 0) {
                    for (s32 slot = 0; slot < 128; slot++) {
                        if (g_EntitySlotInUse[slot] == 1) {
                            CEntity *unit = Level_GetEntity(slot);
                            if (UtilEntity_IsTriggerUnit(area, unit) &&
                                UtilEntity_IsUnitInTrigger(area, unit, unit->position.x, unit->position.y, unit->position.z) &&
                                *(s32 *)((u8 *)unit + 0x1c) <= 0) {
                                *(s32 *)((u8 *)unit + 0x1c) = a.group;
                                break;
                            }
                        }
                    }
                }
                if (a.script >= 0)
                    StartScript(a.script, a.args[0], a.args[1], a.args[2], a.args[3]);
                a.state = a.repeat > 0 ? 2 : 0;
            }
            break;
        }
    }
}
