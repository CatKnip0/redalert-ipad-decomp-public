#include "pdisplay.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <stdio.h>

struct JoystickEvent { s32 what, v04, v08, y, x, z; };
static PGameSystemManager *g_joystickTo;
s32 _joy_globalx, _joy_globaly, _joy_globalz;
static s32 g_terminated;
static const s32 g_touchKeys[12] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '*', '0', '#' };

extern "C" void SetJoystickValues(s32 x, s32 y, s32 z)
{
    if (g_joystickTo) {
        JoystickEvent event;
        event.what = 0;
        event.x = x;
        event.y = y;
        event.z = z;
        if (g_joystickTo->game && (g_joystickTo->exitCode & 8))
            g_joystickTo->game->OnEvent(41, 3, &event);
    }
    _joy_globalx = (_joy_globalx * 3 + x) >> 2;
    _joy_globaly = (_joy_globaly * 3 + y) >> 2;
    _joy_globalz = (_joy_globalz * 3 + z) >> 2;
}

s32 game_init()
{
    PGameSystemManager *man = PGameSystemManager::Create(0);
    if (man->Init(0))
        return 0;
    delete man;
    return 2;
}

extern "C" s32 GetOrient()
{
    PiSystemManager *man = PiSystemManager::m_globalman;
    if (man && man->display)
        return man->display->orientation;
    return -1;
}

extern "C" void OnEvent(s32 x, s32 y, s32 event, s32 arg)
{
    if (!PiSystemManager::m_globalman || !PiSystemManager::m_globalman->game)
        exit(0);
    PGameDispatcher *game = PiSystemManager::m_globalman->game;
    if (event == 1) {
        s32 kind = (u8)arg;
        if (kind <= 1) {
            if (!game->OnMouseButton(x, y, 0, arg)) {
                s32 width, height;
                PiSystemManager *man = PiSystemManager::m_globalman;
                if (man && man->display && (man->display->orientation == LANDSCAPE_RIGHT || man->display->orientation == LANDSCAPE)) {
                    width = 160;
                    height = 80;
                } else {
                    width = 106;
                    height = 120;
                }
                s32 column, row;
                if (x < width)
                    column = 0;
                else if (x < width * 2)
                    column = 1;
                else
                    column = 2;
                if (y < height)
                    row = 0;
                else if (y < height * 2)
                    row = 3;
                else if (y < height * 3)
                    row = 6;
                else
                    row = 9;
                s32 key = g_touchKeys[column + row];
                s32 down = arg & 1;
                if (down)
                    game->keys = game->GetKeyMask(key);
                else
                    game->keys = 0;
                game->OnInput(game->GetKeyMapping(key), key, down);
            }
        } else if (kind == 2)
            game->OnMouseMove(x, y, arg);
    } else if (event == 3) {
        game->OnEvent(6, 0, 0);
        game->Exit(0);
    } else if (event == 4) {
        game->OnEvent(4, arg, (void *)arg);
        if (!arg)
            PiSystemManager::m_globalman->state = PGameSystemManager::PAUSED;
        else
            PiSystemManager::m_globalman->state = PGameSystemManager::RUNNING;
    } else if (event == 5) {
        if (arg)
            PiSystemManager::m_globalman->display->Resume();
        else
            PiSystemManager::m_globalman->display->Pause();
    } else if (event == 6) {
        if (!g_terminated) {
            g_terminated = 1;
            game->OnEvent(6, 0, 0);
            game->Exit(0);
            PiSystemManager::m_globalman->state = PGameSystemManager::LEAVING;
        }
    }
}

extern "C" s32 game_run()
{
    PiSystemManager *man = PiSystemManager::m_globalman;
    if (!man)
        return -1;
    s32 state = man->Run();
    if (state == PGameSystemManager::LEAVING)
        delete man;
    else if (state == PGameSystemManager::PAUSED)
        OnEvent(0, 0, 5, 0);
    return state;
}

s32 game_resume()
{
    PiSystemManager *man = PiSystemManager::m_globalman;
    if (!man)
        return -1;
    OnEvent(0, 0, 5, 1);
    s32 state = man->Run();
    if (state == PGameSystemManager::LEAVING) {
        delete man;
        return 2;
    }
    if (state == PGameSystemManager::PAUSED)
        OnEvent(0, 0, 5, 0);
    return 0;
}

extern "C" s32 fuse_thread()
{
    s32 failed;
    if (PiSystemManager::m_globalman)
        failed = game_resume();
    else
        failed = game_init();
    if (failed)
        exit(0);
    return 0;
}

extern "C" void *PAlloc(u32 size)
{
    return malloc(size);
}

extern "C" void *PAllocZ(u32 size)
{
    void *memory = malloc(size);
    if (memory)
        PMemSet(memory, 0, size);
    return memory;
}

extern "C" void PFree(void *memory)
{
    if (memory)
        free(memory);
}
