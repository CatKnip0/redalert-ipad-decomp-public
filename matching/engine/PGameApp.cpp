#include "pgameapp.h"

PGameSystemManager::PGameSystemManager() : game(0), state(RUNNING), exitCode(0), screen(0)
{
}

void PGameSystemManager::OnExit()
{
}

void PGameSystemManager::OnResume()
{
}

PGameDispatcher::PGameDispatcher() : keys(0), manager(0)
{
}

void PGameDispatcher::Exit(s32 code)
{
    manager->state = PGameSystemManager::LEAVING;
    manager->exitCode = code;
    manager->OnExit();
}

s32 PGameDispatcher::OnMouseButton(s32, s32, s32, u32)
{
    return 0;
}

s32 PGameDispatcher::OnMouseMove(s32, s32, s32)
{
    return 0;
}

void PGameDispatcher::OnRedraw()
{
}

void PGameDispatcher::OnFocus(s32)
{
}

s32 PGameDispatcher::OnInput(s32, s32, s32)
{
    return 0;
}

void PGameDispatcher::OnClose()
{
    Exit(0);
}

void PGameDispatcher::OnExit()
{
}

s32 PGameDispatcher::OnEvent(u32 event, s32 a, void *b)
{
    switch (event) {
    case 0:
    case 1:
        break;
    case 2:
        return OnMouseMove((s16)a, a >> 16, (s32)b);
    case 3:
        OnRedraw();
        break;
    case 4:
        OnFocus(a);
        break;
    case 5:
        OnClose();
        break;
    case 6:
        OnExit();
        return 1;
    default:
        return 0;
    }
    return 1;
}

PGameApp::~PGameApp()
{
}

PGameDispatcher::~PGameDispatcher()
{
}

PGameSystemManager::~PGameSystemManager()
{
    if (game)
        delete game;
    if (screen)
        delete screen;
}

s32 PGameSystemManager::Init(void *)
{
    game = PGameApp_Create();
    if (!game)
        return 0;
    game->manager = this;
    return game->Init() != 0;
}
