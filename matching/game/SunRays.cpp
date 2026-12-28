#include "menu.h"

struct SunRaysGl {
    u8 pad_0[0x5038];
    s32 mode;                           // 0x5038: forced draw mode
};
class Graphics {
public:
    virtual void v00(); virtual void fillRect(); virtual void v08();
    virtual void setColor(u32 colour);                                             // vt+0x0c
};

void SunRays::SetupLayout(InStream *in)
{
}

void SunRays::PrepareComponent()
{
    CBaseMenu::PrepareComponent();
}

s32 SunRays::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    frame_ms += g_FrameMs;
    if (frame_ms > 50) {
        frame_ms -= 50;
        angle++;
        if (angle > 3600)
            angle = 0;
    }
    return CBaseMenu::Update(state, x, y);
}

SunRays::~SunRays()
{
}

SunRays::SunRays(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 0x39;
    angle = 0;
    frame_ms = 0;
}

SunRays *SunRays::Create(MenuManager *menus)
{
    return new SunRays(menus);
}

void SunRays::Draw(GLES *gl, s32 dx, s32 dy)
{
    CBaseMenu::DrawChildren(gl, dx, dy);
    s32 s0, c0, s1, c1;
    s32 cy = y - dy;
    ((SunRaysGl *)gl)->mode = 9;
    ((Graphics *)gl)->setColor(0x59221543);
    s32 radius = isIPad() ? 1124 : 580;
    for (s32 i = 0; i < 15; i++) {
        s0 = Math_SinTenthDeg(gl, angle + i * 240);
        c0 = SDKGraphics__cos2(gl, angle + i * 240);
        s1 = Math_SinTenthDeg(gl, angle + (i * 240 + 120));
        c1 = SDKGraphics__cos2(gl, angle + (i * 240 + 120));
        SDKGraphics_fillTriangle(gl, -20, cy, (radius * s0 >> 10) - 20, cy + (radius * c0 >> 10),
                                 (radius * s1 >> 10) - 20, cy + (radius * c1 >> 10));
    }
    ((SunRaysGl *)gl)->mode = 0;
}
