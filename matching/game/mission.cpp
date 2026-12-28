// A mission was won: the campaign goes on, and the voice says so.
#include "types.h"

class AudioMessageQuerry { public: void Enqueue(s32 sound, s32 a, s32 b); };
AudioMessageQuerry *AudioMessageQuerry_instance();
void AdvanceCampaignProgress(s32 level, s32 campaign);
void CLevelStore_SaveCampaign();
extern s32 g_LevelIndex, g_PlayerFaction;
extern s32 g_SoundHandles[];

void Event_win()
{
    AdvanceCampaignProgress(g_LevelIndex, g_PlayerFaction);
    CLevelStore_SaveCampaign();
    AudioMessageQuerry_instance()->Enqueue(g_SoundHandles[0x1d], 1, 1);
}
