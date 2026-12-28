// A picture, an animation or a text at a fixed place; many of them have their own drawing, picked by their number.
#include "menu_items.h"

s32 XSprite_GetAnimFrameId(cSprite *sprite, s32 animation, s32 step);
extern TextStr *g_MenuText;

void CMenuMarker::SetupLayout(InStream *in)
{
    sprite = SDKInputStream_read(in);
    frame = SDKInputStream_read(in);
    anim = SDKInputStream_read(in);
    text_id = SDKInputStream_readShort(in);
    anchor = SDKInputStream_read(in);
    if (isIPad())
        label_font = SDKInputStream_readInt(in);
    else
        label_font = SDKInputStream_readShort(in);
    if (flags & 4)
        anim_player = new AnimPlayer;
}

void CMenuMarker::DrawPermanentMarker(GLES *gl, s32 dx, s32 dy)
{
    s32 at_x = x - dx, at_y = y - dy;
    if (flags & 4)
        CSpriteActor_DrawCrtAnim(anim_player, gl, at_x, at_y);
    if (flags & 8) {
        if (menu_id == 1104 || menu_id == 227) {
            if (menu_manager->GetVar(PARAM_LEVEL) > 0) {
                XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x + 1, at_y + 1, Scale(0x16666, 0x16666));
                XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, Scale(0x16666, 0x16666));
            }
        } else if (menu_id == 1506) {
            if (isIPad())
                XSprite_DrawFrame(g_SpriteTable[3], frame, at_x, at_y, 0);
            else
                XSprite_DrawFrame(g_SpriteTable[3], frame, at_x, at_y, Scale(0x11999, 0x11999));
        } else if (menu_id == 2603) {
            gl->forced_mode = 15;
            SET_COLOUR(gl, 0xd0ffffff);
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, Scale(0x19999, 0x23333));
            gl->forced_mode = 0;
        } else if (menu_id == 2005 || menu_id == 2402) {
            gl->forced_mode = 15;
            SET_COLOUR(gl, 0xff3276ff);
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            gl->forced_mode = 0;
        } else if (menu_id == 3101) {
            gl->forced_mode = 15;
            SET_COLOUR(gl, 0xff8888ff);
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            gl->forced_mode = 0;
        } else if (sprite == 20 && frame == 0) {
            gl->forced_mode = 15;
            SET_COLOUR(gl, 0xffff0000);
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            gl->forced_mode = 0;
        } else if (sprite == 5 && frame == 0) {
            gl->forced_mode = 15;
            SET_COLOUR(gl, 0xffaa88ff);
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            gl->forced_mode = 0;
        } else if (menu_id == 3501) {
            if (menu_manager->current_screen->menu_id == 1 || menu_manager->current_screen->menu_id == 39)
                XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
            else
                XSprite_DrawFrame(g_SpriteTable[sprite], frame + 1, at_x, at_y, 0);
        } else {
            XSprite_DrawFrame(g_SpriteTable[sprite], frame, at_x, at_y, 0);
        }
    }
    if ((flags & 16) && text_id >= 0) {
        s32 mode = gl->forced_mode;
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        g_MenuText = CTextManager_FetchText(text_id, g_MenuText);
        if (menu_id == 324 && SDKUtils_getCurrentLanguage() == 5)
            at_y += 3;
        SDKUtils_drawString(g_MenuText, at_x, at_y, anchor);
        gl->forced_mode = mode;
    }
}

s32 CMenuMarker::Update(u32 state, s32 x, s32 y)
{
    if (!IsVisible() || !IsEnabled())
        return 0;
    if (state) {
        if ((state & 6) == 2 &&
                CRedAlert3_collPointBox(x, y, rect.x0 - 5, rect.y0 - 5, rect.x1 + 10 - rect.x0, rect.y1 + 10 - rect.y0))
            Menu_FrontEndEvent(menu_manager, this);
    }
    if (flags & 4) {
        anim_player->Update();
        if (anim_player->HasEnded() || anim_player->animation != anim)
            anim_player->AI_Init(sprite, anim);
    }
    return CBaseMenu::Update(state, x, y);
}

CMenuMarker::~CMenuMarker()
{
    delete anim_player;
}

CMenuMarker::CMenuMarker(MenuManager *menus) : CBaseMenu(menus)
{
    anchor = 0;
    template_id = 4;
    flags = 0;
    sprite = -1;
    frame = -1;
    anim = -1;
    text_id = -1;
    anim_player = 0;
}

CMenuMarker *CMenuMarker::Create(MenuManager *menus)
{
    return new CMenuMarker(menus);
}

// Markers whose text or picture is made by the program.
void CMenuMarker::ApplyIdRules(GLES *gl, s32 dx, s32 dy)
{
    s32 at_x = x - dx, at_y = y - dy;
    s32 mode = gl->forced_mode;
    switch (menu_id) {
    case 1103: {                        // the name of the level
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        s32 id = menu_manager->GetVar(PARAM_LEVEL) + 717;
        if (menu_manager->GetVar(PARAM_LEVEL) > 8)
            id = menu_manager->GetVar(PARAM_LEVEL) + 694;
        g_MenuText = CTextManager_FetchText(id, g_MenuText);
        SDKUtils_drawString(g_MenuText, at_x, at_y, anchor);
        break;
    }
    case 226: {                         // the name of the level or of the downloaded map
        if (menu_manager->GetVar(PARAM_LEVEL) < 0)
            return;
        if (menu_manager->GetVar(PARAM_LEVEL) == 24 && menu_manager->GetVar(PARAM_DOWNLOADED_MAP) >= 3000) {
            SDKUtils_drawString(g_CustomMapTitles[g_CustomMapIndex][g_Language], at_x, at_y, anchor);
        } else {
            CTextManager_SetCurrentFont(g_TextManager, label_font);
            s32 id = menu_manager->GetVar(PARAM_LEVEL) + 717;
            if (menu_manager->GetVar(PARAM_LEVEL) > 8)
                id = menu_manager->GetVar(PARAM_LEVEL) + 694;
            g_MenuText = CTextManager_FetchText(id, g_MenuText);
            SDKUtils_drawString(g_MenuText, at_x, at_y, anchor);
        }
        break;
    }
    case 1503:
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        gl->forced_mode = 15;
        if (menu_manager->GetVar(17) == 5)
            SET_COLOUR(gl, 0xffffffff);
        else
            SET_COLOUR(gl, 0xffff0000);
        g_MenuText = CTextManager_FetchText(menu_manager->GetVar(17) + 419, g_MenuText);
        SDKUtils_drawString(g_MenuText, at_x, at_y, anchor);
        gl->forced_mode = 0;
        break;
    case 3201: case 3302: {             // loading a network game: this side
        MenuRect size = XSprite_RectFrame(g_SpriteTable[0], 2, 0, 0, 0);
        s32 w = size.Width(), h = size.Height();
        XSprite_DrawModule(g_SpriteTable[0], 3, at_x - w / 2, at_y - h / 2, 0);
        XSprite_DrawArcModule(g_SpriteTable[0], 2, at_x - w / 2, at_y - h / 2, 0, LOADING->loading + 1);
        break;
    }
    case 3301: case 3202: {             // the other side
        MenuRect size = XSprite_RectFrame(g_SpriteTable[0], 2, 0, 0, 0);
        s32 w = size.Width(), h = size.Height();
        XSprite_DrawModule(g_SpriteTable[0], 3, at_x - w / 2, at_y - h / 2, 0);
        XSprite_DrawArcModule(g_SpriteTable[0], 2, at_x - w / 2, at_y - h / 2, 0, LOADING->remote_loading + 1);
        break;
    }
    case 2810: {                        // the name of this device
        menu_manager->string_buffer->setLength(0);
        menu_manager->string_buffer->append(LOADING->host_name);
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        s16 *lines = new s16[8];
        MenuRect size;
        if (g_SpriteTable[17])
            size = XSprite_RectFrame(g_SpriteTable[17], frame, 0, 0, 0);
        SDKUtils_wrapString(menu_manager->string_buffer, lines, size.Width(), '|');
        DrawText(menu_manager->string_buffer, lines, 1, 1, at_x, at_y, anchor);
        delete[] lines;
        break;
    }
    case 2811: {                        // the name of the other player
        if (OPPONENT_WIFI->state != WIFI_CONNECTED)
            break;
        menu_manager->string_buffer->setLength(0);
        menu_manager->string_buffer->append(OPPONENT_WIFI->peer_name);
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        s16 *lines = new s16[8];
        MenuRect size;
        if (g_SpriteTable[17])
            size = XSprite_RectFrame(g_SpriteTable[17], frame, 0, 0, 0);
        SDKUtils_wrapString(menu_manager->string_buffer, lines, size.Width(), '|');
        DrawText(menu_manager->string_buffer, lines, 1, 1, at_x, at_y, anchor);
        delete[] lines;
        break;
    }
    case 2905: {                        // one to five dots while waiting
        s64 now = PTickCount();
        menu_manager->string_buffer->setLength(0);
        s64 dots = now / 500 % 5 + 1;
        for (s64 i = 0; i < dots; i++)
            menu_manager->string_buffer->append(".");
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        SDKUtils_drawString(menu_manager->string_buffer, at_x + ((rect.x1 - rect.x0) >> 1), at_y, anchor & ~2);
        break;
    }
    case 2906:
        if (g_GameClient->server_count) {
            menu_manager->string_buffer->setLength(0);
            menu_manager->string_buffer->append(OPPONENT_WIFI->peer_name);
            CTextManager_SetCurrentFont(g_TextManager, label_font);
            SDKUtils_drawString(menu_manager->string_buffer, at_x, at_y, anchor);
        }
        break;
    case 2812: {
        s64 now = PTickCount();
        menu_manager->string_buffer->setLength(0);
        s64 dots = now / 500 % 5 + 1;
        for (s64 i = 0; i < dots; i++)
            menu_manager->string_buffer->append(".");
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        SDKUtils_drawString(menu_manager->string_buffer, at_x + ((rect.x1 - rect.x0) >> 1), at_y, anchor & ~2);
        break;
    }
    case 3015: {
        s64 now = PTickCount();
        menu_manager->string_buffer->setLength(0);
        s64 dots = now / 500 % 5 + 1;
        for (s64 i = 0; i < dots; i++)
            menu_manager->string_buffer->append(".");
        CTextManager_SetCurrentFont(g_TextManager, label_font);
        SDKUtils_drawString(menu_manager->string_buffer, at_x + ((rect.x1 - rect.x0) >> 1), at_y, anchor & ~2);
        break;
    }
    }
    gl->forced_mode = mode;
}

void CMenuMarker::Draw(GLES *gl, s32 dx, s32 dy)
{
    if (IsVisible()) {
        DrawPermanentMarker(gl, dx, dy);
        ApplyIdRules(gl, dx, dy);
        CBaseMenu::Draw(gl, dx, dy);
    }
}

void CMenuMarker::PrepareComponent()
{
    if (menu_id == 0x5e2)
        frame = (menu_manager->GetVar(PARAM_LEVEL) - 9) % 2;
    else if (menu_id == 0x89a)
        sprite = g_PlayerFaction + 26;
    rect.x0 = 0;
    rect.x1 = 0;
    rect.y0 = 0;
    rect.y1 = 0;
    CBaseMenu::PrepareComponent();
    if (flags & 8) {
        switch (menu_id) {
        case 1507:
            frame = menu_manager->GetVar(17);
            break;
        case 61:
            sprite = menu_manager->GetVar(PARAM_PLAYER_FACTION) + 26;
            break;
        }
        if (g_SpriteTable[sprite]) {
            XSprite_RectFrame(g_SpriteTable[sprite], frame, 0, 0, 0);
            TAKE_FRAME_BOUNDS(rect);
        }
        rect.Offset(x, y);
    }
    if (flags & 4) {
        if (g_MenuThemeFlag) {
            if (sprite == 17 && anim == 0) {
                sprite = 8;
                anim = 0;
            }
        } else {
            if (sprite == 8 && anim == 0) {
                anim = 0;
                sprite = 17;
            }
        }
        if (g_SpriteTable[sprite]) {
            anim_player->AI_Init(sprite, anim);
            s32 shown = XSprite_GetAnimFrameId(g_SpriteTable[sprite], anim, anim_player->step);
            XSprite_RectFrame(g_SpriteTable[sprite], shown, 0, 0, 0);
            s32 bottom = g_FrameBounds.y1, right = g_FrameBounds.x1, left = g_FrameBounds.x0, top = g_FrameBounds.y0;
            rect.x0 = left;
            rect.x1 = right;
            rect.y0 = top;
            rect.y1 = bottom;
            rect.Offset(x, y);
            anim_player->AI_Init(sprite, anim);
        }
    }
    if ((flags & 16) && text_id >= 0) {
        g_MenuText = CTextManager_FetchText(text_id, g_MenuText);
        rect.x1 = SDKUtils_getStringSize(g_MenuText);
        rect.y1 = SDKUtils_getLineSize();
        if (anchor) {
            s32 half = -rect.x1 >> 1;
            rect.x0 += half;
            rect.x1 += half;
        }
        rect.Offset(x, y);
    }
}
