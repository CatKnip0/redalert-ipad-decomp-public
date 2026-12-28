// CBaseMenu, the base class of the menu widgets.
#include "gles.h"
#include "menu.h"
#include "frontend.h"

// The text ids of the objectives of each mission of the three campaigns, up to three each.
extern const s32 g_Objectives14[3] = {132, 137, 0}, g_Objectives15[3] = {126, 127, 0}, g_Objectives16[3] = {314, 0, 0},
    g_Objectives17[3] = {111, 109, 0}, g_Objectives18[3] = {330, 331, 0};
extern const s32 g_Objectives9[3] = {145, 146, 0}, g_Objectives10[3] = {89, 90, 0}, g_Objectives11[3] = {138, 141, 0},
    g_Objectives12[3] = {275, 0, 0}, g_Objectives13[3] = {288, 289, 0};
extern const s32 g_Objectives19[3] = {803, 0, 0}, g_Objectives20[3] = {818, 0, 0}, g_Objectives21[3] = {835, 0, 0},
    g_Objectives22[3] = {846, 813, 0}, g_Objectives23[3] = {812, 814, 0};

CBaseMenu::CBaseMenu(MenuManager *menus)
{
    menu_manager = menus;
    rect.x0 = 0;
    rect.x1 = 0;
    rect.y0 = 0;
    rect.y1 = 0;
    x = -1;
    y = -1;
    menu_id = -1;
    flags = MENU_ENABLED | MENU_VISIBLE;
    template_id = 1;
    child_count = 0;
    text_id = -1;
    cursor = 0;
    next = 0;
    prev = 0;
    first_child = 0;
    focused = 0;
    parent = 0;
}

void CBaseMenu::RemoveChilds()
{
    while (first_child) {
        CBaseMenu *child = first_child;
        first_child = child->next;
        delete child;
    }
    focused = 0;
    cursor = 0;
    child_count = 0;
}

const s32 *CBaseMenu::GetLevelObjectiveStrings(s32 side, s32 level)
{
    switch (side) {
    case 1:
        switch (level) {
        case 14: return g_Objectives14;
        case 15: return g_Objectives15;
        case 16: return g_Objectives16;
        case 17: return g_Objectives17;
        case 18: return g_Objectives18;
        }
        break;
    case 0:
        switch (level) {
        case 9: return g_Objectives9;
        case 10: return g_Objectives10;
        case 11: return g_Objectives11;
        case 12: return g_Objectives12;
        case 13: return g_Objectives13;
        }
        break;
    case 2:
        switch (level) {
        case 19: return g_Objectives19;
        case 20: return g_Objectives20;
        case 21: return g_Objectives21;
        case 22: return g_Objectives22;
        case 23: return g_Objectives23;
        }
        break;
    }
    return 0;
}

CBaseMenu *CBaseMenu::CopyBaseFields(const CBaseMenu *from)
{
    template_id = from->template_id;
    x = from->x;
    y = from->y;
    w = from->w;
    h = from->h;
    menu_id = from->menu_id;
    flags = from->flags;
    text_id = from->text_id;
    return this;
}

CBaseMenu *CBaseMenu::Clone()
{
    return 0;
}

void CBaseMenu::DrawChildren(GLES *gl, s32 dx, s32 dy)
{
    for (CBaseMenu *child = first_child; child; child = child->next)
        child->Draw(gl, dx, dy);
}

void CBaseMenu::OnSelectComponent()
{
}

void CBaseMenu::OnLeaveComponent()
{
    CBaseMenu *child = first_child;
    for (s32 i = 0; i < child_count; i++) {
        child->OnLeaveComponent();
        child = child->next;
    }
}

void CBaseMenu::OnGotFocus(bool on)
{
}

void CBaseMenu::SetSelectedChild(CBaseMenu *child)
{
    if (focused)
        focused->OnGotFocus(false);
    if (child && child->CanBeSelected()) {
        focused = child;
        child->OnGotFocus(true);
    } else {
        focused = 0;
    }
}

void CBaseMenu::Select()
{
    if (parent)
        parent->SetSelectedChild(this);
}

void CBaseMenu::AddChild(CBaseMenu *child)
{
    CBaseMenu *last = first_child;
    child->parent = this;
    if (!first_child) {
        first_child = child;
        child->next = 0;
        child->prev = 0;
        SetSelectedChild(child);
        cursor = first_child;
        return;
    }
    while (last->next)
        last = last->next;
    last->next = child;
    child->next = 0;
    child->prev = last;
    if (!focused)
        SetSelectedChild(child);
    cursor = first_child;
}

void CBaseMenu::LoadMenu(InStream *in)
{
    SetupCommonLayout(in);
    SetupLayout(in);
    LoadChildren(in);
}

CBaseMenu *CBaseMenu::FindFirstChild(s32 type, s32 id)
{
    for (CBaseMenu *child = first_child; child; child = child->next)
        if (child->template_id == type && child->menu_id == id)
            return child;
    return 0;
}

CBaseMenu *CBaseMenu::FindComponent(s32 id)
{
    if ((u32)id == menu_id)
        return this;
    CBaseMenu *found = 0;
    for (CBaseMenu *child = first_child; child && !found; child = child->next)
        found = child->FindComponent(id);
    return found;
}

void CBaseMenu::ClearContainer1006()
{
    CBaseMenu *list = FindComponent(0x1006);
    if (list)
        list->RemoveChilds();
}

void CBaseMenu::PrepareComponent()
{
    if (menu_id == 1 && g_MainMenuFlag)
        g_MainMenuFlag = false;
    for (CBaseMenu *child = first_child; child; child = child->next)
        child->PrepareComponent();
}

bool CBaseMenu::CanBeSelected()
{
    return false;
}

bool CBaseMenu::IsSelected()
{
    if (parent)
        return parent->focused == this;
    return false;
}

CBaseMenu *CBaseMenu::NextEnabledComponent()
{
    CBaseMenu *item = next;
    while (item && !item->IsEnabled())
        item = item->next;
    return item;
}

CBaseMenu *CBaseMenu::PrevEnabledComponent()
{
    CBaseMenu *item = prev;
    while (item && !item->IsEnabled())
        item = item->prev;
    return item;
}

CBaseMenu *CBaseMenu::NextActiveComponent()
{
    CBaseMenu *item = next;
    while (item && (!item->IsEnabled() || !item->IsVisible()))
        item = item->next;
    return item;
}

CBaseMenu *CBaseMenu::PrevActiveComponent()
{
    CBaseMenu *item = prev;
    while (item && (!item->IsEnabled() || !item->IsVisible()))
        item = item->prev;
    return item;
}

MenuRect CBaseMenu::GetBBox()
{
    return rect;
}

s32 CBaseMenu::GotoPrevious()
{
    return 0;
}

void CBaseMenu::ChangePosition(s32 to_x, s32 to_y)
{
    x = to_x;
    y = to_y;
}

s32 CBaseMenu::GetIndex(s32 type)
{
    s32 index;
    CBaseMenu *item = parent->first_child;
    if (type != -1) {
        index = 0;
        for (; item && item != this; item = item->next)
            if (item->template_id == template_id && item->IsEnabled() && item->IsVisible())
                index++;
    } else {
        index = 0;
        for (; item && item != this; item = item->next)
            if (item->IsEnabled() && item->IsVisible())
                index++;
    }
    return index;
}

s32 CBaseMenu::SelectComponent(CBaseMenu *item)
{
    return Menu_FrontEndEvent(menu_manager, item);
}


s32 CBaseMenu::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    s32 result = 0;
    CBaseMenu *child = first_child;
    for (s32 i = 0; i < child_count; i++) {
        s32 handled = child->Update(state, x, y);
        child = child->next;
        if (handled) {
            result = handled;
            x = 0;
            state = 0;
            y = 0;
        }
    }
    if (state && !result && template_id == 1)
        if (state & 2)
            if (!(state & 4) && rect.x0 <= x && x <= rect.x1 &&
        rect.y0 <= y && y <= rect.y1)
                Menu_FrontEndEvent(menu_manager, this);
    return result;
}


// The widget types of menus.bin.
MenuFactory g_MenuFactoryTable[] = {
    {1, (CBaseMenu *(*)(MenuManager *))CBaseMenu::Create},
    {2, (CBaseMenu *(*)(MenuManager *))MenuButton::Create},
    {4, (CBaseMenu *(*)(MenuManager *))CMenuMarker::Create},
    {0x28, (CBaseMenu *(*)(MenuManager *))CMenuFrame::Create},
    {9, (CBaseMenu *(*)(MenuManager *))Panel::Create},
    {0xa, (CBaseMenu *(*)(MenuManager *))ScrollText::Create},
    {0xb, ScrollTextLine::Create},
    {0xc, (CBaseMenu *(*)(MenuManager *))ScrollTextDecorator::Create},
    {7, (CBaseMenu *(*)(MenuManager *))CMenuScrollText::Create},
    {0x13, (CBaseMenu *(*)(MenuManager *))MenuZepelin::Create},
    {0x14, (CBaseMenu *(*)(MenuManager *))MenuBriefing::Create},
    {0x33, (CBaseMenu *(*)(MenuManager *))ListButton::Create},
    {0x34, (CBaseMenu *(*)(MenuManager *))ListBox::Create},
    {0x35, (CBaseMenu *(*)(MenuManager *))GameButton::Create},
    {0x80, (CBaseMenu *(*)(MenuManager *))RadioButton::Create},
    {0x81, (CBaseMenu *(*)(MenuManager *))Slider::Create},
    {0x82, (CBaseMenu *(*)(MenuManager *))Scroller::Create},
    {0x83, (CBaseMenu *(*)(MenuManager *))Container::Create},
    {0x36, (CBaseMenu *(*)(MenuManager *))ComboBox::Create},
    {0x37, (CBaseMenu *(*)(MenuManager *))Counter::Create},
    {0x84, (CBaseMenu *(*)(MenuManager *))SpriteFrame::Create},
    {0x85, (CBaseMenu *(*)(MenuManager *))Label::Create},
    {0x38, (CBaseMenu *(*)(MenuManager *))MTFScrollText::Create},
    {0x39, (CBaseMenu *(*)(MenuManager *))SunRays::Create},
    {0, 0}
};


void CBaseMenu::LoadChildren(InStream *in)
{
    if (child_count) {
        for (s32 i = 0; i < child_count; i++) {
            u8 type = SDKInputStream_read(in);
            MenuFactory *factory = g_MenuFactoryTable;
            u32 wanted = type;
            while (factory->type && wanted != factory->type)
                factory++;
            CBaseMenu *child = factory->create(menu_manager);
            AddChild(child);
            child->LoadMenu(in);
            if (!g_IsIOS4Plus && child->menu_id == 0x6c)
                child->Hide();
            if (child->menu_id == 0x325)
                child->Hide();
        }
        if (menu_id == 0xda && (parent->parent->menu_id == 2 || parent->parent->menu_id == 0x1b) && g_MapIndexCount) {
            for (u32 i = 0; i < g_CustomMapCount; i++) {
                GameButtonCustom *button = GameButtonCustom::Create(menu_manager, i);
                button->game_id = g_CustomMapIds[i];
                AddChild(button);
                child_count++;
                button->Enable();
                button->Show();
            }
        }
    }
}

void CBaseMenu::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
    rect.x0 = x;
    rect.y0 = y;
    rect.x1 = x + w;
    rect.y1 = h + y;
}

void CBaseMenu::SetupCommonLayout(InStream *in)
{
    child_count = (s8)SDKInputStream_read(in);
    x = SDKInputStream_readShort(in);
    y = SDKInputStream_readShort(in);
    menu_id = 0;
    menu_id = SDKInputStream_readShort(in);
    flags = SDKInputStream_read(in);
}

CBaseMenu *CBaseMenu::Create(MenuManager *menus)
{
    return new CBaseMenu(menus);
}

CBaseMenu::~CBaseMenu()
{
    RemoveChilds();
}

void CBaseMenu::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible())
        DrawChildren(gl, dx, dy);
}

void CBaseMenu::DrawMinimized()
{
}

s32 CBaseMenu::GetSnappingPosX()
{
    return x;
}

s32 CBaseMenu::GetSnappingPosY()
{
    return y;
}

bool CBaseMenu::IsVisible()
{
    return (flags & MENU_VISIBLE) != 0;
}

bool CBaseMenu::IsEnabled()
{
    return (flags & MENU_ENABLED) != 0;
}

void CBaseMenu::Show()
{
    flags |= MENU_VISIBLE;
    PrepareComponent();
}

void CBaseMenu::Hide()
{
    flags &= ~MENU_VISIBLE;
}

void CBaseMenu::Enable()
{
    flags |= MENU_ENABLED;
}

void CBaseMenu::Disable()
{
    flags &= ~MENU_ENABLED;
}

s32 CBaseMenu::GetWidth()
{
    return w;
}

s32 CBaseMenu::GetHeight()
{
    return h;
}


// The iPad's briefing panel lists the objectives of the mission.
void CBaseMenu::BuildMissionObjectives(s32 side, s32 level)
{
    if (!isIPad())
        return;
    ScrollText *panel = (ScrollText *)FindComponent(0x1006);
    if (!panel)
        return;
    panel->RemoveChilds();
    const s32 *objectives = GetLevelObjectiveStrings(side, level);
    for (s32 i = 0; objectives && i < 3; i++) {
        if (objectives[i] > 0) {
            ScrollTextLine *line = (ScrollTextLine *)ScrollTextLine::Create(panel->menu_manager);
            TextStr *name = CTextManager_FetchText(objectives[i], 0);
            TextStr *text = new TextStr(name->length() + PStrLen("- "), name->getEncoding());
            text->setLength(0);
            text->append("- ");
            text->Append(name);
            delete name;
            line->text = text;
            line->align = 0;
            line->font = 0x40000;
            panel->AddChild(line);
            line->Show();
            line->Enable();
            panel->child_count++;
        }
    }
}
