// The airship of the main menu: a marker that flies along a path and starts again at its end.
#include "scroll.h"
#include "pmath.h"

extern const Point ZERO2;

void MenuZepelin::PrepareComponent()
{
    CMenuMarker::PrepareComponent();
    if (path_id == -1)
        return;
    path = (FlightPath *)menu_manager->FindPathById(path_id);
    step = start_step;
    at.x = path->parts->steps[step].x << 16;
    at.y = path->parts->steps[step].y << 16;
    PathStep to;
    to.x = path->parts->steps[step + 1].x;
    to.y = path->parts->steps[step + 1].y;
    speed = FIXED(0.5);
    direction.Set((to.x << 16) - at.x, (to.y << 16) - at.y);
    PVector2_Normalize(&direction);
}

void MenuZepelin::SetupLayout(InStream *in)
{
    CMenuMarker::SetupLayout(in);
    path_id = SDKInputStream_readShort(in);
    start_step = SDKInputStream_read(in);
}

MenuZepelin::~MenuZepelin()
{
}

MenuZepelin::MenuZepelin(MenuManager *menus) : CMenuMarker(menus)
{
    path_id = -1;
    template_id = 19;
    step = -1;
    path = 0;
    move.x = 0;
    move.y = 0;
}

MenuZepelin *MenuZepelin::Create(MenuManager *menus)
{
    return new MenuZepelin(menus);
}

s32 MenuZepelin::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    if (path_id != -1) {
        PathStep to;
        to.x = path->parts->steps[step + 1].x;
        to.y = path->parts->steps[step + 1].y;
        if (Abs(at.x - (to.x << 16)) < FIXED(1) && Abs(at.y - (to.y << 16)) < FIXED(1)) {
            if (step < path->parts->count - 2) {
                step++;
            } else {
                step = 0;
                speed = FIXED(0.5);
                at.x = path->parts->steps[0].x << 16;
                at.y = path->parts->steps[0].y << 16;
            }
            to.x = path->parts->steps[step + 1].x;
            to.y = path->parts->steps[step + 1].y;
        }
        direction.Set((to.x << 16) - at.x, (to.y << 16) - at.y);
        PVector2_Normalize(&direction);
        PVector2_Distance(&direction, &ZERO2);
        move.x = FixMul(direction.x, speed);
        move.y = FixMul(direction.y, speed);
        if (Abs(at.x - (to.x << 16)) < move.x)
            move.x = at.x - (to.x << 16);
        if (Abs(at.y - (to.y << 16)) < move.y)
            move.y = at.y - (to.y << 16);
        at.x += move.x;
        at.y += move.y;
    }
    this->x = at.x / FIXED(1);
    this->y = at.y / FIXED(1);
    return CMenuMarker::Update(state, x, y);
}
