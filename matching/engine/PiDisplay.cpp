#include "pdisplay.h"

extern "C" void glGetRenderbufferParameterivOES(u32 target, u32 name, s32 *out);
enum { GL_RENDERBUFFER_OES = 0x8d41, GL_RENDERBUFFER_WIDTH_OES, GL_RENDERBUFFER_HEIGHT_OES };

void PiDisplay::BeginEGL()
{
}

void PiDisplay::Pause()
{
}

s32 PiDisplay::Resume()
{
    return 1;
}

s32 PiDisplay::SetOrientation(PDisplayOrientations to)
{
    if (orientation != to) {
        orientation = to;
        if (ReConfigure(how))
            return 1;
    }
}

s32 PiDisplay::GetCurrentOrientation()
{
    return orientation;
}

s32 PiDisplay::ReConfigure(void *)
{
    PiSystemManager *man = PiSystemManager::m_globalman;
    if (man && man->game) {
        man->game->OnEvent(32, 0, 0);
        return 1;
    }
    return 0;
}

PiDisplay::~PiDisplay()
{
    if (back)
        delete back;
}

PDrawableSurface *PiDisplay::GetBackBuffer(PBackBufferType)
{
    return back;
}

void PiDisplay::GetInfo(PDisplayProperties &out)
{
    if (orientation == LANDSCAPE_RIGHT || orientation == LANDSCAPE) {
        glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_WIDTH_OES, &out.height);
        glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_HEIGHT_OES, &out.width);
    } else {
        glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_WIDTH_OES, &out.width);
        glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_HEIGHT_OES, &out.height);
    }
}

void PiDisplay::WaitVerticalBlank()
{
}

extern "C" void UpdateScreen(s32 a, s32 b);

void PiDisplay::Update(s32)
{
    UpdateScreen(0, 1);
}

PDisplay *PiSystemManager::GetDisplay(PDisplayProperties *)
{
    if (display)
        return display;
    return display = new PiDisplay;
}

PDisplay *PDisplay::Get3D(PGameDispatcher *game, PDisplayProperties *want, PDisplayProperties3D *, s32)
{
    return ((PiSystemManager *)game->manager)->GetDisplay(want);
}
