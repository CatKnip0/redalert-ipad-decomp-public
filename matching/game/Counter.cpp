// The money of a skirmish: a number with a button on each side.
#include "scroll.h"
#include "unit.h"
#include <string.h>

// The player's opponent, seen only as far as the network is concerned.
struct MenuOpponent {
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual WifiInterface *GetWifi();
};

s32 Counter::SelectComponent(CBaseMenu *item)
{
    switch (item->menu_id) {
    case 321: case 0xaff: case 0xbc2: {
        s32 to = (s16)menu_manager->GetVar(PARAM_PLAYER_MONEY) - 1000;
        if (to < minimum)
            to = minimum;
        value = to;
        menu_manager->SetParam(PARAM_PLAYER_MONEY, value);
        break;
    }
    case 320: case 0xafe: case 0xbc1: {
        s32 to = (s16)menu_manager->GetVar(PARAM_PLAYER_MONEY) + 1000;
        if (to >= maximum)
            to = maximum;
        value = to;
        menu_manager->SetParam(PARAM_PLAYER_MONEY, value);
        break;
    }
    }
    switch (item->menu_id) {
    case 0xafe: case 0xaff: case 0xbc1: case 0xbc2:
        ((MenuOpponent *)g_RedAlert3->GetOpponent())->GetWifi()->SendSystemMessage(14);
        break;
    }
    if (value_text) {
        delete value_text;
        value_text = 0;
    }
    u16 digits[5];
    digits[0] = 0;
    digits[1] = 0;
    digits[2] = 0;
    digits[3] = 0;
    digits[4] = 0;
    _PSprintf((char *)digits, "%d", value);
    value_text = new TextStr((const char *)digits);
    return Menu_FrontEndEvent(menu_manager, item);
}

void Counter::PrepareComponent()
{
    CMenuMarker::PrepareComponent();
    value = menu_manager->GetVar(PARAM_PLAYER_MONEY);
    if (value_text) {
        delete value_text;
        value_text = 0;
    }
    char digits[256];
    memset(digits, 0, sizeof(digits));
    _PSprintf(digits, "%d", value);
    value_text = new TextStr(digits);
}

void Counter::Draw(GLES *gl, s32 dx, s32 dy)
{
    CMenuMarker::Draw(gl, dx, dy);
    s32 mode = gl->forced_mode;
    CTextManager_SetCurrentFont(g_TextManager, label_font);
    s32 left = x, top = y;
    s32 height = SDKUtils_getLineSize();
    SDKUtils_drawString(value_text, left, top + 4 - height / 2, anchor);
    gl->forced_mode = mode;
}

s32 Counter::Update(u32 state, s32 x, s32 y)
{
    return CMenuMarker::Update(state, x, y);
}

void Counter::SetupLayout(InStream *in)
{
    CMenuMarker::SetupLayout(in);
    minimum = SDKInputStream_readShort(in);
    maximum = SDKInputStream_readShort(in);
    value = menu_manager->GetVar(PARAM_PLAYER_MONEY);
}

Counter::~Counter()
{
    if (value_text) {
        delete value_text;
        value_text = 0;
    }
}

Counter::Counter(MenuManager *menus) : CMenuMarker(menus)
{
    template_id = 0x37;
    minimum = 0;
    maximum = 0;                        // value stays unset until SetupLayout
    value_text = 0;
}

Counter *Counter::Create(MenuManager *menus)
{
    return new Counter(menus);
}
