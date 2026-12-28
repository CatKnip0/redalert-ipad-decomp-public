// The game's calls that play sound: effects from an entity's own channel, and the queue of spoken lines.
#include "audio.h"
#include "unit.h"
#include "combat.h"

extern PRand g_Random;
s32 g_VoiceLastFlushTime;
const void *Utils_GetBuildingName(s32 type, s32 faction);

struct HudMessage { s32 text, name, ms; };
__attribute__((weak)) void cFastCQueue_tHUDText_EnQ(void *list, HudMessage *message);
__attribute__((weak)) void cHUDData_AddBlip(CSelectionManager *selection, const PVector3 &at, s32 kind);
struct SoundOwner { u8 pad_0[0x7c]; AudioDevice *sound; };      // CRedAlert3

#define DEVICE (((SoundOwner *)g_RedAlert3)->sound)
#define CHANNEL(entity) ((PCMPlayer *)(entity)->sound_channel)

AudioMessageQuerry<16> *AudioMessageQuerry_instance();
void PlayEvaEvent(s32 event, s32 priority);
void PlayEvaEventCooldown(s32 event, s32 priority, s32 *last, s32 wait);
void Event_querry_unique_sound(s32 a, s32 b, s32 c, s32 priority);

__attribute__((weak)) void AudioMessageQuerry_update(AudioMessageQuerry<16> *queue)
{
    if (queue->count && !(queue->flags & PLAY_ACTIVE)) queue->Play(queue->DeQ(), PLAY_RESTART, queue->device, 0x10000);
}

__attribute__((weak)) void Event_selected_unit_goto(CEntity *unit)
{
    if (!unit) return;
    if (unit->type == 28 || (u32)(unit->type - 5) <= 1)
        Event_querry_unique_sound(40, 41, 42, 3);
    else
        ((CUnit *)unit)->PlayMoveStartSound();
}

__attribute__((weak)) void Event_unit_selected(CEntity *unit)
{
    if (!unit) return;
    switch (unit->type) {
    case 5:
    case 6:
    case 28:
        Event_querry_unique_sound(43, 44, 45, 3);
    }
}

static inline void Announce(CSelectionManager *manager, s32 text, s32 name, s32 ms)
{
    HudMessage message;
    message.text = text;
    message.name = name;
    message.ms = ms;
    cFastCQueue_tHUDText_EnQ((u8 *)manager + 0x1a44, &message);
}

__attribute__((weak)) void Event_building_capture(CEntity *building)
{
    if (!building) return;
    if (building->type == 13) {
        PlayEvaEvent(5, 3);
        Announce(g_SelectionManager, 540, -1, 5000);
    } else if (building->type == 16) {
        PlayEvaEvent(6, 3);
        Announce(g_SelectionManager, 524, -1, 5000);
    } else if (building->type == 15) {
        Announce(g_SelectionManager, 525, -1, 5000);
    } else if (building->type == 8) {
        PlayEvaEvent(7, 3);
        Announce(g_SelectionManager, 515, -1, 5000);
    } else if (building->GetAllegiance() == 1) {
        PlayEvaEvent(8, 3);
    } else {
        PlayEvaEvent(9, 3);
        Announce(g_SelectionManager, 538, (s32)Utils_GetBuildingName(building->GetSubType(), g_PlayerFaction), 5000);
    }
    cHUDData_AddBlip(g_SelectionManager, building->position, 6);
}

__attribute__((weak)) void Voice_BridgeRepaired()
{
    PlayEvaEvent(12, 2);
    Announce(g_SelectionManager, 489, -1, 5000);
}

__attribute__((weak)) void Event_querry_unique_sound(s32 a, s32 b, s32 c, s32 priority, s32 *last, s32 wait)
{
    u32 pick = g_Random() * 3 >> 16;
    PlayEvaEventCooldown(pick == 0 ? a : pick == 1 ? b : c, priority, last, wait);
}

__attribute__((weak)) void Event_unit_atack(CEntity *unit, CEntity *target)
{
    if (!unit) return;
    if (unit->GetAllegiance() != 0) return;
    if (target) {
        switch (unit->type) {
        case 6:
            if (target->kind == 6) {
                Event_querry_unique_sound(34, 35, 36, 3);
                break;
            }
        case 5:
        case 28:
            Event_querry_unique_sound(31, 32, 33, 3);
        }
    } else {
        switch (unit->type) {
        case 5:
        case 6:
        case 28:
            Event_querry_unique_sound(37, 38, 39, 3);
        }
    }
}

__attribute__((weak)) void Event_querry_unique_sound(s32 a, s32 b, s32 c, s32 priority)
{
    u32 pick = g_Random() * 3 >> 16;
    PlayEvaEvent(pick == 0 ? a : pick == 1 ? b : c, priority);
}

__attribute__((weak)) void PlayEvaEventCooldown(s32 event, s32 priority, s32 *last, s32 wait)
{
    s32 now = PGetTime();
    if (now - *last >= wait) {
        *last = now;
        PlayEvaEvent(event, priority);
    }
}

__attribute__((weak)) void PlayEvaEvent(s32 event, s32 priority)
{
    if (g_IsIOS4Plus) {
        s32 now = time(0);
        if (now - g_VoiceLastFlushTime > 4) {
            AudioMessageQuerry_instance()->Clear();
            g_VoiceLastFlushTime = now;
        }
        if (g_SoundHandles[event] && (u32)(event - 31) <= 2) AudioMessageQuerry_instance()->Clear();
    }
    if (g_SoundHandles[event]) AudioMessageQuerry_instance()->Enqueue(g_SoundHandles[event], priority, 1);
}

__attribute__((weak)) AudioMessageQuerry<16> *AudioMessageQuerry_instance()
{
    static AudioMessageQuerry<16> queue(0);
    return &queue;
}

__attribute__((weak)) void Event_building_fire(CEntity *entity)
{
    if (!entity) return;
    if (!entity->IsVisible()) return;
    switch (entity->type) {
    case 5:
    case 6:
        if (entity->faction == 1) {
            Event_play_reseted_sound(56, entity);
            return;
        }
        Event_play_reseted_sound(100, 101, entity);
        return;
    case 10:
    case 11:
    case 12:
        if (entity->faction == 1) {
            Event_play_reseted_sound(80, 81, 82, entity);
            return;
        }
        Event_play_reseted_sound(96, 97, entity);
        return;
    }
}

__attribute__((weak)) void Event_bullet_explode(CEntity *projectile)
{
    if (!projectile) return;
    if (!projectile->IsVisible()) return;
    u32 bullet = ((ProjectileRecord *)projectile->waypoint)->bullet;
    if (bullet == 12 || bullet - 20 <= 4) Event_play_reseted_sound(63, projectile);
}

__attribute__((weak)) void Event_play_reseted_sound(s32 a, s32 b, CEntity *entity)
{
    if (!entity) return;
    if (g_SoundHandles[a] && g_SoundHandles[b]) {
        u32 pick = g_Random() * 2 >> 16;
        Event_play_reseted_sound(pick == 0 ? a : b, entity);
    } else
        Event_play_reseted_sound(a, entity);
}

__attribute__((weak)) void Event_play_reseted_sound(s32 a, s32 b, s32 c, CEntity *entity)
{
    if (!entity) return;
    g_Random();
    if (g_SoundHandles[a] && g_SoundHandles[b] && g_SoundHandles[c]) {
        u32 pick = g_Random() * 3 >> 16;
        Event_play_reseted_sound(pick == 0 ? a : pick == 1 ? b : c, entity);
    } else
        Event_play_reseted_sound(a, entity);
}

__attribute__((weak)) void Event_play_sound(s32 sound, CEntity *entity)
{
    if (entity && g_SoundHandles[sound])
        CHANNEL(entity)->Play(g_SoundHandles[sound], 0, DEVICE, 0x10000);
}

__attribute__((weak)) void Event_play_reseted_sound(s32 sound, CEntity *entity)
{
    if (entity && g_SoundHandles[sound])
        CHANNEL(entity)->Play(g_SoundHandles[sound], PLAY_RESTART, DEVICE, 0x10000);
}

__attribute__((weak)) void PCMPlayer::Play(IPCMAudioSource *what, s32 how, AudioDevice *device, s32 loudness)
{
    u32 was = flags;
    flags = (was | (how & ~(PLAY_ACTIVE | PLAY_STOP | PLAY_RESTART))) & ~PLAY_STOP;
    if (was & PLAY_ACTIVE) {
        if (!(how & PLAY_RESTART) && sound == what) return;
    } else {
        volume = loudness;
        sound = what;
        position = 0;
        device->play(this);
        return;
    }
    volume = loudness;
    sound = what;
    position = 0;
}
