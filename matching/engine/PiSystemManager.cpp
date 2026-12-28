#include "pdisplay.h"

PiSystemManager *PiSystemManager::m_globalman;
static u32 m_ikeymasks[256];
static u8 m_ikeymapping[256];

s32 PGameDispatcher::GetKeyMapping(s32 key)
{
    if ((u32)key > 255)
        return -1;
    return m_ikeymapping[key];
}

u32 PGameDispatcher::GetKeyMask(s32 key)
{
    if ((u32)key > 255)
        return 0;
    return m_ikeymasks[key];
}

void PGameDispatcher::SetKeyMask(s32 key, u32 mask)
{
    if ((u32)key <= 255)
        m_ikeymasks[key] = mask;
}

PiSystemManager::~PiSystemManager()
{
    if (memory)
        PFree(memory);
    if (display)
        delete display;
    m_globalman = 0;
}

s32 PiSystemManager::Init(void *what)
{
    PMemSet(m_ikeymasks, 0, sizeof m_ikeymasks);
    m_ikeymasks[1] = 1;
    m_ikeymasks[2] = 2;
    m_ikeymasks[3] = 4;
    m_ikeymasks[4] = 8;
    m_ikeymasks['1'] = 5;
    m_ikeymasks['2'] = 4;
    m_ikeymasks['3'] = 6;
    m_ikeymasks['4'] = 1;
    m_ikeymasks['5'] = 16;
    m_ikeymasks['6'] = 2;
    m_ikeymasks['7'] = 9;
    m_ikeymasks['8'] = 8;
    m_ikeymasks['9'] = 10;
    m_ikeymasks['*'] = 32;
    m_ikeymasks['0'] = 64;
    m_ikeymasks['#'] = 128;
    for (s32 i = 0; i < 256; i++)
        m_ikeymapping[i] = i;
    m_ikeymapping[1] = 1;
    m_ikeymapping[2] = 2;
    m_ikeymapping[3] = 4;
    m_ikeymapping[4] = 8;
    bool failed = !PGameSystemManager::Init(what);
    return !failed;
}

s32 PiSystemManager::Run()
{
    if (state == RUNNING) {
        PTickCount();
        if (display)
            display->BeginEGL();
        game->MainLoop();
        return state;
    }
    return state;
}

PGameSystemManager *PGameSystemManager::Create(void *)
{
    PiSystemManager *man = new PiSystemManager;
    man->v14 = 0;
    return man;
}
