// The script runners: up to 32 of them, each stepping through one of up to 320 scripts.
#include "script_ops.h"
#include "pfile.h"
#include "unit.h"

extern s32 g_PlayerMoney, g_PlayerEconomy, g_PlayerPowerUsed, g_AiMoney, g_AiPowerOutput, g_AiPowerUsed;
extern s32 g_MultiplayerFlag, g_PlayerUnitCap, g_AiUnitCap, g_PlayerFaction, g_AiFaction;
extern s32 g_PlayerUnitCount, g_AiUnitCount;
extern u64 g_ScriptTimers[], g_FrameCounter;
void CTerrainSceneNode_ConvertPositionBackwards(World *world, s32 *x, s32 *z);

u8 g_ScriptCount;                       // how many of the table are loaded
s16 *g_ScriptTable[320];
s16 g_ScriptMemory[256];
extern "C" void *_PMemCopy(void *to, const void *from, s32 size);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
s16 g_ScriptRunners[32][RUNNER_SIZE];

#define SCRIPT_OP(name) s32 name(s32 runner, s32 script, s32 pc)
SCRIPT_OP(ScriptInstructions_ExecDefineEntityObjective);
SCRIPT_OP(ScriptInstructions_ExecDefineGlobalObjective);
SCRIPT_OP(ScriptInstructions_ExecAddRegister);
SCRIPT_OP(ScriptInstructions_ExecAISuperWeapon);
SCRIPT_OP(ScriptInstructions_ExecBuildStructure);
SCRIPT_OP(ScriptInstructions_ExecSetCameraTo);
SCRIPT_OP(ScriptInstructions_ExecCameraZoom);
SCRIPT_OP(ScriptInstructions_ExecResetFlags);
SCRIPT_OP(ScriptInstructions_ExecSpawnEntity);
SCRIPT_OP(ScriptInstructions_ExecFireSuperWeapon);
SCRIPT_OP(ScriptInstructions_ExecGetPosXPosY);
SCRIPT_OP(ScriptInstructions_ExecSaveVariable);
SCRIPT_OP(ScriptInstructions_ExecGroupUnits);
SCRIPT_OP(ScriptOp_HudFingers);
SCRIPT_OP(ScriptOp_HudFingersMove);
SCRIPT_OP(ScriptOp_HudFingersMove3);
SCRIPT_OP(ScriptInstructions_ExecHandVisible);
SCRIPT_OP(ScriptInstructions_ExecHandSetPosTo);
SCRIPT_OP(ScriptInstructions_ExecSelectRegion);
SCRIPT_OP(ScriptOp_HudHintOff);
SCRIPT_OP(ScriptInstructions_ExecSelectButton);
SCRIPT_OP(ScriptInstructions_ExecEnterTutorial);
SCRIPT_OP(ScriptInstructions_ExecHandMoveTo);
SCRIPT_OP(ScriptInstructions_ExecShowRightMenu);
SCRIPT_OP(ScriptInstructions_ExecSetHandState);
SCRIPT_OP(ScriptInstructions_ExecKillScripts);
SCRIPT_OP(ScriptInstructions_ExecFadeInOut);
SCRIPT_OP(ScriptInstructions_ExecSaveLevel);
SCRIPT_OP(ScriptInstructions_ExecPopRegisters);
SCRIPT_OP(ScriptInstructions_ExecShowMessage);
SCRIPT_OP(ScriptInstructions_ExecStartMove);
SCRIPT_OP(ScriptInstructions_ExecSetAnim);
SCRIPT_OP(ScriptInstructions_ExecEndLevel);
SCRIPT_OP(ScriptInstructions_ExecSetUnitAnim);
SCRIPT_OP(ScriptInstructions_ExecStartSnow);
SCRIPT_OP(ScriptInstructions_ExecStopSnow);
SCRIPT_OP(ScriptInstructions_ExecStartCursorTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartMovementTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartAttackTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartBuildTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartGroupTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartTrainTutorial);
SCRIPT_OP(ScriptInstructions_ExecStartSelectTutorial);
SCRIPT_OP(ScriptInstructions_ExecFowDiscoverTiles);
SCRIPT_OP(ScriptInstructions_ExecStartAttackEntityTutorial);
SCRIPT_OP(ScriptInstructions_ExecSpawnAnimatedDecorator);
SCRIPT_OP(ScriptInstructions_ExecKillEntity);
SCRIPT_OP(ScriptInstructions_ExecRemoveUnitsFromGroup);
SCRIPT_OP(ScriptInstructions_ExecFowDiscoverPixels);
SCRIPT_OP(ScriptInstructions_ExecSaveMemory);
SCRIPT_OP(ScriptInstructions_ExecPushRegisters);
SCRIPT_OP(ScriptInstructions_ExecSelectGroup);
SCRIPT_OP(ScriptInstructions_ExecSelectUnits);
SCRIPT_OP(ScriptInstructions_ExecSetAIDefense);
SCRIPT_OP(ScriptInstructions_ExecSetAIScripting);
SCRIPT_OP(ScriptInstructions_ExecSetTriggerState);
SCRIPT_OP(ScriptInstructions_ExecSetCameraState);
SCRIPT_OP(ScriptInstructions_ExecSetCameraSpeed);
SCRIPT_OP(ScriptInstructions_ExecSetHudTimer);
SCRIPT_OP(ScriptInstructions_ExecSetEntDamage);
SCRIPT_OP(ScriptInstructions_ExecSetFlags);
SCRIPT_OP(ScriptInstructions_ExecSetGroupAction);
SCRIPT_OP(ScriptInstructions_ExecSetLowPower);
SCRIPT_OP(ScriptInstructions_ExecEndTutorial);
SCRIPT_OP(ScriptInstructions_ExecSaveState);
SCRIPT_OP(ScriptInstructions_ExecSetMemory);
SCRIPT_OP(ScriptInstructions_ExecUnitForceCrawl);
SCRIPT_OP(ScriptInstructions_ExecSetObjectiveLink);
SCRIPT_OP(ScriptInstructions_ExecSetObjectiveState);
SCRIPT_OP(ScriptInstructions_ExecSetPosition);
SCRIPT_OP(ScriptInstructions_ExecSetPrimary);
SCRIPT_OP(ScriptInstructions_ExecSetRegister);
SCRIPT_OP(ScriptInstructions_ExecSetRetreat);
SCRIPT_OP(ScriptInstructions_ExecSetUnitSpeed);
SCRIPT_OP(ScriptInstructions_ExecSetState);
SCRIPT_OP(ScriptInstructions_ExecSetSWFlag);
SCRIPT_OP(ScriptInstructions_ExecSetSWTimer);
SCRIPT_OP(ScriptInstructions_ExecSetVariable);
SCRIPT_OP(ScriptInstructions_ExecSpawnUnit);
SCRIPT_OP(ScriptInstructions_ExecStartAttack);
SCRIPT_OP(ScriptInstructions_ExecStartScript);
SCRIPT_OP(ScriptInstructions_ExecTestAreaBuildings);
SCRIPT_OP(ScriptInstructions_ExecTestTriggerState);
SCRIPT_OP(ScriptInstructions_ExecTestAreaUnits);
SCRIPT_OP(ScriptInstructions_ExecTestMemory);
SCRIPT_OP(ScriptInstructions_ExecTestNrBuildings);
SCRIPT_OP(ScriptInstructions_ExecTestNrGroupUnits);
SCRIPT_OP(ScriptInstructions_ExecTestNrUnits);
SCRIPT_OP(ScriptInstructions_ExecTestRandom);
SCRIPT_OP(ScriptInstructions_ExecTestRegister);
SCRIPT_OP(ScriptInstructions_ExecTestBuildingOffline);
SCRIPT_OP(ScriptInstructions_ExecTestState);
SCRIPT_OP(ScriptInstructions_ExecTestActiveTutorial);
SCRIPT_OP(ScriptInstructions_ExecTestVariable);
SCRIPT_OP(ScriptInstructions_ExecTrainUnit);
SCRIPT_OP(ScriptInstructions_ExecSetUnitAction);
SCRIPT_OP(ScriptInstructions_ExecWait);
SCRIPT_OP(ScriptInstructions_ExecWait2);
SCRIPT_OP(ScriptInstructions_ExecBlock);
SCRIPT_OP(ScriptInstructions_ExecBreak);
SCRIPT_OP(ScriptInstructions_ExecIf);
SCRIPT_OP(ScriptInstructions_ExecWhile);
s32 ScriptInstructions_ExecFollowEntity(s32 runner, s32 script, s32 pc, u8 keep_offset);

void Script_Scripts_Clean()
{
    for (s32 i = 0; i < 32; i++) {
        g_ScriptRunners[i][RUNNER_STATE] = 0;
        g_ScriptRunners[i][RUNNER_ID] = -1;
    }
}

s32 Script_GetScriptSource(s32 id)
{
    for (s32 i = 0; i < 320; i++)
        if (g_ScriptTable[i] && g_ScriptTable[i][0] == id)
            return i;
    return -1;
}

s32 Script_GetFreeSlot()
{
    for (s32 i = 0; i < 32; i++)
        if (g_ScriptRunners[i][RUNNER_STATE] == 0)
            return i;
    return -1;
}

s32 Script_StartScript(s32 id, s32 script, s32 a, s32 b, s32 c, s32 d)
{
    s32 runner = Script_GetFreeSlot();
    if (runner >= 0) {
        if (script >= 0) {
        g_ScriptRunners[runner][RUNNER_ID] = id;
        g_ScriptRunners[runner][RUNNER_SCRIPT] = script;
        g_ScriptRunners[runner][RUNNER_STATE] = 1;
        g_ScriptRunners[runner][RUNNER_PC] = 1;
        g_ScriptRunners[runner][RUNNER_RESULT] = 0;
        g_ScriptRunners[runner][RUNNER_REGISTERS] = a;
        g_ScriptRunners[runner][RUNNER_REGISTERS + 1] = b;
        g_ScriptRunners[runner][RUNNER_REGISTERS + 2] = c;
        g_ScriptRunners[runner][RUNNER_REGISTERS + 3] = d;
        }
    }
    return runner;
}

s32 StartScript(s32 id, s32 a, s32 b, s32 c, s32 d)
{
    if (id < 0)
        return -1;
    return Script_StartScript(id, (s16)Script_GetScriptSource(id), a, b, c, d);
}

static inline __attribute__((always_inline)) s32 RegisterValue(s32 runner, s32 operand)
{
    switch (operand) {
    case 15000:
        return g_ScriptRunners[runner][RUNNER_REGISTERS];
    case 15001:
        return g_ScriptRunners[runner][RUNNER_REGISTERS + 1];
    case 15002:
        return g_ScriptRunners[runner][RUNNER_REGISTERS + 2];
    case 15003:
        return g_ScriptRunners[runner][RUNNER_REGISTERS + 3];
    }
    return operand;
}

s32 Script_GetRegistryValue(s32 runner, s32 operand)
{
    return RegisterValue(runner, operand);
}

s32 StartAiScript(s32 id, s32 a, s32 b, s32 c, s32 d)
{
    if (id < 0)
        return -1;
    s32 runner = Script_StartScript(id, Script_GetScriptSource(id), a, b, c, d);
    // Written even when no runner was free.
    g_ScriptRunners[runner][RUNNER_STATE] = 4;
    return runner;
}

// Reads the runners and the script memory back from a save,
void Script_LoadScriptMembersFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    _PMemCopy(g_ScriptRunners, buffer, sizeof g_ScriptRunners);
    _PMemCopy(g_ScriptMemory, buffer + sizeof g_ScriptRunners, sizeof g_ScriptMemory);
}

// and writes them, returning the checksum carried on.
u16 Script_SaveScriptMembersToFile(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *end = (u8 *)_PMemCopy(buffer, g_ScriptRunners, sizeof g_ScriptRunners);
    end = (u8 *)_PMemCopy(end, g_ScriptMemory, sizeof g_ScriptMemory);
    s32 length = end - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

s32 Script_SpawnEntity(s32 id, s32 type, s32 unused)
{
    if (type >= 0) {
        CEntity *entity = Level_SpawnEntity(type, 0);
        if (entity) {
            if (id >= 0)
                entity->id = id;
            return entity->id;
        }
    }
    return -1;
}

s32 Script_ExecuteInstruction(s32 runner, s32 script, s32 pc)
{
    if (g_Hud->script_stopped)
        return pc;
    switch (g_ScriptTable[script][pc]) {
    case 0:
        pc = ScriptInstructions_ExecBlock(runner, script, pc);
        break;
    case 1:
        pc = ScriptInstructions_ExecIf(runner, script, pc);
        break;
    case 2:
        pc = ScriptInstructions_ExecWhile(runner, script, pc);
        break;
    case 10:
        pc = ScriptInstructions_ExecSetAnim(runner, script, pc);
        break;
    case 12:
        pc = ScriptInstructions_ExecSetPosition(runner, script, pc);
        break;
    case 13:
        pc = ScriptInstructions_ExecSpawnEntity(runner, script, pc);
        break;
    case 14:
        pc = ScriptInstructions_ExecKillEntity(runner, script, pc);
        break;
    case 177:
        pc = ScriptInstructions_ExecSetUnitSpeed(runner, script, pc);
        break;
    case 179:
        pc = ScriptInstructions_ExecSetEntDamage(runner, script, pc);
        break;
    case 19:
        pc = ScriptInstructions_ExecSetFlags(runner, script, pc);
        break;
    case 20:
        pc = ScriptInstructions_ExecResetFlags(runner, script, pc);
        break;
    case 52:
        pc = ScriptInstructions_ExecBreak(runner, script, pc);
        break;
    case 31:
        pc = ScriptInstructions_ExecTestVariable(runner, script, pc);
        break;
    case 32:
        pc = ScriptInstructions_ExecSetVariable(runner, script, pc);
        break;
    case 33:
        pc = ScriptInstructions_ExecTestRegister(runner, script, pc);
        break;
    case 34:
        pc = ScriptInstructions_ExecSetRegister(runner, script, pc);
        break;
    case 35:
        // No break and the result is dropped: the test falls into the setter.
        ScriptInstructions_ExecTestState(runner, script, pc);
    case 36:
        pc = ScriptInstructions_ExecSetState(runner, script, pc);
        break;
    case 37:
        pc = ScriptInstructions_ExecAddRegister(runner, script, pc);
        break;
    case 38:
        pc = ScriptInstructions_ExecSaveVariable(runner, script, pc);
        break;
    case 40:
        pc = ScriptInstructions_ExecWait(runner, script, pc);
        break;
    case 155:
        pc = ScriptInstructions_ExecWait2(runner, script, pc);
        break;
    case 41:
        pc = ScriptInstructions_ExecStartScript(runner, script, pc);
        break;
    case 45:
        pc = ScriptInstructions_ExecTestMemory(runner, script, pc);
        break;
    case 46:
        pc = ScriptInstructions_ExecSetMemory(runner, script, pc);
        break;
    case 47:
        pc = ScriptInstructions_ExecSaveMemory(runner, script, pc);
        break;
    case 48:
        pc = ScriptInstructions_ExecKillScripts(runner, script, pc);
        break;
    case 100:
        pc = ScriptInstructions_ExecSpawnUnit(runner, script, pc);
        break;
    case 110:
        pc = ScriptInstructions_ExecStartMove(runner, script, pc);
        break;
    case 127:
        pc = ScriptInstructions_ExecSetAIDefense(runner, script, pc);
        break;
    case 128:
        pc = ScriptInstructions_ExecSetAIScripting(runner, script, pc);
        break;
    case 131:
        pc = ScriptInstructions_ExecSetUnitAction(runner, script, pc);
        break;
    case 143:
        pc = ScriptInstructions_ExecSetGroupAction(runner, script, pc);
        break;
    case 106:
        pc = ScriptInstructions_ExecStartAttack(runner, script, pc);
        break;
    case 102:
        pc = ScriptInstructions_ExecGroupUnits(runner, script, pc);
        break;
    case 109:
        pc = ScriptInstructions_ExecSetCameraTo(runner, script, pc);
        break;
    case 108:
        pc = ScriptInstructions_ExecTestRandom(runner, script, pc);
        break;
    case 103:
        pc = ScriptInstructions_ExecTestNrUnits(runner, script, pc);
        break;
    case 105:
        pc = ScriptInstructions_ExecTrainUnit(runner, script, pc);
        break;
    case 147:
        pc = ScriptInstructions_ExecStartSnow(runner, script, pc);
        break;
    case 148:
        pc = ScriptInstructions_ExecStopSnow(runner, script, pc);
        break;
    case 132:
        pc = ScriptInstructions_ExecSetUnitAnim(runner, script, pc);
        break;
    case 125:
        pc = ScriptInstructions_ExecFowDiscoverPixels(runner, script, pc);
        break;
    case 135:
        pc = ScriptInstructions_ExecUnitForceCrawl(runner, script, pc);
        break;
    case 111:
        pc = ScriptInstructions_ExecShowMessage(runner, script, pc);
        break;
    case 15:
        pc = ScriptInstructions_ExecFollowEntity(runner, script, pc, 0);
        break;
    case 141:
        pc = ScriptInstructions_ExecSetCameraState(runner, script, pc);
        break;
    case 142:
        pc = ScriptInstructions_ExecSetTriggerState(runner, script, pc);
        break;
    case 126:
        pc = ScriptInstructions_ExecTestTriggerState(runner, script, pc);
        break;
    case 101:
        pc = ScriptInstructions_ExecSelectUnits(runner, script, pc);
        break;
    case 150:
        pc = ScriptInstructions_ExecDefineEntityObjective(runner, script, pc);
        break;
    case 151:
        pc = ScriptInstructions_ExecDefineGlobalObjective(runner, script, pc);
        break;
    case 112:
        pc = ScriptInstructions_ExecStartCursorTutorial(runner, script, pc);
        break;
    case 113:
        pc = ScriptInstructions_ExecStartMovementTutorial(runner, script, pc);
        break;
    case 114:
        pc = ScriptInstructions_ExecStartAttackTutorial(runner, script, pc);
        break;
    case 115:
        pc = ScriptInstructions_ExecStartBuildTutorial(runner, script, pc);
        break;
    case 116:
        pc = ScriptInstructions_ExecStartGroupTutorial(runner, script, pc);
        break;
    case 117:
        pc = ScriptInstructions_ExecStartTrainTutorial(runner, script, pc);
        break;
    case 118:
        pc = ScriptInstructions_ExecStartSelectTutorial(runner, script, pc);
        break;
    case 120:
        pc = ScriptInstructions_ExecTestActiveTutorial(runner, script, pc);
        break;
    case 122:
        pc = ScriptInstructions_ExecEndTutorial(runner, script, pc);
        break;
    case 104:
        pc = ScriptInstructions_ExecTestNrBuildings(runner, script, pc);
        break;
    case 153:
        pc = ScriptInstructions_ExecStartAttackEntityTutorial(runner, script, pc);
        break;
    case 154:
        pc = ScriptInstructions_ExecSpawnAnimatedDecorator(runner, script, pc);
        break;
    case 124:
        pc = ScriptInstructions_ExecFowDiscoverTiles(runner, script, pc);
        break;
    case 123:
        pc = ScriptInstructions_ExecTestBuildingOffline(runner, script, pc);
        break;
    case 129:
        pc = ScriptInstructions_ExecFireSuperWeapon(runner, script, pc);
        break;
    case 107:
        pc = ScriptInstructions_ExecEndLevel(runner, script, pc);
        break;
    case 139:
        pc = ScriptInstructions_ExecBuildStructure(runner, script, pc);
        break;
    case 165:
        pc = ScriptInstructions_ExecSelectGroup(runner, script, pc);
        break;
    case 136:
        pc = ScriptInstructions_ExecAISuperWeapon(runner, script, pc);
        break;
    case 145:
        pc = ScriptInstructions_ExecTestAreaBuildings(runner, script, pc);
        break;
    case 144:
        pc = ScriptInstructions_ExecTestAreaUnits(runner, script, pc);
        break;
    case 152:
        pc = ScriptInstructions_ExecSetObjectiveState(runner, script, pc);
        break;
    case 156:
        pc = ScriptInstructions_ExecEnterTutorial(runner, script, pc);
        break;
    case 157:
        pc = ScriptInstructions_ExecSelectButton(runner, script, pc);
        break;
    case 158:
        pc = ScriptInstructions_ExecSelectRegion(runner, script, pc);
        break;
    case 184:
        pc = ScriptOp_HudFingers(runner, script, pc);
        break;
    case 185:
        pc = ScriptOp_HudHintOff(runner, script, pc);
        break;
    case 159:
        pc = ScriptInstructions_ExecRemoveUnitsFromGroup(runner, script, pc);
        break;
    case 160:
        pc = ScriptInstructions_ExecSetPrimary(runner, script, pc);
        break;
    case 149:
        pc = ScriptInstructions_ExecSetCameraSpeed(runner, script, pc);
        break;
    case 161:
        pc = ScriptInstructions_ExecShowRightMenu(runner, script, pc);
        break;
    case 162:
        pc = ScriptInstructions_ExecSetLowPower(runner, script, pc);
        break;
    case 163:
        pc = ScriptInstructions_ExecFollowEntity(runner, script, pc, 1);
        break;
    case 164:
        pc = ScriptInstructions_ExecCameraZoom(runner, script, pc);
        break;
    case 166:
        pc = ScriptInstructions_ExecFadeInOut(runner, script, pc);
        break;
    case 167:
        pc = ScriptInstructions_ExecTestNrGroupUnits(runner, script, pc);
        break;
    case 168:
        pc = ScriptInstructions_ExecGetPosXPosY(runner, script, pc);
        break;
    case 169:
        pc = ScriptInstructions_ExecPushRegisters(runner, script, pc);
        break;
    case 170:
        pc = ScriptInstructions_ExecPopRegisters(runner, script, pc);
        break;
    case 171:
        pc = ScriptInstructions_ExecHandVisible(runner, script, pc);
        break;
    case 172:
        pc = ScriptInstructions_ExecHandSetPosTo(runner, script, pc);
        break;
    case 173:
        pc = ScriptInstructions_ExecHandMoveTo(runner, script, pc);
        break;
    case 174:
        pc = ScriptInstructions_ExecSetHandState(runner, script, pc);
        break;
    case 175:
        pc = ScriptInstructions_ExecSaveLevel(runner, script, pc);
        break;
    case 176:
        pc = ScriptInstructions_ExecSetRetreat(runner, script, pc);
        break;
    case 178:
        pc = ScriptInstructions_ExecSetHudTimer(runner, script, pc);
        break;
    case 180:
        pc = ScriptInstructions_ExecSetSWFlag(runner, script, pc);
        break;
    case 181:
        pc = ScriptInstructions_ExecSetSWTimer(runner, script, pc);
        break;
    case 182:
        pc = ScriptInstructions_ExecSetObjectiveLink(runner, script, pc);
        break;
    case 183:
        pc = ScriptInstructions_ExecSaveState(runner, script, pc);
        break;
    case 186:
        pc = ScriptOp_HudFingersMove3(runner, script, pc);
        break;
    case 187:
        pc = ScriptOp_HudFingersMove(runner, script, pc);
        break;

    default:
        pc = 0;
        break;
    }
    return pc;
}

s32 Script_RunScript(s32 runner)
{
    s32 pc = g_ScriptRunners[runner][RUNNER_PC];
    if (pc == -1) {
        g_ScriptRunners[runner][RUNNER_STATE] = 0;
        g_ScriptRunners[runner][RUNNER_ID] = pc;
    } else {
        s32 script = g_ScriptRunners[runner][RUNNER_SCRIPT];
        s32 word = g_ScriptTable[script][pc];
        if (word == -1) {
            g_ScriptRunners[runner][RUNNER_STATE] = 0;
            g_ScriptRunners[runner][RUNNER_ID] = word;
        } else {
            g_ScriptRunners[runner][RUNNER_PC] = Script_ExecuteInstruction(runner, script, pc);
            return 1;
        }
    }
    return 0;
}

void Script_RunEngine()
{
    for (s32 i = 0; i < 32; i++)
        if (g_ScriptRunners[i][RUNNER_STATE] == 1)
            Script_RunScript(i);
}

void Script_LoadScript(CStream *file, s32 script, s32 words)
{
    g_ScriptTable[script] = new s16[words + 1];
    for (s32 i = 0; i < words; i++)
        file->Read(g_ScriptTable[script] + i, 2);
    g_ScriptTable[script][words] = -1;
    g_ScriptCount++;
}

// every script the level names
void Script_LoadScripts()
{
    for (s32 i = 0; i < g_CurrentLevelInfo->script_count; i++) {
        PFile file;
        file.Open(g_CurrentLevelInfo->script_files[i], 1);
        Script_LoadScript((CStream *)&file, i, (s32)file.Size() >> 1);
        file.Close();
    }
}

void Script_Scripts_Release()
{
    for (s32 i = 0; i < (s8)g_ScriptCount; i++) {
        if (g_ScriptTable[i])
            delete[] g_ScriptTable[i];
        g_ScriptTable[i] = 0;
    }
    g_ScriptCount = 0;
}

void ResetScriptRunners()
{
    g_ScriptCount = 0;
    for (s32 i = 0; i < 320; i++)
        g_ScriptTable[i] = 0;
    for (s32 i = 0; i < 32; i++) {
        s16 *runner = g_ScriptRunners[i];
        runner[RUNNER_STATE] = 0;
        runner[RUNNER_ID] = -1;
        runner[RUNNER_SCRIPT] = 0;
        runner[RUNNER_PC] = 0;
        runner[RUNNER_RESULT] = 0;
        runner[RUNNER_REGISTERS] = 0;
        runner[RUNNER_REGISTERS + 1] = 0;
        runner[RUNNER_REGISTERS + 2] = 0;
        runner[RUNNER_REGISTERS + 3] = 0;
        runner[RUNNER_9] = 0;
    }
    _PMemSet(g_ScriptMemory, 0, 256);
}

void KillScripts(s32 id)
{
    for (s32 i = 0; i < 32; i++) {
        if (g_ScriptRunners[i][RUNNER_ID] == id) {
            g_ScriptRunners[i][RUNNER_STATE] = 0;
            g_ScriptRunners[i][RUNNER_ID] = -1;
        }
    }
}

// Entity variables: what script commands read and write of one entity, by number; the higher numbers are
// the game's own counters, and 15000 to 15003 the runner's registers.
struct ScriptVarUnit {
    u8 pad_0[0x2c];
    s32 field_2c;                       // variable 5
    u8 pad_30[0x120 - 0x30];
    s32 hit_points, max_hit_points;     // 0x120
    u8 pad_128[0x150 - 0x128];
    s8 field_150;                       // variable 9
};
struct ScriptVarBuilding {
    u8 pad_0[0xc4];
    void *main_instance;                // 0xc4
    u8 pad_c8[0x154 - 0xc8];
    s32 hit_points;                     // 0x154
    u8 pad_158[0x15c - 0x158];
    s32 max_hit_points;                 // 0x15c
};
class ScriptVarEntity : public CEntity {
public:
    virtual void v158();
    virtual void v15c();
};

void Script_SetVariabile(s32 runner, s32 id, s32 variable, s32 value)
{
    id = RegisterValue(runner, id);
    variable = RegisterValue(runner, variable);
    value = RegisterValue(runner, value);
    CEntity *entity;
    switch (variable) {
    case 1:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            if (entity->kind == CLASS_UNIT)
                entity->SetState(value);
            else if (entity->kind == CLASS_BUILDING)
                entity->SetState(value);
            else if (entity->kind != 8)
                entity->status = value;
        }
        break;
    case 2:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            s32 at[2];
            at[0] = IntToFix(value);
            at[1] = 0;
            CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &at[0], &at[1]);
            entity->SetPosition(at[0], entity->position.y, entity->position.z);
        }
        break;
    case 3:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            s32 at[2];
            at[0] = 0;
            at[1] = IntToFix(value);
            CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &at[0], &at[1]);
            entity->SetPosition(entity->position.x, entity->position.y, at[1]);
        }
        break;
    case 8:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            if (entity->kind == CLASS_BUILDING) {
                ((ScriptVarBuilding *)entity)->hit_points = value;
            } else if (entity->kind == CLASS_UNIT) {
                ScriptVarUnit *unit = (ScriptVarUnit *)entity;
                unit->hit_points = value;
                if (value > unit->max_hit_points)
                    unit->max_hit_points = value;
            }
        }
        break;
    case 13:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            if (entity->kind == CLASS_BUILDING) {
                ScriptVarBuilding *building = (ScriptVarBuilding *)entity;
                building->max_hit_points = value;
                if (value < building->hit_points)
                    building->hit_points = value;
            } else if (entity->kind == CLASS_UNIT) {
                ScriptVarUnit *unit = (ScriptVarUnit *)entity;
                unit->max_hit_points = value;
                if (value < unit->hit_points)
                    unit->hit_points = value;
            }
        }
        break;
    case 4:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            entity->octant = value;
        break;
    case 9:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            ((ScriptVarUnit *)entity)->field_150 = value;
        break;
    case 107:
        cHUD_SetState(g_Hud, value);
        break;
    case 15000:
        g_ScriptRunners[runner][RUNNER_REGISTERS] = value;
        break;
    case 15001:
        g_ScriptRunners[runner][RUNNER_REGISTERS + 1] = value;
        break;
    case 15002:
        g_ScriptRunners[runner][RUNNER_REGISTERS + 2] = value;
        break;
    case 15003:
        g_ScriptRunners[runner][RUNNER_REGISTERS + 3] = value;
        break;
    case 100:
        g_PlayerMoney = value;
        break;
    case 106:
        g_ScriptTimers[id < 0 ? 0 : id] = value * 1000;
        break;
    case 10:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            entity->SetFaction(value);
            if (entity->kind == CLASS_BUILDING)
                ((CBuilding *)entity)->SetAnim(
                    *(s32 *)((u8 *)((ScriptVarBuilding *)entity)->main_instance + 100), 1);
        }
        break;
    case 7:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            s32 kind = entity->kind;
            if (kind == CLASS_BUILDING) {
                ((CBuilding *)entity)->ChangeAllegiance(value);
            } else if (kind == CLASS_UNIT) {
                Level_DecEntityNo(kind, entity->type, entity->GetAllegiance(), entity->GetGroup());
                Level_IncEntityNo(kind, entity->type, value, entity->GetGroup());
                u8 group = entity->GetGroup();
                if (entity->GetAllegiance() == 0) {
                    g_PlayerUnitCount--;
                    Squad_RemoveUnit((CUnit *)entity);
                }
                if (entity->GetAllegiance() == 1)
                    g_AiUnitCount--;
                if (entity->GetGroup() > 0) {
                    entity->GetGroup();
                    if (entity->GetAllegiance() == 1) {
                        s32 old = entity->GetGroup();
                        if (Opponent()->groups[old].count > 0)
                            Opponent()->groups[old].count--;
                    }
                }
                // No hit points while the areas are recounted, so that the unit is not counted twice.
                s32 hit_points = ((ScriptVarUnit *)entity)->hit_points;
                ((ScriptVarUnit *)entity)->hit_points = 0;
                UtilEntity_CheckTriggers(entity, entity->position.x, entity->position.y, entity->position.z);
                entity->SetAllegiance(value);
                ((CUnit *)entity)->ChangeAllegiance(value);
                ((ScriptVarUnit *)entity)->hit_points = hit_points;
                if (entity->GetAllegiance() == 0) {
                    g_PlayerUnitCount++;
                    Level_Group_Add((CUnit *)entity, (s8)group);
                }
                if (entity->GetAllegiance() == 1)
                    g_AiUnitCount++;
                UtilEntity_CheckTriggers(entity, entity->position.x, entity->position.y, entity->position.z);
                ((ScriptVarEntity *)entity)->v15c();
            }
        }
        break;
    }
}

s32 Script_GetVariabile(s32 runner, s32 id, s32 variable)
{
    id = RegisterValue(runner, id);
    CEntity *entity;
    switch (variable) {
    case 12:
        return *(s32 *)((u8 *)g_RedAlert3 + 0x11c);
    case 11:
        return g_MultiplayerFlag;
    case 1:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            return entity->status;
        return 0;
    case 2:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            s32 x = entity->position.x;
            s32 z = entity->position.z;
            CTerrainSceneNode_ConvertPositionBackwards(CSceneManager::GetInstance()->world, &x, &z);
            return x / 0x10000;
        }
        return 0;
    case 3:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            s32 x = entity->position.x;
            s32 z = entity->position.z;
            CTerrainSceneNode_ConvertPositionBackwards(CSceneManager::GetInstance()->world, &x, &z);
            return z / 0x10000;
        }
        return 0;
    case 4:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            return entity->octant;
        return 0;
    case 5:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            return ((ScriptVarUnit *)entity)->field_2c;
        return 0;
    case 10:
        entity = Level_GetEntityById(-1, id);
        if (entity)
            return entity->GetFaction();
        return 0;
    case 7:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            if (entity->kind == CLASS_BUILDING)
                return entity->owner;
            if (entity->kind != CLASS_UNIT)
                return 2;
            return entity->GetAllegiance();
        }
        return 0;
    case 8:
        entity = Level_GetEntityById(-1, id);
        if (entity) {
            if (entity->kind == CLASS_BUILDING)
                return ((ScriptVarBuilding *)entity)->hit_points;
            if (entity->kind == CLASS_UNIT)
                return ((ScriptVarUnit *)entity)->hit_points;
        }
        return 0;
    case 9:
        entity = Level_GetEntityById(-1, id);
        if (entity && entity->kind == CLASS_UNIT)
            return ((ScriptVarUnit *)entity)->field_150;
        return 0;
    case 100:
        return g_PlayerMoney;
    case 101:
        return g_PlayerEconomy;
    case 102:
        return g_PlayerEconomy - g_PlayerPowerUsed;
    case 103:
        return g_AiMoney;
    case 104:
        return g_AiPowerOutput;
    case 105:
        return g_AiPowerOutput - g_AiPowerUsed;
    case 106:
        return g_ScriptTimers[id < 0 ? 0 : id] / 1000;
    case 108:
        return g_PlayerUnitCap;
    case 109:
        return g_AiUnitCap;
    case 111:
        return g_FrameCounter / 60;
    case 107:
        return *(s32 *)((u8 *)g_Hud + 0x218);
    case 119:
        return g_PlayerFaction;
    case 120:
        return g_AiFaction;
    default: {
        // A register number here reads as that register's value; anything else as nothing.
        s32 value = RegisterValue(runner, variable);
        if (value == variable)
            return 0;
        return value;
    }
    }
}
