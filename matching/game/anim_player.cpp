// The animation player of the menu buttons and markers: a sprite, an animation, a step and the time left on it.
#include "level.h"
#include "game.h"
#include "mesh.h"

class cSprite;
extern cSprite **g_SpriteTable;
void XSprite_SetGraphics(void *batch);
void XSprite_DrawAnimFrame(cSprite *sprite, s32 animation, s32 step, s32 x, s32 y, s32 flags);
void Sprite_DrawAnimStepScaled(cSprite *sprite, s32 animation, s32 step, s32 x, s32 y, s32 flags, s32 scale);
s32 XSprite_GetAnimLength(cSprite *sprite, s32 animation);
s32 XSprite_GetAnimFrameTime(cSprite *sprite, s32 animation, s32 step);
s32 XSprite_GetAnimTime(cSprite *sprite, s32 animation);

AnimPlayer::AnimPlayer()
{
    sprite = 0;
    animation = 0;
    step = 0;
    time = 0;
}

AnimPlayer::~AnimPlayer()
{
}

s32 CSpriteActor_IsCrtAnimEnded(AnimPlayer *player)
{
    if (player->time == 0)
        return 1;
    return (player->flags >> 5) & 1;
}

void CSpriteActor_ForceEndAnim(AnimPlayer *player)
{
    player->time = 0;
    player->flags |= 0x20;
}

void AnimPlayer_DrawScaled(AnimPlayer *player, void *batch, s16 x, s16 y, s32 scale)
{
    cSprite *sprite = g_SpriteTable[player->sprite];
    XSprite_SetGraphics(batch);
    Sprite_DrawAnimStepScaled(sprite, player->animation, player->step, x, y, player->flags & 7, scale);
}

void CSpriteActor_DrawCrtAnim(AnimPlayer *player, void *batch, s16 x, s16 y)
{
    cSprite *sprite = g_SpriteTable[player->sprite];
    XSprite_SetGraphics(batch);
    XSprite_DrawAnimFrame(sprite, player->animation, player->step, x, y, player->flags & 7);
}

s32 CSpriteActor_GetDuration(AnimPlayer *player)
{
    return XSprite_GetAnimTime(g_SpriteTable[player->sprite], player->animation);
}

void CSpriteActor_UpdateCrtAnim(AnimPlayer *player)
{
    if (player->time == 0)
        return;
    if ((player->flags & 0x820) == 0x820)
        return;
    player->flags &= ~0x20;
    if (--player->time > 0)
        return;
    cSprite *sprite = g_SpriteTable[player->sprite];
    player->step++;
    if (player->step >= XSprite_GetAnimLength(sprite, player->animation)) {
        if (player->flags & 0x800) {
            player->step--;
        } else {
            player->step = 0;
            player->flags |= 0x20;
        }
    }
    u16 time = XSprite_GetAnimFrameTime(sprite, player->animation, player->step);
    player->time = time;
    if (time == 0)
        player->time = 1;
}

void CSpriteActor_SetCrtAnim(AnimPlayer *player, s8 sprite, s8 animation)
{
    player->sprite = sprite;
    player->animation = animation;
    player->step = 0;
    player->flags = 0;
    player->time = XSprite_GetAnimFrameTime(g_SpriteTable[sprite], animation, 0);
    player->flags &= ~0x20;
    cSprite *s = g_SpriteTable[player->sprite];
    s32 steps = XSprite_GetAnimLength(s, player->animation);
    if (XSprite_GetAnimFrameTime(s, player->animation, steps - 1) == 0)
        player->flags |= 0x800;
    XSprite_GetAnimFrameTime(s, 0, 0);
}
