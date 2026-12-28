// One step of the rules: the clocks, the scripts, path search, the computer player and production.
#include "app.h"
#include "player.h"
#include "game.h"

u64 g_GameClock, g_FrameCounter;
u64 g_ScriptTimers[32];
s32 g_PlayerUnitCount, g_AiUnitCount;

void Level_UpdateOffTimes();
void UtilEntity_Update_Triggers();
void Script_RunEngine();
void Pathfinder_Update(u32 ms);
void Level_SolveTasks(u32 ms);

void Level_UpdateLevel(u32 ms)
{
    g_GameClock += ms;
    for (s32 i = 0; i < 32; i++)
        g_ScriptTimers[i] += ms;
    Level_UpdateOffTimes();
    UtilEntity_Update_Triggers();
    Script_RunEngine();
    Pathfinder_Update(ms);
    g_RedAlert3->GetOpponent()->Update();
    Level_SolveTasks(ms);
    g_PlayerUnitCount = 0;
    g_AiUnitCount = 0;
    g_FrameCounter++;
}
