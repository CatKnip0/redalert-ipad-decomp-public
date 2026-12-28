// The list of downloaded maps: file "map_index", loaded once at the start.
#include "types.h"
#include "pfile.h"

extern "C" void _PMemCopy(void *to, const void *from, s32 size);
extern "C" void *memset(void *to, s32 value, u32 size);

struct CAppString { ~CAppString(); s32 rep; };
#define LANGUAGES 6
static const char FOLDER[] = "levels/";
static const char SLASH[] = "/";
static const char ENDING[] = "_level_info.xml";

class MapIndex {
public:
    MapIndex();
    ~MapIndex();
    static s32 Find(u32 id);
    bool Contains(u32 id);
    void Load();
    void LoadIfPresent();
    static bool present;                // 0x1047dc
    static u8 v01;
    static char **paths;                // 0x1047e0: levels/NAME/NAME_level_info.xml
    static char **names;                // 0x1047e4
    static char *v08;                   // 0x1047e8
    static CAppString ***titles;        // 0x1047ec: of each language
    static s32 *ids;                    // 0x1047f0
    static s32 v18;
    static u32 count;                   // 0x1047f8
    static s32 text_map;                // 0x104800: whose texts are being loaded
    static bool v28;
};

MapIndex::MapIndex()
{
    count = 0;
    v18 = 0;
    text_map = -1;
    v01 = 2;
    v28 = false;
    paths = 0;
    names = 0;
    titles = 0;
    present = false;
}

s32 MapIndex::Find(u32 id)
{
    for (u32 i = 0; i != count; i++) {
        if (ids[i] == id)
            return i;
    }
    return -1;
}

bool MapIndex::Contains(u32 id)
{
    for (u32 i = 0; i != count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}

void MapIndex::Load()
{
    PFile *file = new PFile;
    file->Open("map_index", 1);
    file->Read(&count, 4);
    paths = new char *[count];
    names = new char *[count];
    ids = new s32[count];
    titles = new CAppString **[count];
    for (u32 i = 0; i < count; i++) {
        file->Read(&ids[i], 4);
        ids[i] *= 100;
        ids[i] += 3001 + i * 10;
        titles[i] = new CAppString *[LANGUAGES];
        s32 length;
        file->Read(&length, 4);
        names[i] = new char[length + 1];
        names[i][length] = 0;
        file->Read(names[i], length);
        paths[i] = new char[length * 2 + 24];
        memset(paths[i], 0, length * 2 + 24);
        s32 at = 0;
        _PMemCopy(paths[i] + at, FOLDER, sizeof(FOLDER) - 1);
        at += sizeof(FOLDER) - 1;
        _PMemCopy(paths[i] + at, names[i], length);
        at += length;
        _PMemCopy(paths[i] + at, SLASH, sizeof(SLASH) - 1);
        at += sizeof(SLASH) - 1;
        _PMemCopy(paths[i] + at, names[i], length);
        at += length;
        _PMemCopy(paths[i] + at, ENDING, sizeof(ENDING) - 1);
    }
    file->Close();
    delete file;
}

void MapIndex::LoadIfPresent()
{
    PFile file;
    if (file.Open("map_index", 1)) {
        present = false;
        return;
    }
    file.Close();
    present = true;
    Load();
}

MapIndex::~MapIndex()
{
    for (u32 i = 0; i < count; i++) {
        for (s32 language = 0; language < LANGUAGES; language++) {
            if (titles[i][language]) {
                delete titles[i][language];
                titles[i][language] = 0;
            }
        }
        delete[] titles[i];
        titles[i] = 0;
        delete[] paths[i];
        paths[i] = 0;
        delete[] names[i];
        names[i] = 0;
    }
    delete[] titles;
    titles = 0;
    delete[] paths;
    paths = 0;
    delete[] names;
    names = 0;
    delete[] ids;
    ids = 0;
    delete[] v08;
    v08 = 0;
}

bool MapIndex::present;
u8 MapIndex::v01;
char **MapIndex::paths;
char **MapIndex::names;
char *MapIndex::v08;
CAppString ***MapIndex::titles;
s32 *MapIndex::ids;
s32 MapIndex::v18;
u32 MapIndex::count;
s32 MapIndex::text_map;
bool MapIndex::v28;
