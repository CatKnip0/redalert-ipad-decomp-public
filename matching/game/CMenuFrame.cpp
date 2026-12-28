#include "menu.h"

class Graphics {
public:
    virtual void v00(); virtual void fillRect(); virtual void v08();
    virtual void setColor(s32 colour);                                             // vt+0x0c
};
void SDKGraphics_drawLine(Graphics *g, s32 x0, s32 y0, s32 x1, s32 y1, s32 style);

s32 CMenuFrame::Update(u32 state, s32 x, s32 y)
{
    return 0;
}

void CMenuFrame::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
}

void CMenuFrame::Draw(GLES *gl, s32 dx, s32 dy)
{
    Graphics *g = (Graphics *)gl;
    dx = x - dx;
    s16 left = dx;
    s16 right = left + w;
    dy = y - dy;
    s16 top = dy;
    s16 bottom = top + h;
    g->setColor(0x444444);
    SDKGraphics_drawLine(g, left, top, right, top, 0);
    SDKGraphics_drawLine(g, right, top, right, top, 0);
    SDKGraphics_drawLine(g, right, top, right, bottom, 0);
    SDKGraphics_drawLine(g, right, bottom, left, bottom, 0);
    SDKGraphics_drawLine(g, left, bottom, left, top, 0);
}

CMenuFrame::~CMenuFrame()
{
}

CMenuFrame::CMenuFrame(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x28;
    w = 0;
    h = 0;
}

CMenuFrame *CMenuFrame::Create(MenuManager *menus)
{
    return new CMenuFrame(menus);
}
