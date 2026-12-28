#include "p3d.h"

void P3D::FillRect(s32 x, s32 y, u32 w, u32 h, u32 color, P3DBlendModes mode)
{
    UpdateViewPort();
    fixed corners[8];
    s32 top = scaleY * (viewHeight - y), bottom = scaleY * (s32)(viewHeight - y - h);
    corners[0] = (scaleX * x >> 8) - 0x10000;
    corners[1] = (top >> 8) - 0x10000;
    corners[2] = (scaleX * (s32)(x + w) >> 8) - 0x10000;
    corners[3] = (top >> 8) - 0x10000;
    corners[4] = (scaleX * (s32)(x + w) >> 8) - 0x10000;
    corners[5] = (bottom >> 8) - 0x10000;
    corners[6] = (scaleX * x >> 8) - 0x10000;
    corners[7] = (bottom >> 8) - 0x10000;
    glPushMatriciesSetIdentity();
    glPushState();
    glVertexPointer(2, GL_FIXED, 0, corners);
    u32 flags = 0;
    switch (mode) {
    case BLEND_ALPHA:
        flags = 2;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        break;
    case BLEND_ONE:
        flags = 2;
        glBlendFunc(GL_ONE, GL_ONE);
        break;
    case BLEND_ADD:
        flags = 2;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        break;
    default:
        glBlendFunc(0, GL_ONE);
        color |= 0xff000000;
        break;
    }
    u32 before = state->color;
    glColor4x(color >> 8 & 0xff00, color & 0xff00, color << 8 & 0xff00, color >> 16 & 0xff00);
    glStateUpdate(flags, 0x10007c1b);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    state->color = before;
    glPopState();
    glPopMatricies();
}

void P3D::Rectangle(s32 x, s32 y, s32 w, s32 h, u32 color, P3DBlendModes mode)
{
    HLine(x, y, w, color, mode);
    HLine(x, y + h - 1, w, color, mode);
    VLine(x, y, h, color, mode);
    VLine(x + w - 1, y, h, color, mode);
}

void P3D::HLine(s32 x, s32 y, s32 length, u32 color, P3DBlendModes mode)
{
    FillRect(x, y, length, 1, color, mode);
}

void P3D::VLine(s32 x, s32 y, s32 length, u32 color, P3DBlendModes mode)
{
    FillRect(x, y, 1, length, color, mode);
}

P3D::~P3D()
{
    if (state)
        delete state;
}

void P3D::UpdateViewPort()
{
    if (viewWidth != state->viewWidth || viewHeight != state->viewHeight) {
        viewWidth = state->viewWidth;
        viewHeight = state->viewHeight;
        scaleX = 0x2000000 / viewWidth;
        scaleY = 0x2000000 / viewHeight;
    }
}

bool P3D::Init(PDisplay *display, PDrawableSurface *surface)
{
    this->display = display;
    display->GetInfo(properties);
    if (surface) {
        properties.width = surface->width;
        properties.height = surface->height;
    }
    state = P3DBackend::Create(this, display, surface);
    if (!state)
        return false;
    state->orientation = this->display->GetCurrentOrientation();
    GLES::Init();
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, (s32 *)&state->maxTextureUnit);
    state->flags = 0x7c23;
    glStateUpdate(0x18, 0x7c3b);
    state->appliedFlags = 0x7c23;
    UpdateDisableEnable();
    glEnableClientState(GL_VERTEX_ARRAY);
    glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glFrontFace(GL_CW);
    glCullFace(GL_BACK);
    glAlphaFuncx(GL_ALWAYS_GREATER, 0);
    viewWidth = 0;
    viewHeight = 0;
    UpdateViewPort();
    return true;
}

void P3D::ReconfigureDisplay()
{
    display->GetInfo(properties);
    state->orientation = display->GetCurrentOrientation();
    glViewport(0, 0, properties.width, properties.height);
    glScissor(0, 0, properties.width, properties.height);
    viewWidth = 0;
    viewHeight = 0;
    UpdateViewPort();
}

P3D *P3D::Create(PDisplay *display, PDrawableSurface *surface)
{
    P3D *gl = new P3D(display);
    if (!gl->Init(display, surface)) {
        delete gl;
        gl = 0;
    }
    return gl;
}
