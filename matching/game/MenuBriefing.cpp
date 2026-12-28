// The mission briefing: a script of pages, each a text and a picture, with a row of dots under them.
#include "scroll.h"
#include "level.h"

void MenuBriefing::SetupLayout(InStream *in)
{
}

#define PAGE_BUTTON(id, on) \
    if (on) { \
        FindComponent(id)->Enable(); \
    } else { \
        MenuButton *button = (MenuButton *)FindComponent(id); \
        button->anim.flags = 0x20; \
        button->anim.time = 0; \
        button->Disable(); \
    }

#define READ_PAGE() \
    SDKInputStream_readShort(script); \
    menu_manager->SetParam(16, SDKInputStream_readShort(script)); \
    SDKInputStream_readShort(script); \
    menu_manager->SetParam(17, SDKInputStream_readShort(script)); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script); \
    SDKInputStream_readShort(script);

void MenuBriefing::PrevMessage()
{
    if (page > 0) {
        SDKInputStream_reset(script);
        SDKInputStream_skip(script, 2 + (page - 1) * 24);
        READ_PAGE()
        page--;
    }
    PAGE_BUTTON(1508, page > 0)
    PAGE_BUTTON(1509, page < page_count - 1)
    CBaseMenu::PrepareComponent();
}

void MenuBriefing::NextMessage()
{
    if (page < page_count - 1) {
        READ_PAGE()
        page++;
    }
    PAGE_BUTTON(1508, page > 0)
    PAGE_BUTTON(1509, page < page_count - 1)
    CBaseMenu::PrepareComponent();
}

static inline s32 Within(s32 at, s32 from, s32 to)
{
    return at >= from && at <= to;
}

static inline bool InText(const MenuRect &area, s32 x, s32 y)
{
    return Within(x, area.x0 - 200, area.x1 + 100) && Within(y, area.y0, area.y1);
}

s32 MenuBriefing::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    if (page_count && menu_id == 1510) {
        CBaseMenu *text = FindComponent(1502);
        if (text && text->parent) {
            MenuRect area = text->parent->rect;
            isIPad();
            if (InText(area, x, y)) {
                if (state & 2) {
                    last_x = 0;
                    drag = 0;
                }
                if (state & 4) {
                    s32 turn = 0;
                    if (last_x == 0) {
                        last_x = x;
                        drag = 0;
                    }
                    if (x > last_x) {
                        drag += x - last_x;
                        last_x = x;
                        if (drag > 100) {
                            drag = 0;
                            last_x = x;
                            turn = -1;
                        }
                    } else if (x < last_x) {
                        drag += last_x - x;
                        last_x = x;
                        if (drag > 100) {
                            drag = 0;
                            last_x = x;
                            turn = 1;
                        }
                    }
                    if (turn == 1) {
                        if (page < page_count - 1)
                            NextMessage();
                        return 0;
                    }
                    if (turn == -1) {
                        if (page > 0)
                            PrevMessage();
                        return 0;
                    }
                }
            }
        }
    }
    return CBaseMenu::Update(state, x, y);
}

MenuBriefing::~MenuBriefing()
{
    if (script) {
        delete script;
        script = 0;
    }
}

void MenuBriefing::Draw(GLES *gl, s32 dx, s32 dy)
{
    CBaseMenu::DrawChildren(gl, dx, dy);
    s32 down = isIPad() ? cap.Height() : 0;
    s32 left = x - dx, top = y - dy + down;
    XSprite_DrawFrame(g_SpriteTable[18], 80, left - width / 2, top, 0);
    for (s32 i = 0; i < pieces; i++)
        XSprite_DrawFrame(g_SpriteTable[18], 81, left + (cap.Width() - width / 2) + piece_w * i, top, 0);
    XSprite_DrawFrame(g_SpriteTable[18], 80, left + width / 2, top, 1);
    for (s32 i = 0; i < page_count; i++) {
        if (i == page)
            XSprite_DrawFrame(g_SpriteTable[18], 82, left + (dot_w + 1) * (i * 2 - page_count) / 2, top, 0);
        else
            XSprite_DrawFrame(g_SpriteTable[18], 83, left + (dot_w + 1) * (i * 2 - page_count) / 2, top, 0);
    }
}

void MenuBriefing::PrepareComponent()
{
    if (script) {
        delete script;
        script = 0;
    }
    const char *path = g_CurrentLevelInfo->briefing_paths[1];
    script = new InStream(path);
    SDKInputStream_readShort(script);
    page_count = (SDKInputStream_getLength(script) - 2) / 24;
    page = -1;
    NextMessage();
    CBaseMenu::PrepareComponent();
    MenuRect bounds = XSprite_RectFrame(g_SpriteTable[18], 80, 0, 0, 0);
    cap.Set(bounds);
    bounds = XSprite_RectFrame(g_SpriteTable[18], 81, 0, 0, 0);
    piece_w = bounds.Width();
    bounds = XSprite_RectFrame(g_SpriteTable[18], 83, 0, 0, 0);
    dot_w = bounds.Width();
    width = dot_w * page_count + page_count + (piece_w << 1);
    if (width < cap.Width() * 4 / 3)
        width = cap.Width() * 4 / 3;
    pieces = 0;
    if (width - cap.Width() * 2 > 0)
        pieces = (width - cap.Width() * 2) / piece_w;
    if ((width - cap.Width() * 2) % piece_w)
        pieces++;
    CBaseMenu *next = FindComponent(1509), *prev = FindComponent(1508);
    s32 down = isIPad() ? cap.Height() : 0;
    next->ChangePosition(x + 2 + width / 2, y + down);
    prev->ChangePosition(x - width / 2 - 2, y + down);
}

MenuBriefing::MenuBriefing(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 20;
    script = 0;
    last_x = 0;
    drag = 0;
}

MenuBriefing *MenuBriefing::Create(MenuManager *menus)
{
    return new MenuBriefing(menus);
}
