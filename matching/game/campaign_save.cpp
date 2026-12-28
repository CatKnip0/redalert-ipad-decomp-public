// How far each campaign has been played (RA_campaign.sav), and the saved-game object.
#include "types.h"

extern "C" void *PMemCopy(void *to, const void *from, u32 size);    // returns the end of what it wrote
u16 Crc16_OneShot(const void *data, s32 size);
extern bool g_LowDiskSpace;

class PFile {
public:
    PFile();
    ~PFile();
    s32 Open(const char *name, s32 mode);
    u32 Read(void *to, u32 size);
    u32 Write(const void *from, u32 size);
    void Close();
    s32 data[3];
};

class CLevelStore {
public:
    CLevelStore() : v04(true) {}
    static void CreateLSInstance();
    virtual ~CLevelStore();
    bool v04;                           // 0x04
    u32 v08;
};

struct CampaignData { s32 words[8]; };

CLevelStore *g_LevelStore;
s32 g_ProgressSoviet, g_ProgressAllied, g_ProgressJapan;

void LevelStore_Release()
{
    if (g_LevelStore) {
        delete g_LevelStore;
        g_LevelStore = 0;
    }
}

void CLevelStore_SetCampaignStatus(s32 soviet, s32 allied, s32 japan)
{
    g_ProgressSoviet = soviet;
    g_ProgressAllied = allied;
    g_ProgressJapan = japan;
}

static inline s32 Max(s32 a, s32 b) { return a < b ? b : a; }
static inline s32 Min(s32 a, s32 b) { return a < b ? a : b; }
static inline void Advance(s32 &progress, s32 chapter) { progress = Min(4, Max(progress, chapter + 1)); }

// Missions 9-13, 14-18 and 19-23 are the chapters of the three campaigns.
void AdvanceCampaignProgress(s32 level, s32 campaign)
{
    s32 chapter = -1;
    switch (level) {
    case 9: chapter = 0; break;
    case 10: chapter = 1; break;
    case 11: chapter = 2; break;
    case 12: chapter = 3; break;
    case 13: chapter = 4; break;
    case 14: chapter = 0; break;
    case 15: chapter = 1; break;
    case 16: chapter = 2; break;
    case 17: chapter = 3; break;
    case 18: chapter = 4; break;
    case 19: chapter = 0; break;
    case 20: chapter = 1; break;
    case 21: chapter = 2; break;
    case 22: chapter = 3; break;
    case 23: chapter = 4; break;
    }
    if (chapter < 0)
        return;
    switch (campaign) {
    case 0:
        Advance(g_ProgressSoviet, chapter);
        break;
    case 1:
        Advance(g_ProgressAllied, chapter);
        break;
    case 2:
        Advance(g_ProgressJapan, chapter);
        break;
    }
}

void CLevelStore_SaveCampaign()
{
    if (!g_LowDiskSpace) {
        CampaignData data;
        PMemCopy(PMemCopy(PMemCopy(&data, &g_ProgressSoviet, 4), &g_ProgressAllied, 4), &g_ProgressJapan, 4);
        PFile file;
        if (file.Open("RA_campaign.sav", 14) == 0) {
            u16 crc = Crc16_OneShot(&data, 12);
            file.Write(&crc, 2);
            file.Write(&data, 12);
            file.Close();
        }
    }
}

void CLevelStore_LoadCampaign()
{
    g_ProgressSoviet = 0;
    g_ProgressAllied = 0;
    g_ProgressJapan = 0;
    PFile file;
    if (file.Open("RA_campaign.sav", 1) == 0) {
        u16 crc;
        if (file.Read(&crc, 2) != 2) {
            file.Close();
        } else {
            CampaignData data;
            u32 read = file.Read(&data, 12);
            file.Close();
            if (read == 12 && crc == Crc16_OneShot(&data, 12)) {
                PMemCopy(&g_ProgressSoviet, &data.words[0], 4);
                PMemCopy(&g_ProgressAllied, &data.words[1], 4);
                PMemCopy(&g_ProgressJapan, &data.words[2], 4);
            }
        }
    }
}

CLevelStore::~CLevelStore() {}

void CLevelStore::CreateLSInstance()
{
    g_LevelStore = new CLevelStore;
}
