// A column of texts and buttons that is dragged up and down and runs on when it is let go.
#include "scroll.h"

struct Objective {                      // hud_main.h
    s32 id;
    s32 lines;
    s32 kind;
    s32 text;                           // 0x0c
    s32 pad_10;
    s32 state;                          // 0x14
    s32 pad_18[6];
};
extern Objective g_Objectives[];
extern s32 g_ObjectiveCount, g_UsageTrackingOn;
MenuRect *Rectangle_Intersect(MenuRect *rect, const MenuRect *other);

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ABS(a) ((a) < 0 ? -(a) : (a))
#define INSIDE(x, y, r) ((x) >= (r).x0 && (x) <= (r).x1 && (y) >= (r).y0 && (y) <= (r).y1)

MenuRect ScrollText::GetBBox()
{
    return rect;
}

bool ScrollText::CanBeSelected()
{
    return true;
}

void ScrollText::SetupLayout(InStream *in)
{
    w = SDKInputStream_readShort(in);
    h = SDKInputStream_readShort(in);
    rect.x0 = x;
    rect.y0 = y;
    rect.x1 = x + w;
    rect.y1 = y + h;
}

ScrollText::~ScrollText()
{
    if (bar) {
        delete bar;
        bar = 0;
    }
}

ScrollText::ScrollText(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 10;
    last_y = 0;
    drag_frames = 0;
    drag = 0;
    offset = 0;
    fling = 0;
    bar = 0;
    dragging = false;
}

ScrollText *ScrollText::Create(MenuManager *menus)
{
    return new ScrollText(menus);
}

void ScrollText::PrepareComponent()
{
    CBaseMenu *usage = FindComponent(703);
    if (usage) {
        if (g_UsageTrackingOn)
            usage->text_id = 872;
        else
            usage->text_id = 873;
    }
    if (menu_id == 2201) {
        RemoveChilds();
        for (s32 i = 0; i < g_ObjectiveCount; i++) {
            if (g_Objectives[i].text == -1)
                continue;
            ScrollTextLine *line = new ScrollTextLine(menu_manager);
            line->font = 4;
            line->text_id = g_Objectives[i].text;
            line->menu_id = -1;
            ScrollTextDecorator *mark = new ScrollTextDecorator(menu_manager);
            mark->v44 = 5;
            mark->sprite = g_PlayerFaction + 26;
            switch (g_Objectives[i].state) {
            case 0:
            case 1:
                mark->frame = 30;
                break;
            case 2:
                mark->frame = 32;
                break;
            case 3:
                mark->frame = 31;
                break;
            }
            AddChild(line);
            line->AddChild(mark);
            line->decorator = mark;
            line->Show();
            line->Enable();
            mark->Show();
            mark->Enable();
            line->child_count = 1;
            child_count++;
        }
    }
    CBaseMenu::PrepareComponent();
    drag = 0;
    offset = 0;
    CBaseMenu *child = first_child;
    s32 to_y = y, to_x = x + 10;
    content_height = 0;
    for (s32 i = 0; i < child_count; i++) {
        if (!child->IsVisible()) {
            child = child->next;
        } else {
            child->ChangePosition(to_x, to_y);
            child->PrepareComponent();
            s32 height = child->rect.y1 + 10 - child->rect.y0;
            to_y += height;
            content_height += height;
            child = child->next;
        }
    }
    if ((flags & 4) && content_height > h)
        rect.y1 = y + content_height;
    bool narrow = false;
    if (isIPad() && content_height > h) {
        w -= 40;
        CBaseMenu::PrepareComponent();
        drag = 0;
        offset = 0;
        CBaseMenu *child = first_child;
        s32 to_y = y, to_x = x + 10;
        content_height = 0;
        for (s32 i = 0; i < child_count; i++) {
            if (!child->IsVisible()) {
                child = child->next;
            } else {
                child->ChangePosition(to_x, to_y);
                s32 height = child->rect.y1 + 10 - child->rect.y0;
                to_y += height;
                content_height += height;
                child = child->next;
            }
        }
        w += 40;
        narrow = true;
    }
    if (bar) {
        delete bar;
        bar = 0;
    }
    bar = new ScrollBar(x, y, w - (narrow ? 20 : 0), h);
    bar->PrepareComponent(content_height);
    last_y = 0;
    drag_frames = 0;
    drag = 0;
    offset = 0;
    fling = 0;
    dragging = false;
}

void ScrollText::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        s32 left = rect.x0 - dx, top = rect.y0 - dy;
        if (bar && content_height > rect.y1 + 8 - rect.y0)
            bar->Draw(gl, dx, dy);
        MenuClip old = SDKGraphics_getClip(gl);
        s32 right = left + (rect.x1 - rect.x0), bottom = top + (rect.y1 - rect.y0);
        MenuRect clip;
        clip.x0 = left;
        clip.x1 = right;
        clip.y0 = top;
        clip.y1 = bottom;
        Rectangle_Intersect((MenuRect *)&clip, (MenuRect *)&old);
        SDKGraphics_setClip(gl, (MenuClip *)&clip);
        DrawChildren(gl, dx, dy - offset - drag);
        SDKGraphics_setClip(gl, &old);
    }
}

static inline bool HasBit(u32 state, u32 bit)
{
    return state & bit;
}

s32 ScrollText::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    if (content_height <= 0 || child_count == 0)
        return 0;
    s32 took = 0;
    if (state && content_height > rect.Height()) {
        if (!dragging && bar->Touch(state, x, y)) {
            offset = bar->offset;
            took = 1;
        } else {
            bar->Touch(0, x, y);
            if ((HasBit(state, 1) || !drag_frames) && !dragging && INSIDE(x, y, rect)) {
                last_y = y;
                total = 0;
                drag = 0;
                drag_frames = 0;
                fling = 0;
            } else if (dragging) {
                total += y - last_y;
                drag += y - last_y;
                last_y = y;
                drag_frames++;
            }
            if ((state & 4) && INSIDE(x, y, rect))
                dragging = true;
            if (dragging && (state & 2)) {
                offset += drag;
                last_y = 0;
                total = 0;
                if (ABS(drag) / MAX(drag_frames, 1) > 10 && drag_frames < 10)
                    fling = drag;
                drag = 0;
                drag_frames = 0;
                dragging = false;
                took = 1;
            }
        }
    } else {
        if (fling) {
            if (fling > 0) {
                fling -= fling > 4 ? 5 : fling;
                offset += fling / 10;
            } else {
                fling += ABS(fling) < 5 ? ABS(fling) : 5;
                offset -= ABS(fling) / 10;
            }
        }
        if (offset > 0) {
            offset -= offset > 17 ? offset / 3 : 5;
            fling /= 2;
        }
        if (offset < rect.Height() - content_height) {
            s32 over = rect.Height() - content_height - offset;
            offset += over > 17 ? over / 3 : 5;
            fling /= 2;
        }
        bar->Touch(state, x, y);
    }
    bar->offset = offset + drag;
    if (dragging)
        took = 1;
    if (took) {
        CBaseMenu::Update(state, 0, 0);
        return took;
    }
    CBaseMenu *child = first_child;
    for (s32 i = 0; i < child_count; i++) {
        if (child->y + child->rect.Height() + offset < this->y ||
                child->y + offset > this->y + rect.Height()) {
            child->Update(state, 0, 0);
        } else {
            s32 result = child->Update(state, x, y - offset);
            if (result) {
                took = result;
                state = 0;
                x = 0;
                y = 0;
            }
        }
        child = child->next;
    }
    return took;
}
