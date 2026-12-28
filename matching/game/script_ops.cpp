// The script commands. Each takes the runner, the script and the position of its opcode, and returns the position of the
// next one.
#include "script_ops.h"

static inline __attribute__((always_inline)) s32 NextWord(s32 script, s32 &pc)
{
    return g_ScriptTable[script][++pc];
}
// The six comparisons of the test commands.
static inline __attribute__((always_inline)) bool Compare(s32 a, s32 b, s32 test)
{
    return (test == 0 && a == b) || (test == 1 && a != b) || (test == 2 && a > b) || (test == 3 && a < b) ||
        (test == 4 && a >= b) || (test == 5 && a <= b);
}
static inline __attribute__((always_inline)) void SetResult(s32 runner, bool result)
{
    if (result)
        g_ScriptRunners[runner][RUNNER_RESULT] = 1;
    else
        g_ScriptRunners[runner][RUNNER_RESULT] = 0;
}
static inline __attribute__((always_inline)) void SetRegister(s32 runner, s32 operand, s32 value)
{
    g_ScriptRunners[runner][RUNNER_REGISTERS + operand - 15000] = value;
}

s32 ScriptInstructions_ExecBreak(s32 runner, s32 script, s32 pc)
{
    return -1;
}

s32 ScriptInstructions_ExecStartSnow(s32 runner, s32 script, s32 pc)
{
    return pc + 1;
}

s32 ScriptInstructions_ExecStopSnow(s32 runner, s32 script, s32 pc)
{
    return pc + 1;
}

s32 ScriptInstructions_ExecPushRegisters(s32 runner, s32 script, s32 pc)
{
    g_ScriptMemory[38] = g_ScriptRunners[runner][RUNNER_REGISTERS];
    g_ScriptMemory[39] = g_ScriptRunners[runner][RUNNER_REGISTERS + 1];
    g_ScriptMemory[40] = g_ScriptRunners[runner][RUNNER_REGISTERS + 2];
    g_ScriptMemory[41] = g_ScriptRunners[runner][RUNNER_REGISTERS + 3];
    return pc + 1;
}

s32 ScriptInstructions_ExecPopRegisters(s32 runner, s32 script, s32 pc)
{
    g_ScriptRunners[runner][RUNNER_REGISTERS] = g_ScriptMemory[38];
    g_ScriptRunners[runner][RUNNER_REGISTERS + 1] = g_ScriptMemory[39];
    g_ScriptRunners[runner][RUNNER_REGISTERS + 2] = g_ScriptMemory[40];
    g_ScriptRunners[runner][RUNNER_REGISTERS + 3] = g_ScriptMemory[41];
    return pc + 1;
}

s32 ScriptInstructions_ExecSetSWFlag(s32 runner, s32 script, s32 pc)
{
    s32 value = Script_GetRegistryValue(runner, NextWord(script, pc));
    g_CurrentLevelInfo->super_weapons_restricted = value;
    return pc + 1;
}

s32 ScriptInstructions_ExecSetHudTimer(s32 runner, s32 script, s32 pc)
{
    s32 seconds = Script_GetRegistryValue(runner, NextWord(script, pc));
    ((ScriptSelectionTimes *)g_SelectionManager)->countdown_ms = seconds * 1000;
    return pc + 1;
}

s32 ScriptInstructions_ExecSetCameraSpeed(s32 runner, s32 script, s32 pc)
{
    g_ScriptCameraSpeed = Script_GetRegistryValue(runner, NextWord(script, pc));
    return pc + 1;
}

s32 ScriptInstructions_ExecTestBuildingOffline(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 owner = NextWord(script, pc);
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    SetResult(runner, g_SabotageFrames[owner][type] > 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecFowDiscoverTiles(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    Script_GetRegistryValue(runner, code[pc++]);
    Script_GetRegistryValue(runner, code[pc++]);
    Script_GetRegistryValue(runner, code[pc++]);
    Script_GetRegistryValue(runner, code[pc++]);
    return pc;
}

s32 ScriptInstructions_ExecSpawnAnimatedDecorator(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    s32 f = NextWord(script, pc);
    s32 g = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    e = Script_GetRegistryValue(runner, e);
    f = Script_GetRegistryValue(runner, f);
    g = Script_GetRegistryValue(runner, g);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartAttackEntityTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    return pc + 1;
}

s32 ScriptInstructions_ExecTestActiveTutorial(s32 runner, s32 script, s32 pc)
{
    Script_GetRegistryValue(runner, NextWord(script, pc));
    g_ScriptRunners[runner][RUNNER_RESULT] = 1;
    return pc + 1;
}

s32 ScriptInstructions_ExecStartSelectTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartTrainTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    e = Script_GetRegistryValue(runner, e);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartGroupTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartBuildTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartAttackTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartMovementTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecStartCursorTutorial(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    return pc + 1;
}

s32 ScriptInstructions_ExecSelectUnits(s32 runner, s32 script, s32 pc)
{
    pc++;
    s32 type = g_ScriptTable[script][pc++];
    s32 owner = g_ScriptTable[script][pc++];
    s32 on = g_ScriptTable[script][pc++];
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    on = Script_GetRegistryValue(runner, on);
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CEntity *unit = g_EntityPool[i];
        // with a type given, the owner does not count
        if (((owner < 0 || owner == unit->GetAllegiance()) && type < 0) || type == unit->type) {
            if (on > 0)
                unit->SetSelected(true);
            else
                unit->SetSelected(false);
            g_ActiveSquad = 0;
        }
    }
    if (on <= 0) {
        for (s32 i = 0; i < 128; i++) {
            if (g_EntitySlotInUse[i] == 1) {
                CEntity *unit = g_EntityPool[i];
                if (unit->GetAllegiance() == 0)
                    unit->IsSelected();
            }
        }
    }
    return pc;
}

s32 ScriptInstructions_ExecTestTriggerState(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 state = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    state = Script_GetRegistryValue(runner, state);
    g_ScriptRunners[runner][RUNNER_RESULT] = 0;
    for (s32 i = 0, at = 0; i < g_Areas; at += 18, i++) {
        if (id == g_AreaData[at + 4]) {
            if (state == g_AreaData[at + 5])
                g_ScriptRunners[runner][RUNNER_RESULT] = 1;
            break;
        }
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecSetTriggerState(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 state = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    state = Script_GetRegistryValue(runner, state);
    for (s32 i = 0, at = 0; i < g_Areas; at += 18, i++) {
        if (id == g_AreaData[at + 4]) {
            g_AreaData[at + 5] = state;
            break;
        }
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecTestNrUnits(s32 runner, s32 script, s32 pc)
{
    pc++;
    s32 type = g_ScriptTable[script][pc++];
    s32 owner = g_ScriptTable[script][pc++];
    s32 number = g_ScriptTable[script][pc++];
    s32 test = g_ScriptTable[script][pc++];
    number = Script_GetRegistryValue(runner, number);
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    number = Script_GetRegistryValue(runner, number);
    s32 count = 0;
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            if (type >= 0) {
                if (type == g_EntityPool[i]->GetSubType()) {
                    if (owner >= 0) {
                        if (owner == g_EntityPool[i]->GetAllegiance())
                            count++;
                    } else {
                        count++;
                    }
                }
            } else if (owner == g_EntityPool[i]->GetAllegiance()) {
                count++;
            }
        }
    }
    SetResult(runner, Compare(number, count, test));
    return pc;
}

s32 ScriptInstructions_ExecAddRegister(s32 runner, s32 script, s32 pc)
{
    s32 to = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    value = Script_GetRegistryValue(runner, value);
    g_ScriptRunners[runner][RUNNER_REGISTERS + to - 15000] += value;
    return pc + 1;
}

s32 ScriptInstructions_ExecSaveMemory(s32 runner, s32 script, s32 pc)
{
    s32 from = NextWord(script, pc);
    s32 to = NextWord(script, pc);
    from = Script_GetRegistryValue(runner, from);
    SetRegister(runner, to, g_ScriptMemory[from]);
    return pc + 1;
}

s32 ScriptInstructions_ExecTestMemory(s32 runner, s32 script, s32 pc)
{
    s32 index = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    index = Script_GetRegistryValue(runner, index);
    value = Script_GetRegistryValue(runner, value);
    SetResult(runner, value == g_ScriptMemory[index]);
    return pc + 1;
}

s32 ScriptInstructions_ExecSetRegister(s32 runner, s32 script, s32 pc)
{
    s32 to = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    SetRegister(runner, to, Script_GetRegistryValue(runner, value));
    return pc + 1;
}

s32 ScriptInstructions_ExecTestRegister(s32 runner, s32 script, s32 pc)
{
    s32 b = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    SetResult(runner, Compare(a, b, test));
    return pc + 1;
}

s32 ScriptInstructions_ExecSetMemory(s32 runner, s32 script, s32 pc)
{
    s32 index = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    index = Script_GetRegistryValue(runner, index);
    g_ScriptMemory[index] = Script_GetRegistryValue(runner, value);
    return pc + 1;
}

s32 ScriptInstructions_ExecWait(s32 runner, s32 script, s32 pc)
{
    s32 at = pc + 1;
    s32 frames = Script_GetRegistryValue(runner, g_ScriptTable[script][at]);
    s32 left = g_ScriptRunners[runner][RUNNER_RESULT];
    if (left >= 0)
        left = -frames;
    left++;
    s32 next;
    if (left >= 0) {
        next = at + 1;
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
    } else {
        next = pc;
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
    }
    return next;
}

s32 ScriptInstructions_ExecTestNrGroupUnits(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 type = Script_GetRegistryValue(runner, code[pc++]);
    s32 owner = Script_GetRegistryValue(runner, code[pc++]);
    s32 group = Script_GetRegistryValue(runner, code[pc++]);
    s32 number = Script_GetRegistryValue(runner, code[pc++]);
    s32 test = Script_GetRegistryValue(runner, code[pc++]);
    s32 count;
    if (group < 0) {
        count = 0;
    } else if (type >= 0) {
        count = EntityCount_Get(CLASS_UNIT, type, owner, group);
    } else {
        count = 0;
        for (s32 i = 0; i < 39; i++)
            count += EntityCount_Get(CLASS_UNIT, i, owner, group);
    }
    SetResult(runner, Compare(number, count, test));
    return pc;
}

s32 ScriptInstructions_ExecTestNrBuildings(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 owner = NextWord(script, pc);
    s32 number = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    number = Script_GetRegistryValue(runner, number);
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    number = Script_GetRegistryValue(runner, number);
    s32 count;
    if (type >= 0) {
        count = EntityCount_Get(CLASS_BUILDING, type, owner, 0);
    } else {
        count = 0;
        for (s32 i = 0; i < 17; i++)
            count += EntityCount_Get(CLASS_BUILDING, i, owner, 0);
    }
    SetResult(runner, Compare(number, count, test));
    return pc + 1;
}

s32 ScriptInstructions_ExecSetLowPower(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = Script_GetRegistryValue(runner, code[pc++]);
    s32 on = Script_GetRegistryValue(runner, code[pc++]);
    ScriptStructure *building = (ScriptStructure *)Level_GetEntityById(-1, id);
    if (building && building->hit_points > 0) {
        building->held = on != 0;
        if (building->status == 2)
            building->SetState(1);
    }
    return pc;
}

// The original passes the second word where the runner belongs: a register as the second operand reads another runner's.
s32 ScriptInstructions_ExecSetPrimary(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 on = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    on = Script_GetRegistryValue(on, on);
    ScriptStructure *building = (ScriptStructure *)Level_GetEntityById(-1, id);
    if (building && building->kind == CLASS_BUILDING)
        building->SetPrimary(on != 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecResetFlags(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    u16 mask_operand = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    s32 mask = Script_GetRegistryValue(runner, mask_operand);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity)
        entity->flags &= ~mask;
    return pc + 1;
}

s32 ScriptInstructions_ExecSetFlags(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    u16 mask_operand = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    s32 mask = Script_GetRegistryValue(runner, mask_operand);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity) {
        entity->flags |= mask;
        if (entity->kind == CLASS_UNIT && (mask & FLAG_NOT_SELECTABLE))
            entity->SetSelected(false);
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecTestState(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = Script_GetRegistryValue(runner, code[pc++]);
    s32 status = Script_GetRegistryValue(runner, code[pc++]);
    CEntity *entity = Level_GetEntityById(-1, id);
    SetResult(runner, entity && status == entity->status);
    return pc;
}

s32 ScriptInstructions_ExecSetObjectiveLink(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    SetObjectiveMarker(a, Script_GetRegistryValue(runner, b));
    return pc + 1;
}

s32 ScriptInstructions_ExecSetObjectiveState(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    SetObjectiveStateRaw(a, Script_GetRegistryValue(runner, b));
    return pc + 1;
}

s32 ScriptInstructions_ExecStartMove(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 layer = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    x = IntToFix(Script_GetRegistryValue(runner, x));
    z = IntToFix(Script_GetRegistryValue(runner, z));
    layer = Script_GetRegistryValue(runner, layer);
    CEntity *unit = Level_GetEntityById(CLASS_UNIT, id);
    if (unit) {
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
        unit->DoAction(ORDER_MOVE, -1, x, 0, z, IntToFix(layer), 0);
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecSetAIScripting(s32 runner, s32 script, s32 pc)
{
    if (Script_GetRegistryValue(runner, NextWord(script, pc)) > 0)
        Opponent()->script_enabled = true;
    else
        Opponent()->script_enabled = false;
    return pc + 1;
}

s32 ScriptInstructions_ExecSetAIDefense(s32 runner, s32 script, s32 pc)
{
    if (Script_GetRegistryValue(runner, NextWord(script, pc)) > 0)
        Opponent()->defence_response = true;
    else
        Opponent()->defence_response = false;
    return pc + 1;
}

s32 ScriptInstructions_ExecSelectGroup(s32 runner, s32 script, s32 pc)
{
    Level_Group_Select(Script_GetRegistryValue(runner, NextWord(script, pc)));
    return pc + 1;
}

s32 ScriptInstructions_ExecDefineGlobalObjective(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    s32 f = NextWord(script, pc);
    s32 g = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    e = Script_GetRegistryValue(runner, e);
    f = Script_GetRegistryValue(runner, f);
    g = Script_GetRegistryValue(runner, g);
    UtilEntity_Objectives_AddObjective(a, c, b, f, d, e, g);
    return pc + 1;
}

s32 ScriptInstructions_ExecDefineEntityObjective(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 unused = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    unused = Script_GetRegistryValue(runner, unused);
    d = Script_GetRegistryValue(runner, d);
    UtilEntity_Objectives_AddObjective(a, c, b, d, 0, 0, 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecEndLevel(s32 runner, s32 script, s32 pc)
{
    Level_EndLevel(Script_GetRegistryValue(runner, NextWord(script, pc)));
    return pc + 1;
}

s32 ScriptInstructions_ExecSaveVariable(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = code[pc++];
    id = Script_GetRegistryValue(runner, id);
    s32 variable = code[pc++];
    s32 to = code[pc++];
    SetRegister(runner, to, Script_GetVariabile(runner, id, variable));
    return pc;
}

s32 ScriptInstructions_ExecTestVariable(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 variable = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    value = Script_GetRegistryValue(runner, value);
    SetResult(runner, Compare(value, Script_GetVariabile(runner, id, variable), test));
    return pc + 1;
}

s32 ScriptInstructions_ExecSetAnim(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    value = Script_GetRegistryValue(runner, value);
    CEntity_SetCrtAnim(Level_GetEntityById(-1, id), value);
    return pc + 1;
}

s32 ScriptInstructions_ExecSetUnitAnim(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    value = Script_GetRegistryValue(runner, value);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity && entity->kind == CLASS_UNIT)
        CEntity_SetCrtAnim(entity, value);
    return pc + 1;
}

s32 ScriptInstructions_ExecUnitForceCrawl(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 mode = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    mode = Script_GetRegistryValue(runner, mode);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity && entity->kind == CLASS_UNIT) {
        ScriptUnit *unit = (ScriptUnit *)entity;
        unit->flinch_mode = mode;
        if (mode == 1) {
            unit->flinch_frames = 64;
            ((CUnit *)entity)->RefreshCrawlingAnim();
        } else if (mode == 2) {
            unit->flinch_frames = 0;
            ((CUnit *)entity)->RefreshCrawlingAnim();
        }
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecTrainUnit(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    type = Script_GetRegistryValue(runner, type);
    Level_AddTrainTasks(type, Script_GetRegistryValue(runner, a), 1, 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecTestRandom(s32 runner, s32 script, s32 pc)
{
    s32 low = NextWord(script, pc);
    s32 high = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    low = Script_GetRegistryValue(runner, low);
    high = Script_GetRegistryValue(runner, high);
    value = Script_GetRegistryValue(runner, value);
    PRand rand(PGetTime());
    s32 r = low + rand() % (high - low);
    SetResult(runner, Compare(value, r, test));
    return pc + 1;
}

s32 ScriptInstructions_ExecRemoveUnitsFromGroup(s32 runner, s32 script, s32 pc)
{
    s32 group = Script_GetRegistryValue(runner, NextWord(script, pc));
    if (group >= 0 && group < 128) {
        for (s32 i = 0; i < 128; i++) {
            if (g_EntitySlotInUse[i] == 1) {
                CEntity *unit = g_EntityPool[i];
                if (group == unit->GetGroup())
                    Squad_RemoveUnit((CUnit *)unit);
            }
        }
        Opponent()->groups[group].count = 0;
        Opponent()->groups[group].pad_4 = 0;
        Opponent()->groups[group].pad_8 = 0;
        Opponent()->groups[group].pad_c = -1;
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecSetVariable(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 variable = NextWord(script, pc);
    s32 value = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    variable = Script_GetRegistryValue(runner, variable);
    value = Script_GetRegistryValue(runner, value);
    Script_SetVariabile(runner, id, variable, value);
    return pc + 1;
}

s32 ScriptInstructions_ExecSetState(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 state = NextWord(script, pc);
    Script_SetVariabile(runner, id, 1, state);
    return pc + 1;
}

s32 ScriptInstructions_ExecKillScripts(s32 runner, s32 script, s32 pc)
{
    KillScripts(Script_GetRegistryValue(runner, NextWord(script, pc)));
    return pc + 1;
}

s32 ScriptInstructions_ExecStartScript(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    StartScript(id, a, b, c, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecSpawnUnit(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    s32 f = NextWord(script, pc);
    s32 g = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    e = Script_GetRegistryValue(runner, e);
    f = Script_GetRegistryValue(runner, f);
    g = Script_GetRegistryValue(runner, g);
    CEntity *unit = SpawnUnit(a, b, c, d, f, e, g, 0);
    if (unit && id > 0)
        unit->id = id;
    return pc + 1;
}

s32 ScriptInstructions_ExecSpawnEntity(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 type = NextWord(script, pc);
    s32 unused = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    type = Script_GetRegistryValue(runner, type);
    unused = Script_GetRegistryValue(runner, unused);
    // The third word is read and passed on, and nothing uses it.
    Script_SpawnEntity(id, type, unused);
    return pc + 1;
}

s32 ScriptInstructions_ExecSetPosition(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = code[pc++];
    id = Script_GetRegistryValue(runner, id);
    s32 x = code[pc++];
    x = Script_GetRegistryValue(runner, x);
    s32 z = code[pc++];
    z = Script_GetRegistryValue(runner, z);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity)
        entity->ScriptSetPosition(x, 0, z, 1);
    return pc;
}

// No check that the entity exists.
s32 ScriptInstructions_ExecSetEntDamage(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = Script_GetRegistryValue(runner, code[pc++]);
    s32 damage = Script_GetRegistryValue(runner, code[pc++]);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity->kind == CLASS_BUILDING)
        ((ScriptStructure *)entity)->damage = damage;
    else if (entity->kind == CLASS_UNIT)
        ((CUnit *)entity)->SetDamage(damage);
    return pc;
}

s32 ScriptInstructions_ExecSetUnitSpeed(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = Script_GetRegistryValue(runner, code[pc++]);
    s32 speed = Script_GetRegistryValue(runner, code[pc++]);
    SetEntityMaxSpeed(Level_GetEntityById(-1, id), speed);
    return pc;
}

s32 ScriptInstructions_ExecWhile(s32 runner, s32 script, s32 pc)
{
    s32 at = pc;
    s32 skip = NextWord(script, at);
    s32 tests = NextWord(script, at);
    s32 body = NextWord(script, at);
    at++;
    for (s32 i = 0; i < tests; i++) {
        s32 next = Script_ExecuteInstruction(runner, script, at);
        if (g_ScriptRunners[runner][RUNNER_RESULT] <= 0)
            return pc + skip;
        at = next;
    }
    for (s32 i = 0; i < body; i++) {
        at = Script_ExecuteInstruction(runner, script, at);
        if (at < 0)
            goto out;
    }
    return pc;
out:
    return pc + skip;
}

s32 ScriptInstructions_ExecIf(s32 runner, s32 script, s32 pc)
{
    s32 at = pc;
    s32 skip = NextWord(script, at);
    s32 tests = NextWord(script, at);
    s32 body = NextWord(script, at);
    at++;
    for (s32 i = 0; i < tests; i++) {
        s32 next = Script_ExecuteInstruction(runner, script, at);
        if (g_ScriptRunners[runner][RUNNER_RESULT] <= 0)
            goto out;
        at = next;
    }
    for (s32 i = 0; i < body; i++) {
        at = Script_ExecuteInstruction(runner, script, at);
        if (at < 0)
            return -1;
    }
out:
    return pc + skip;
}

s32 ScriptInstructions_ExecBlock(s32 runner, s32 script, s32 pc)
{
    s32 at = pc;
    s32 skip = NextWord(script, at);
    s32 body = NextWord(script, at);
    at++;
    for (s32 i = 0; i < body; i++) {
        at = Script_ExecuteInstruction(runner, script, at);
        if (at < 0)
            break;
    }
    return pc + skip;
}

s32 ScriptInstructions_ExecKillEntity(s32 runner, s32 script, s32 pc)
{
    pc++;
    s32 id = g_ScriptTable[script][pc++];
    id = Script_GetRegistryValue(runner, id);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity) {
        switch (entity->kind) {
        case CLASS_UNIT:
            Level_DecEntityNo(CLASS_UNIT, entity->type, entity->GetAllegiance(), entity->GetGroup());
            if (entity->GetAllegiance() == 0)
                g_PlayerUnitCount--;
            if (entity->GetAllegiance() == 1)
                g_AiUnitCount--;
            entity->TakeDamage(3000, 3, -1, 0);
            UtilEntity_CheckTriggers(entity, entity->position.x, entity->position.y, entity->position.z);
            Squad_RemoveUnit((CUnit *)entity);
            break;
        case CLASS_BUILDING:
            Level_DecEntityNo(CLASS_BUILDING, entity->type, entity->owner, 0);
            if (entity->owner == 0)
                g_PlayerBuildCount--;
            else if (entity->owner == 1)
                g_AiBuildCount--;
            ((ScriptStructure *)entity)->hit_points = 0;
            entity->TakeDamage(3000, 3, -1, 0);
            break;
        case 0:
            entity->TakeDamage(1, -1, -1, 0);
            return pc;
        }
        Level_DeleteEntity(entity->slot);
    }
    return pc;
}

static inline __attribute__((always_inline)) void StorePosition(s32 runner, const CEntity *entity, s32 x_to, s32 z_to, s32 count_to)
{
    PVector3 at = ZERO;
    at.x = entity->position.x;
    at.z = entity->position.z;
    at = CTerrainSceneNode_ConvertPositionBackwards(CSceneManager::GetInstance()->world, at);
    SetRegister(runner, x_to, FixToInt(at.x));
    SetRegister(runner, z_to, FixToInt(at.z));
    g_ScriptRunners[runner][RUNNER_REGISTERS + count_to - 15000]++;
}

s32 ScriptInstructions_ExecGetPosXPosY(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 kind = Script_GetRegistryValue(runner, code[pc++]);
    s32 type = Script_GetRegistryValue(runner, code[pc++]);
    s32 owner = Script_GetRegistryValue(runner, code[pc++]);
    s32 x_to = code[pc++];
    s32 z_to = code[pc++];
    s32 count_to = code[pc++];
    g_ScriptRunners[runner][RUNNER_REGISTERS + count_to - 15000] = 0;
    if (kind == CLASS_UNIT) {
        for (s32 i = 0; i < 128; i++) {
            if (g_EntitySlotInUse[i] == 1 && owner == g_EntityPool[i]->GetAllegiance()) {
                CEntity *unit = g_EntityPool[i];
                s32 its = unit->type;
                if (type == -1 || type == its) {
                    StorePosition(runner, unit, x_to, z_to, count_to);
                    break;
                }
            }
        }
    } else if (kind == CLASS_BUILDING) {
        for (s32 i = 128; i < 256; i++) {
            if (g_EntitySlotInUse[i] == 1 && owner == g_EntityPool[i]->owner && type == g_EntityPool[i]->type) {
                StorePosition(runner, g_EntityPool[i], x_to, z_to, count_to);
                break;
            }
        }
    }
    return pc;
}

s32 ScriptInstructions_ExecTestAreaUnits(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 owner = NextWord(script, pc);
    s32 x0 = NextWord(script, pc);
    s32 z0 = NextWord(script, pc);
    s32 x1 = NextWord(script, pc);
    s32 z1 = NextWord(script, pc);
    s32 number = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    number = Script_GetRegistryValue(runner, number);
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    x0 = IntToFix(Script_GetRegistryValue(runner, x0));
    z0 = IntToFix(Script_GetRegistryValue(runner, z0));
    x1 = IntToFix(Script_GetRegistryValue(runner, x1));
    z1 = IntToFix(Script_GetRegistryValue(runner, z1));
    number = Script_GetRegistryValue(runner, number);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x0, &z0);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x1, &z1);
    s32 count = 0;
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *unit = g_EntityPool[i];
            if ((type == unit->type || type < 0) && (owner == unit->GetAllegiance() || owner < 0) &&
                unit->position.x >= x0 && unit->position.x <= x1 && unit->position.z >= z0 && unit->position.z <= z1)
                count++;
        }
    }
    SetResult(runner, Compare(number, count, test));
    g_ScriptMemory[46] = count;
    return pc + 1;
}

s32 ScriptInstructions_ExecTestAreaBuildings(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 owner = NextWord(script, pc);
    s32 x0 = NextWord(script, pc);
    s32 z0 = NextWord(script, pc);
    s32 x1 = NextWord(script, pc);
    s32 z1 = NextWord(script, pc);
    s32 number = NextWord(script, pc);
    s32 test = NextWord(script, pc);
    number = Script_GetRegistryValue(runner, number);
    type = Script_GetRegistryValue(runner, type);
    owner = Script_GetRegistryValue(runner, owner);
    x0 = IntToFix(Script_GetRegistryValue(runner, x0));
    z0 = IntToFix(Script_GetRegistryValue(runner, z0));
    x1 = IntToFix(Script_GetRegistryValue(runner, x1));
    z1 = IntToFix(Script_GetRegistryValue(runner, z1));
    number = Script_GetRegistryValue(runner, number);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x0, &z0);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x1, &z1);
    s32 count = 0;
    for (s32 i = 128; i < 256; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *building = g_EntityPool[i];
            if ((type == building->type || type < 0) && (owner == building->owner || owner < 0) &&
                building->position.x >= x0 && building->position.x <= x1 && building->position.z >= z0 &&
                building->position.z <= z1)
                count++;
        }
    }
    for (s32 i = 0x5c8; i < 0x604; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            ScriptStructure *garrison = (ScriptStructure *)g_EntityPool[i];
            if (garrison->flag_184 && (type == 14 || type < 0) && (owner == garrison->GetAllegiance() || owner < 0) &&
                garrison->position.x >= x0 && garrison->position.x <= x1 && garrison->position.z >= z0 &&
                garrison->position.z <= z1)
                count++;
        }
    }
    SetResult(runner, Compare(number, count, test));
    return pc + 1;
}

s32 ScriptInstructions_ExecAISuperWeapon(s32 runner, s32 script, s32 pc)
{
    s32 which = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    which = Script_GetRegistryValue(runner, which);
    x = IntToFix(Script_GetRegistryValue(runner, x));
    z = IntToFix(Script_GetRegistryValue(runner, z));
    a = Script_GetRegistryValue(runner, a);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    Opponent()->UseSuperWeapon(which, x, z, a);
    return pc + 1;
}

s32 ScriptInstructions_ExecBuildStructure(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    type = Script_GetRegistryValue(runner, type);
    x = Script_GetRegistryValue(runner, x);
    z = Script_GetRegistryValue(runner, z);
    a = Script_GetRegistryValue(runner, a);
    x = IntToFix(x);
    z = IntToFix(z);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    Opponent()->AI_BuildStructure(type, x, z, a);
    return pc + 1;
}

s32 ScriptInstructions_ExecFireSuperWeapon(s32 runner, s32 script, s32 pc)
{
    s32 type = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 a = NextWord(script, pc);
    s32 unused = NextWord(script, pc);
    type = Script_GetRegistryValue(runner, type);
    x = IntToFix(Script_GetRegistryValue(runner, x));
    z = IntToFix(Script_GetRegistryValue(runner, z));
    a = Script_GetRegistryValue(runner, a);
    unused = Script_GetRegistryValue(runner, unused);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    Level_DropSWeapon(1, type, x, z, a, 0);
    return pc + 1;
}

// A unit leaves its old AI group.
#define OPPONENT ((CAiPlayer *)g_RedAlert3->GetOpponent())
#define LEAVE_GROUP(unit) \
    do { \
        unit->GetGroup(); \
        if (OPPONENT->groups[unit->GetGroup()].count > 0) \
            OPPONENT->groups[unit->GetGroup()].count--; \
    } while (0)
#define JOIN_GROUP(unit, group) \
    do { \
        Level_DecEntityNo(CLASS_UNIT, unit->type, unit->GetAllegiance(), unit->GetGroup()); \
        Level_IncEntityNo(CLASS_UNIT, unit->type, unit->GetAllegiance(), group); \
        Level_Group_Add((CUnit *)unit, group); \
    } while (0)

s32 ScriptInstructions_ExecGroupUnits(s32 runner, s32 script, s32 pc)
{
    pc++;
    s32 type = g_ScriptTable[script][pc++];
    s32 x0 = g_ScriptTable[script][pc++];
    s32 z0 = g_ScriptTable[script][pc++];
    s32 x1 = g_ScriptTable[script][pc++];
    s32 z1 = g_ScriptTable[script][pc++];
    s32 owner = g_ScriptTable[script][pc++];
    s32 group = g_ScriptTable[script][pc++];
    s32 most = g_ScriptTable[script][pc++];
    type = Script_GetRegistryValue(runner, type);
    x0 = Script_GetRegistryValue(runner, x0);
    z0 = Script_GetRegistryValue(runner, z0);
    x1 = Script_GetRegistryValue(runner, x1);
    z1 = Script_GetRegistryValue(runner, z1);
    owner = Script_GetRegistryValue(runner, owner);
    group = Script_GetRegistryValue(runner, group);
    most = Script_GetRegistryValue(runner, most);
    if ((u32)group < 128) {
        if (most < 0)
            most = 128;
        ScriptRect rect;
        rect.x0 = IntToFix(x0);
        rect.z0 = IntToFix(z0);
        rect.x1 = IntToFix(x1);
        rect.z1 = IntToFix(z1);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &rect.x0, &rect.z0);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &rect.x1, &rect.z1);
        s32 taken = 0;
        for (s32 i = 0; i < 128; i++) {
            if (g_EntitySlotInUse[i] == 1) {
                CEntity *unit = g_EntityPool[i];
                if (type >= 0) {
                    if (type == unit->type && owner == unit->GetAllegiance() &&
                        PointInRect(&rect, unit->position.x, unit->position.z) && !(unit->flags & FLAG_NOT_SELECTABLE) && taken < most) {
                        if (unit->GetAllegiance() == 1 && unit->GetGroup() <= 0) {
                            if (unit->GetGroup() >= 0)
                                LEAVE_GROUP(unit);
                            JOIN_GROUP(unit, group);
                            taken++;
                        } else if (unit->GetAllegiance() == 0) {
                            JOIN_GROUP(unit, group);
                            taken++;
                        }
                    }
                } else {
                    if (owner == unit->GetAllegiance() && PointInRect(&rect, unit->position.x, unit->position.z) &&
                        taken < most) {
                        if (unit->GetAllegiance() == 1 && unit->GetGroup() <= 0) {
                            if (unit->GetGroup() >= 0)
                                LEAVE_GROUP(unit);
                            JOIN_GROUP(unit, group);
                            taken++;
                        } else if (unit->GetAllegiance() == 0) {
                            JOIN_GROUP(unit, group);
                            taken++;
                        }
                    }
                }
            }
        }
        if (taken < most) {
            for (s32 i = 0; i < 128; i++) {
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *unit = g_EntityPool[i];
                    if (type >= 0) {
                        if (type == unit->type && owner == unit->GetAllegiance() &&
                            PointInRect(&rect, unit->position.x, unit->position.z) && !(unit->flags & FLAG_NOT_SELECTABLE) && taken < most &&
                            unit->GetAllegiance() == 1 && group != unit->GetGroup()) {
                            if (unit->GetGroup() >= 0)
                                LEAVE_GROUP(unit);
                            JOIN_GROUP(unit, group);
                            taken++;
                        }
                    } else {
                        if (owner == unit->GetAllegiance() && PointInRect(&rect, unit->position.x, unit->position.z) &&
                            taken < most && unit->GetAllegiance() == 1 && group != unit->GetGroup()) {
                            if (unit->GetGroup() > 0)
                                LEAVE_GROUP(unit);
                            JOIN_GROUP(unit, group);
                            taken++;
                        }
                    }
                }
            }
        }
    }
    return pc;
}

s32 ScriptInstructions_ExecStartAttack(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    x = Script_GetRegistryValue(runner, x);
    z = Script_GetRegistryValue(runner, z);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    if (x != -1 && z != -1) {
        x = IntToFix(x);
        z = IntToFix(z);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    }
    Opponent()->Attack(a, b, x, z, c, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecSetUnitAction(s32 runner, s32 script, s32 pc)
{
    s32 id = NextWord(script, pc);
    s32 order = NextWord(script, pc);
    s32 target = NextWord(script, pc);
    s32 x = NextWord(script, pc);
    s32 z = NextWord(script, pc);
    s32 layer = NextWord(script, pc);
    id = Script_GetRegistryValue(runner, id);
    order = Script_GetRegistryValue(runner, order);
    target = Script_GetRegistryValue(runner, target);
    x = Script_GetRegistryValue(runner, x);
    z = Script_GetRegistryValue(runner, z);
    layer = Script_GetRegistryValue(runner, layer);
    if (target > 0) {
        s32 i = UtilEntity_Get_WayPoint(target);
        if (i != -1) {
            x = g_Waypoints[i + 1];
            z = g_Waypoints[i + 2];
            layer = g_Waypoints[i + 3];
        }
    } else if (x != -1 && z != -1) {
        x = IntToFix(x);
        z = IntToFix(z);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    }
    CEntity *unit = Level_GetEntityById(-1, id);
    if (unit && unit->kind == CLASS_UNIT) {
        if (order != ORDER_SCRIPT_PATH) {
            CEntity *at = Level_GetEntityById(-1, target);
            if (at)
                target = at->slot;
            else
                target = -1;
        }
        unit->DoAction(order, target, x, 0, z, layer, 0);
    }
    return pc + 1;
}

s32 ScriptInstructions_ExecSetRetreat(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 x = Script_GetRegistryValue(runner, code[pc++]);
    s32 z = Script_GetRegistryValue(runner, code[pc++]);
    PVector3 at = ZERO;
    at.x = IntToFix(x);
    at.y = 0;
    at.z = IntToFix(z);
    at = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, at);
    at.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &at, 1);
    g_Hud->retreat_point = at;
    g_Hud->has_retreat_point = true;
    return pc;
}

s32 ScriptInstructions_ExecSetHandState(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 a = Script_GetRegistryValue(runner, code[pc++]);
    s32 b = Script_GetRegistryValue(runner, code[pc++]);
    HUD_HandAction(g_Hud, a, b);
    return pc;
}

s32 ScriptInstructions_ExecHandSetPosTo(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 a = Script_GetRegistryValue(runner, code[pc++]);
    s32 b = Script_GetRegistryValue(runner, code[pc++]);
    cHUD_HandSetPosTo(g_Hud, a, b);
    return pc;
}

static inline bool Letterbox_IsMode(s32 mode)
{
    return g_Hud->letterbox_mode == mode;
}

s32 ScriptInstructions_ExecFadeInOut(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    g_Hud->letterbox_5c = Script_GetRegistryValue(runner, code[pc++]);
    g_Hud->letterbox_mode = Script_GetRegistryValue(runner, code[pc++]);
    g_Hud->letterbox_54 = 0;
    if (Letterbox_IsMode(0) || Letterbox_IsMode(1))
        cHUD_SetState(g_Hud, 7);
    return pc;
}

s32 ScriptOp_HudHintOff(s32 runner, s32 script, s32 pc)
{
    HUD_HintOff(g_Hud);
    return pc + 1;
}

s32 ScriptOp_HudFingers(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    HUD_SetFinger(g_Hud, a, b, c, d, e);
    return pc + 1;
}

s32 ScriptInstructions_ExecSelectRegion(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    cHUD_SelectRegion(g_Hud, a, b, c, d);
    return pc + 1;
}

s32 ScriptInstructions_ExecShowRightMenu(s32 runner, s32 script, s32 pc)
{
    s32 show = Script_GetRegistryValue(runner, NextWord(script, pc));
    cHUD_ShowRightMenu(g_Hud, show != 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecSelectButton(s32 runner, s32 script, s32 pc)
{
    s32 a = Script_GetRegistryValue(runner, NextWord(script, pc));
    cHUD_SelectButton(g_Hud, a);
    return pc + 1;
}

s32 ScriptInstructions_ExecHandVisible(s32 runner, s32 script, s32 pc)
{
    g_Hud->flag_204 = Script_GetRegistryValue(runner, NextWord(script, pc)) > 0;
    return pc + 1;
}

s32 ScriptInstructions_ExecEnterTutorial(s32 runner, s32 script, s32 pc)
{
    s32 page = NextWord(script, pc);
    CHud *hud = g_Hud;
    cHUD_EnterTutorial(hud, Script_GetRegistryValue(runner, page) > 0);
    return pc + 1;
}

s32 ScriptInstructions_ExecEndTutorial(s32 runner, s32 script, s32 pc)
{
    s32 state = Script_GetRegistryValue(runner, NextWord(script, pc));
    cHUD_SetState(g_Hud, state);
    return pc + 1;
}

s32 ScriptInstructions_ExecShowMessage(s32 runner, s32 script, s32 pc)
{
    s32 a = NextWord(script, pc);
    s32 b = NextWord(script, pc);
    s32 c = NextWord(script, pc);
    s32 d = NextWord(script, pc);
    s32 unused1 = NextWord(script, pc);
    s32 unused2 = NextWord(script, pc);
    s32 unused3 = NextWord(script, pc);
    s32 e = NextWord(script, pc);
    s32 f = NextWord(script, pc);
    a = Script_GetRegistryValue(runner, a);
    b = Script_GetRegistryValue(runner, b);
    c = Script_GetRegistryValue(runner, c);
    d = Script_GetRegistryValue(runner, d);
    unused1 = Script_GetRegistryValue(runner, unused1);
    unused2 = Script_GetRegistryValue(runner, unused2);
    unused3 = Script_GetRegistryValue(runner, unused3);
    e = Script_GetRegistryValue(runner, e);
    f = Script_GetRegistryValue(runner, f);
    HUD_ShowMessage(g_Hud, 0, 0, 0, a, b, c, d, e, f);
    return pc + 1;
}

s32 ScriptOp_HudFingersMove(s32 runner, s32 script, s32 pc)
{
    s32 next = pc;
    s32 a = NextWord(script, next);
    s32 b = NextWord(script, next);
    s32 c = NextWord(script, next);
    s16 d = NextWord(script, next);
    s16 e = NextWord(script, next);
    s32 duration = NextWord(script, next);
    s32 left = g_ScriptRunners[runner][RUNNER_RESULT];
    if (left >= 0)
        left = -duration;
    left++;
    if (left >= 0) {
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
        pc = next + 1;
    HUD_FingersMoveEnd(g_Hud, a);
    HUD_FingersMoveEnd(g_Hud, b);
    HUD_FingersMoveEnd(g_Hud, c);
    Selection_ThreeFingerRect(g_Hud, a, b, c);
    } else {
        HUD_FingersMoveStep(g_Hud, a, b, c, d, e, duration, left + duration);
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
    }
    return pc;
}

s32 ScriptOp_HudFingersMove3(s32 runner, s32 script, s32 pc)
{
    s32 next = pc;
    s32 a = NextWord(script, next);
    s16 b = NextWord(script, next);
    s16 c = NextWord(script, next);
    s32 d = NextWord(script, next);
    s16 e = NextWord(script, next);
    s16 f = NextWord(script, next);
    s32 g = NextWord(script, next);
    s16 h = NextWord(script, next);
    s16 i = NextWord(script, next);
    s32 duration = NextWord(script, next);
    s32 left = g_ScriptRunners[runner][RUNNER_RESULT];
    if (left >= 0)
        left = -duration;
    left++;
    if (left >= 0) {
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
        pc = next + 1;
        HUD_FingersMoveEnd(g_Hud, a);
        HUD_FingersMoveEnd(g_Hud, d);
        HUD_FingersMoveEnd(g_Hud, g);
        Selection_ThreeFingerRect(g_Hud, a, d, g);
    } else {
        HUD_FingersMove3Step(g_Hud, a, b, c, d, e, f, g, h, i, duration, left + duration);
        g_ScriptRunners[runner][RUNNER_RESULT] = left;
    }
    return pc;
}

s32 ScriptInstructions_ExecCameraZoom(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 a = Script_GetRegistryValue(runner, code[pc++]);
    s32 b = Script_GetRegistryValue(runner, code[pc++]);
    CSceneManager::GetInstance()->camera->DoZooming(a, b);
    return pc;
}

s32 ScriptInstructions_ExecSetCameraState(s32 runner, s32 script, s32 pc)
{
    s32 mode = Script_GetRegistryValue(runner, NextWord(script, pc));
    CSceneManager::GetInstance()->camera->SetState(mode);
    return pc + 1;
}

s32 ScriptInstructions_ExecFollowEntity(s32 runner, s32 script, s32 pc, u8 keep_offset)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = code[pc++];
    id = Script_GetRegistryValue(runner, id);
    s32 skip2 = code[pc++];
    skip2 = Script_GetRegistryValue(runner, skip2);
    s32 skip3 = code[pc++];
    skip3 = Script_GetRegistryValue(runner, skip3);
    s32 skip4 = code[pc++];
    skip4 = Script_GetRegistryValue(runner, skip4);
    CEntity *entity = Level_GetEntityById(-1, id);
    if (entity) {
        if (keep_offset)
            CSceneManager::GetInstance()->camera->DoFollowEntity2(entity->slot);
        else
            CSceneManager::GetInstance()->camera->DoFollowEntity(entity->slot);
    }
    return pc;
}

s32 ScriptInstructions_ExecSetCameraTo(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    s32 done = pc + 4;
    s32 x = code[pc + 1];
    x = Script_GetRegistryValue(runner, x);
    s32 z = code[pc + 2];
    z = Script_GetRegistryValue(runner, z);
    s32 jump = Script_GetRegistryValue(runner, code[pc + 3]);
    x = IntToFix(x);
    z = IntToFix(z);
    CCamera *camera = CSceneManager::GetInstance()->camera;
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    if (jump == 0 && !g_CinematicSkipFast) {
        ScriptCamera *state = (ScriptCamera *)camera;
        switch (state->move_state) {
        case 1:
            break;
        case 0:
            state->move_state = 1;
            camera->DoScroll(x, z);
            break;
        case 2:
            state->move_state = 0;
        default:
            pc = done;
        }
    } else {
        ((ScriptCamera *)camera)->move_state = 0;
        camera->DoJump(x, z);
        pc = done;
    }
    return pc;
}

s32 ScriptInstructions_ExecHandMoveTo(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 x = Script_GetRegistryValue(runner, code[pc++]);
    s32 y = Script_GetRegistryValue(runner, code[pc++]);
    s32 on_ground = Script_GetRegistryValue(runner, code[pc++]);
    if (on_ground == 1) {
        CCamera *camera = CSceneManager::GetInstance()->camera;
        PVector3 at = ZERO;
        PVector2 screen = ZERO2;
        at.x = IntToFix(x);
        at.z = IntToFix(y);
        at.y = 0;
        at = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, at);
        at.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &at, on_ground);
        CCamera_GetScreenCoordinatesOfWorldPoint(camera, &at, &screen);
        fixed screen_x = screen.x, screen_y = screen.y;
        y = screen_y;
        x = screen_x;
    }
    cHUD_MoveHandTo(g_Hud, x, y);
    return pc;
}

s32 ScriptInstructions_ExecSaveLevel(s32 runner, s32 script, s32 pc)
{
    g_LevelStoreObject->SaveToLevelStore();
    return pc + 1;
}

s32 ScriptInstructions_ExecFowDiscoverPixels(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    s32 x = Script_GetRegistryValue(runner, code[pc++]);
    s32 z = Script_GetRegistryValue(runner, code[pc++]);
    s32 radius = Script_GetRegistryValue(runner, code[pc++]);
    s32 hide = Script_GetRegistryValue(runner, code[pc++]);
    x = IntToFix(x);
    z = IntToFix(z);
    radius = IntToFix(radius);
    CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if (hide)
        CTerrainEOS_ClearFOW(terrain, x, z, radius);
    else
        CTerrainEOS_SetFOW(terrain, x, z, radius);
    return pc;
}

s32 ScriptInstructions_ExecSaveState(s32 runner, s32 script, s32 pc)
{
    s32 allowed = Script_GetRegistryValue(runner, NextWord(script, pc));
    if (!allowed)
        g_LevelStoreObject->SaveToLevelStore();
    g_LevelStoreObject->save_allowed = allowed;
    return pc + 1;
}

s32 ScriptInstructions_ExecSetSWTimer(s32 runner, s32 script, s32 pc)
{
    const s16 *code = g_ScriptTable[script];
    pc++;
    u32 which = pc++;
    which = Script_GetRegistryValue(runner, code[which]);
    s32 time = Script_GetRegistryValue(runner, code[pc++]);
    ((ScriptSelectionTimes *)g_SelectionManager)->SetSuperWeaponTime(which, time);
    return pc;
}

s32 ScriptInstructions_ExecWait2(s32 runner, s32 script, s32 pc)
{
    s32 at = pc + 1;
    s32 seconds = Script_GetRegistryValue(runner, g_ScriptTable[script][at]);
    s16 *state = g_ScriptRunners[runner];
    s32 until = state[RUNNER_RESULT];
    if (until >= 0)
        until = -seconds - (s32)(g_GameClock / 1000);
    s32 next;
    if (g_GameClock / 1000 >= (u32)Abs(until)) {
        state[RUNNER_RESULT] = 0;
        next = at + 1;
    } else {
        state[RUNNER_RESULT] = until;
        next = pc;
    }
    return next;
}

s32 ScriptInstructions_ExecSetGroupAction(s32 runner, s32 script, s32 pc)
{
    pc++;
    s32 group = g_ScriptTable[script][pc++];
    s32 owner = g_ScriptTable[script][pc++];
    s32 type = g_ScriptTable[script][pc++];
    s32 order = g_ScriptTable[script][pc++];
    s32 target = g_ScriptTable[script][pc++];
    s32 x = g_ScriptTable[script][pc++];
    s32 z = g_ScriptTable[script][pc++];
    s32 layer = g_ScriptTable[script][pc++];
    group = Script_GetRegistryValue(runner, group);
    owner = Script_GetRegistryValue(runner, owner);
    type = Script_GetRegistryValue(runner, type);
    order = Script_GetRegistryValue(runner, order);
    target = Script_GetRegistryValue(runner, target);
    x = Script_GetRegistryValue(runner, x);
    z = Script_GetRegistryValue(runner, z);
    layer = Script_GetRegistryValue(runner, layer);
    if (x != -1 && z != -1) {
        x = IntToFix(x);
        z = IntToFix(z);
        CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, &x, &z);
    }
    if (target > 0) {
        s32 i = UtilEntity_Get_WayPoint(target);
        if (i != -1) {
            x = g_Waypoints[i + 1];
            z = g_Waypoints[i + 2];
            layer = g_Waypoints[i + 3];
        }
    }
    CEntity *units[128];
    _PMemSet(units, 0, sizeof(units));
    s32 count = 0;
    for (s32 i = 0; i < 128; i++) {
        if (g_EntitySlotInUse[i] == 1) {
            CEntity *unit = g_EntityPool[i];
            if ((group < 0 || group == unit->GetGroup()) && (owner < 0 || owner == unit->GetAllegiance())) {
                if (type < 0 || type == unit->type) {
                    units[count] = unit;
                    count++;
                }
            }
        }
    }
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 cells_x = terrain->cells_x, cells_z = terrain->cells_z;
    s32 width = FixMul(IntToFix(cells_x), terrain->cell_size);
    s32 height = FixMul(IntToFix(cells_z), terrain->cell_size);
    PVector3 centre = ZERO;
    fixed centre_z = centre.z, centre_x = centre.x;
    if (count > 0) {
        Utils_ComputeGroupCenter(&centre, units, count, FIXED(100), FIXED(256));
        centre_z = centre.z;
        centre_x = centre.x;
    }
    for (s32 i = 0; i < count; i++) {
        fixed to_x, to_z;
        if (x < 0 || z < 0) {
            to_x = to_z = -1;
        } else {
            fixed jitter_x = 0, jitter_z = 0;
            if (count != 1) {
                jitter_x = Utils_Random(FIXED(-10), FIXED(10));
                jitter_z = Utils_Random(FIXED(-10), FIXED(10));
            }
            PVector3 from = units[i]->position;
            fixed dx = from.x - centre_x + jitter_x;
            fixed dz = from.z - centre_z + jitter_z;
            while (Abs(dx) + Abs(dz) > FIXED(16)) {
                dx >>= 1;
                dz >>= 1;
            }
            to_x = x + dx;
            to_z = z + dz;
            if (to_x < 0)
                to_x = 0;
            if (to_z < 0)
                to_z = 0;
            if (to_x >= width)
                to_x = width - 1;
            if (to_z >= height)
                to_z = height - 1;
        }
        if (order != ORDER_SCRIPT_PATH) {
            CEntity *at = Level_GetEntityById(-1, target);
            if (at)
                target = at->slot;
            else
                target = -1;
        }
        units[i]->DoAction(order, target, to_x, 0, to_z, layer, 0);
    }
    return pc;
}
