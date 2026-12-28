// The constructors of the panel, the container and the list classes. In the order of the original addresses.
#define HUD_INLINE_DTORS
#include "hud.h"

bool isIPad();

cHUDAnimButton::cHUDAnimButton()
{
    alt_touch.x0 = 0;
    alt_touch.x1 = 0;
    alt_touch.y0 = 0;
    alt_touch.y1 = 0;
    open_anim = 0;
    close_anim = 0;
    linked_widget = 0;
    pending_state = -1;
}

cHudMsg::cHudMsg()
{
    text_id = -1;
    title_id = -1;
    v2c = 0;
    v34 = -1;
    step = -1;
    portrait_step = 0;
    portrait = -1;
    portrait_side = 0;
    scroll = 0;
    lines = 0;
    kind = 0;
}

cHUDContainer::cHUDContainer() : children(5, 5)
{
}

cHUDList::cHUDList() : is_structures(false), items(5, 5), items_2(5, 5)
{
    first = 0;
    scroll = 0;
    scroll_speed = 0;
    scrolled = false;
    clip.x0 = 0;
    clip.x1 = 0;
    clip.y0 = 0;
    clip.y1 = 0;
    building_item = 0;
    building_kinds = 0;
    if (isIPad())
        columns = 4;
    else
        columns = 3;
}

