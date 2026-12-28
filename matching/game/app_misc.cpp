// The music channel, and the two kinds of opponent made on first use.
#include "app.h"
#include "player.h"

extern "C" s32 AudioSessionSetActive(u32 active);
extern "C" s32 AudioSessionSetProperty(u32 id, u32 size, const void *value);

struct OnlinePlayer : Player {
    OnlinePlayer();
    virtual void AI_Init(); virtual void AI_Clean(); virtual void AI_Release(); virtual void Update();
    u8 pad[0x838 - sizeof(Player)];
};
struct MasterAI : Player {
    virtual void AI_Init(); virtual void AI_Clean(); virtual void AI_Release(); virtual void Update();
};
extern Player *g_MasterAI, *g_OnlinePlayer;


void MusicChannel_Play(MusicChannel *channel, u32 flags, AudioDevice *audio)
{
    u32 previous = channel->flags;
    channel->flags = ((flags & ~0xe) | previous) & ~4;
    if (previous & 2) {
        if (flags & 8)
            channel->position = 0;
    } else {
        channel->position = 0;
        if ((channel->flags & 1) && audio->cooperative_levels() == 1) {
            AudioSessionSetActive(0);
            AudioSessionSetActive(1);
            u32 category = 'solo';
            AudioSessionSetProperty('acat', sizeof(category), &category);
            category = 'ambi';
            AudioSessionSetProperty('acat', sizeof(category), &category);
        }
        audio->play(channel);
    }
}

Player *OnlinePlayer_GetInstance()
{
    if (!g_OnlinePlayer)
        g_OnlinePlayer = new OnlinePlayer;
    return g_OnlinePlayer;
}

Player *MasterAI_GetInstance()
{
    if (!g_MasterAI)
        g_MasterAI = new MasterAI;
    return g_MasterAI;
}
