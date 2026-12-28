// A button with a sprite animation and a label.
#include "menu_items.h"

bool MenuButton::CanBeSelected()
{
    return true;
}

s32 MenuButton::SelectComponent(CBaseMenu *item)
{
    if (parent)
        return parent->SelectComponent(this);
    else
        return Menu_FrontEndEvent(menu_manager, this);
}

MenuButton::~MenuButton()
{
    if (text) {
        delete text;
        text = 0;
    }
}

#define TOUCHED() CRedAlert3_collPointBox(x, y, rect.x0 - 2, rect.y0 - 2, rect.x1 + 4 - rect.x0, rect.y1 + 4 - rect.y0)

s32 MenuButton::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    if (!anim.HasEnded())
        anim.Update();
    anim_2.Update();
    if (menu_manager->IsDelayed())
        return 0;
    if (state) {
        if (state & 1) {
            if (drag_new) {
                if (TOUCHED()) {
                    pressed = true;
                    pressed_over = true;
                    if (click_anim != -1)
                        anim.AI_Init(sprite, click_anim);
                }
                drag_new = false;
            } else if (!pressed && !pressed_over && TOUCHED()) {
                pressed = true;
                pressed_over = true;
                if (click_anim != -1)
                    anim.AI_Init(sprite, click_anim);
            }
        }
        if (state & 4) {
            if (pressed) {
                if (TOUCHED()) {
                    if (!pressed_over && click_anim != -1)
                        anim.AI_Init(sprite, click_anim);
                    pressed_over = true;
                } else {
                    pressed_over = false;
                }
            }
            drag_total.x += x - last_touch.x;
            drag_total.y += y - last_touch.y;
        }
        if (state & 2) {
            if (pressed && TOUCHED()) {
                if (click_anim != -1) {
                    anim.AI_Init(sprite, click_anim);
                    menu_manager->LockInput(anim.GetTotalFrames());
                }
                SelectComponent(this);
                Select();
                pressed = false;
                pressed_over = false;
                drag_new = true;
                return 1;
            }
        }
        last_touch.x = x;
        last_touch.y = y;
    } else {
        drag_total.x = 0;
        drag_total.y = 0;
        last_touch.x = 0;
        last_touch.y = 0;
        pressed = false;
        pressed_over = false;
        drag_new = true;
    }
    if (pressed_over) {
        anim_3.Update();
        return pressed_over;
    }
    return 0;
}

void MenuButton::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (!IsVisible())
        return;
    s32 at_x = x - dx, at_y = y - dy;
    if (menu_id == 2101 && g_RedAlert3->online == 1) {
        if (IsEnabled()) {
            if (g_Flag103cb4)
                g_Flag103cb4 = false;
        } else {
            if (g_Flag103cb4) {
                g_Flag103cb4 = false;
                Enable();
            }
        }
    }
    if (menu_id == 2101 && g_RedAlert3->online == 0)
        Enable();
    if (!IsEnabled()) {
        gl->forced_mode = 15;
        SDKGraphics_color(gl, 128, 128, 128, 255);
    }
    if (!anim.HasEnded()) {
        switch (menu_id) {
        case 701:
            AnimPlayer_DrawScaled(&anim, gl, at_x, at_y, Scale(0x10000, 0x16666));
            break;
        case 702:
            if (isIPad())
                AnimPlayer_DrawScaled(&anim, gl, at_x, at_y, Scale(0x26666, 0x10000));
            else
                AnimPlayer_DrawScaled(&anim, gl, at_x, at_y, Scale(0x16666, 0x18000));
            break;
        case 750: case 751: case 752:
            AnimPlayer_DrawScaled(&anim, gl, 450, at_y, Scale(0x20000, 0x10000));
            break;
        default:
            CSpriteActor_DrawCrtAnim(&anim, gl, at_x, at_y);
            break;
        }
    } else if (IsSelected() && (frame == 15 || (isIPad() && frame == 96))) {
        XSprite_DrawFrame(g_SpriteTable[sprite], frame + 1, at_x, at_y, 0);
    } else {
        switch (menu_id) {
        case 701:
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, Scale(0x10000, 0x16666));
            break;
        case 702:
            if (isIPad())
                XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, Scale(0x26666, 0x10000));
            else
                XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, Scale(0x16666, 0x18000));
            break;
        case 750: case 751: case 752:
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, 450, at_y, Scale(0x20000, 0x10000));
            break;
        default:
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            break;
        }
    }
    if (!IsEnabled())
        gl->forced_mode = 0;
    if (text_id >= 0 || menu_id == 2904) {
        s32 mode = gl->forced_mode;
        CTextManager_SetCurrentFont(g_TextManager, font);
        if (!IsEnabled()) {
            gl->forced_mode = 15;
            SDKGraphics_color(gl, 128, 128, 128, 255);
        }
        if (IsSelected() && frame == 15) {
            gl->forced_mode = 15;
            SDKGraphics_color(gl, 255, 255, 255, 255);
        }
        DrawText(text, (s16 *)wrap, 1, *(s16 *)wrap, label_x - dx, label_y - dy, (s16)text_flags);
        gl->forced_mode = mode;
    }
    if (!IsEnabled())
        gl->forced_mode = 0;
}

void MenuButton::PrepareComponent()
{
    if (menu_id == 808) {
        if (APP->sound->cooperative_levels() == 1) {
            Disable();
            text_id = 733;
        } else {
            Enable();
            text_id = 734;
        }
    }
    anim.Restart();
    if (menu_id == 62 || menu_id == 2101)
        sprite = menu_manager->GetVar(PARAM_PLAYER_FACTION) + 26;
    PMemSet(&wrap, 0, sizeof wrap);
    MenuRect size;
    if (g_SpriteTable[sprite]) {
        size = XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
        bounds.CopyFromParticle(size);
        rect = bounds;
    }
    if (menu_id == 325 && g_Difficulty == 0)
        Select();
    if (menu_id == 326 && g_Difficulty == 1)
        Select();
    if (menu_id == 327 && g_Difficulty == 2)
        Select();
    if (text_id >= 0) {
        if (text) {
            delete text;
            text = 0;
        }
        if (menu_id == 701) {
            if (menu_manager->SliderFieldForId(this))
                text_id = 871;
            else
                text_id = 870;
        }
        if (menu_id == 2904) {
            text = new TextStr(64, 0);
            text->setLength(0);
            text->append(g_GameClient->servers[GetIndex(-1)].name);
        } else {
            text = CTextManager_FetchText(text_id, text);
        }
        CTextManager_SetCurrentFont(g_TextManager, font);
        if (menu_id < 750 || menu_id > 752)
            text_flags = 16;
        label_x = x;
        label_y = y;
        if (label_align == 1) {
            if (menu_id == 702) {
                if (isIPad())
                    SDKUtils_wrapString(text, (s16 *)wrap, (size.x1 - size.x0) * 2.4, '|');
                else
                    SDKUtils_wrapString(text, (s16 *)wrap, (size.x1 - size.x0) * 1.4, '|');
            } else if (menu_id >= 750 && menu_id <= 752) {
                SDKUtils_wrapString(text, (s16 *)wrap, (size.x1 - size.x0) * 2.0, '|');
            } else {
                SDKUtils_wrapString(text, (s16 *)wrap, size.x1 - size.x0, '|');
            }
            text_flags |= 2;
        } else if (label_align & 4) {
            SDKUtils_wrapString(text, (s16 *)wrap, 1000, '|');
            label_x = x + bounds.x1 + 2;
            text_flags |= 1;
            rect.x1 += SDKUtils_getStringSize(text);
        } else if (label_align & 16) {
            SDKUtils_wrapString(text, (s16 *)wrap, 1000, '|');
            label_y = y + bounds.y1;
            text_flags = 2;
            rect.y1 += SDKUtils_getLineSize();
        }
    }
    rect.Offset(x, y);
}

MenuButton::MenuButton(MenuManager *menus) : CBaseMenu(menus)
{
    template_id = 2;
    sprite = 0;
    frame = 0;
    text_id = -1;
    pressed_over = false;
    pressed = false;
    drag_new = true;
    drag_total.x = 0;
    drag_total.y = 0;
    last_touch.x = 0;
    last_touch.y = 0;
    text = 0;
    label_align = 0;
    text_flags = 16;
}

MenuButton *MenuButton::Create(MenuManager *menus)
{
    return new MenuButton(menus);
}

void MenuButton::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    frame = SDKInputStream_read(in);
    text_id = SDKInputStream_readShort(in);
    font = isIPad() ? SDKInputStream_readInt(in) : SDKInputStream_readShort(in);
    label_align = SDKInputStream_read(in);
    click_anim = SDKInputStream_read(in);
    if (g_SpriteTable[sprite]) {
        XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
        TAKE_FRAME_BOUNDS(rect);
    }
    rect.Offset(x, y);
}

CBaseMenu *MenuButton::Clone()
{
    MenuButton *copy = new MenuButton(menu_manager);
    copy->child_count = child_count;
    copy->x = x;
    copy->y = y;
    copy->menu_id = menu_id;
    copy->flags = flags;
    copy->sprite = sprite;
    copy->frame = frame;
    copy->text_id = text_id;
    copy->font = font;
    copy->label_align = label_align;
    XSprite_RectFrame(g_SpriteTable[copy->sprite], copy->frame, 0, 0, 0);
    copy->rect.y1 = g_FrameBounds.y1;
    copy->rect.x1 = g_FrameBounds.x1;
    copy->rect.x0 = g_FrameBounds.x0;
    copy->rect.y0 = g_FrameBounds.y0;
    copy->rect.Offset(copy->x, copy->y);
    return copy;
}

void MenuButton::ChangePosition(s32 to_x, s32 to_y)
{
    if (menu_id >= 750 && menu_id <= 752) {
        rect.x1 = 900;
        to_x = 450;
    }
    rect.Offset(-x, -y);
    label_x = label_x - x + to_x;
    x = to_x;
    label_y = label_y - y + to_y;
    y = to_y;
    rect.Offset(x, y);
    if (menu_id >= 750 && menu_id <= 752)
        rect.x0 = 85;
}
