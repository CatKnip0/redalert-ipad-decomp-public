// What level_info.xml says about a level.
#include "types.h"
#include "tinyxml_min.h"

extern "C" u32 PStrLen(const char *text);
extern "C" char *PStrCpy(char *to, const char *from);
extern "C" s32 PStrCmp(const char *a, const char *b) __attribute__((pure));    // shows in the order around its calls
extern "C" void PFree(void *at);
extern "C" char *PStrDup(const char *text);
extern "C" void *PMemSet(void *to, s32 value, u32 size);

struct NameValue {                      // a table ends with a null name; an empty name matches anything
    s32 value;
    const char *name;
};

NameValue g_SideNames[] = {
    {0, "CONTROL_USER"},
    {1, "CONTROL_AI"},
    {-1, ""},
};
NameValue g_FactionNames[] = {
    {0, "FACTION_SOVIET"},
    {1, "FACTION_ALLIED"},
    {2, "FACTION_JAPAN"},
    {3, "FACTION_RANDOM"},
    {-1, ""},
};
NameValue g_SuperWeaponRestrictionNames[] = {
    {0, "SW_RESTRICT_NONE"},
    {1, "SW_RESTRICT_NUKE"},
    {2, "SW_RESTRICT_WEATHER"},
    {4, "SW_RESTRICT_PSIONIC_DETONATOR"},
    {-1, ""},
};
// No closing entry: a name that is not here makes the search run on into what follows the table.
NameValue g_RadarMapNames[] = {
    {73, "RADAR_RUSSIAN1"},
    {74, "RADAR_RUSSIAN2"},
    {75, "RADAR_RUSSIAN3"},
    {76, "RADAR_RUSSIAN4"},
    {77, "RADAR_RUSSIAN5"},
    {78, "RADAR_ALLIED1"},
    {79, "RADAR_ALLIED2"},
    {80, "RADAR_ALLIED3"},
    {81, "RADAR_ALLIED4"},
    {82, "RADAR_ALLIED5"},
    {83, "RADAR_JAPAN1"},
    {84, "RADAR_JAPAN2"},
    {85, "RADAR_JAPAN3"},
    {86, "RADAR_JAPAN4"},
    {87, "RADAR_JAPAN5"},
    {88, "RADAR_SKIRMISH1"},
    {89, "RADAR_SKIRMISH2"},
    {90, "RADAR_SKIRMISH3"},
    {91, "RADAR_SKIRMISH4"},
    {92, "RADAR_SKIRMISH5"},
    {93, "RADAR_SKIRMISH6"},
    {94, "RADAR_SKIRMISH7"},
    {95, "RADAR_SKIRMISH8"},
};

class CLevelInfo {
public:
    CLevelInfo();
    virtual ~CLevelInfo();
    void AddScript(const char *name);
    void CleanLI();
    void InitLI();
    void LoadInfo(const char *file);
    static s32 GetKey(const NameValue *table, const char *name);

    bool not_winter;                    // 0x04
    s32 faction[2];                     // 0x08
    s32 money[2];                       // 0x10
    s32 command_points[2];              // 0x18
    s32 build_points[2];                // 0x20
    s32 story_script, ai_script, v30;   // 0x28
    char *scripts[40];                  // 0x34
    s32 script_count;                   // 0xd4
    s32 buildings_restricted;           // 0xd8
    s32 units_restricted[2];            // 0xdc
    s32 superweapons_restricted;        // 0xe4
    char *terrain_sprite, *terrain_image, *optimized_image;     // 0xe8
    s32 width, height;                  // 0xf4
    char *tilemap_file, *collision_file, *light_height_file, *entities_file, *minimap_file;     // 0xfc
    char *briefing_script;              // 0x110
    s32 radar_map;                      // 0x114
    char *path;                         // 0x118
};

void CLevelInfo::AddScript(const char *name)
{
    s32 at = script_count;
    scripts[at] = new char[PStrLen(name) + 1];
    PStrCpy(scripts[script_count], name);
    script_count++;
}

void CLevelInfo::CleanLI()
{
    for (s32 i = 0; i < 40; i++) {
        if (scripts[i])
            delete[] scripts[i];
        scripts[i] = 0;
    }
    PFree(terrain_sprite);
    terrain_sprite = 0;
    PFree(terrain_image);
    terrain_image = 0;
    PFree(optimized_image);
    optimized_image = 0;
    PFree(tilemap_file);
    tilemap_file = 0;
    PFree(collision_file);
    collision_file = 0;
    PFree(light_height_file);
    light_height_file = 0;
    PFree(entities_file);
    entities_file = 0;
    PFree(briefing_script);
    briefing_script = 0;
    PFree(path);
    path = 0;
    PFree(minimap_file);
    minimap_file = 0;
}

CLevelInfo::~CLevelInfo()
{
    CleanLI();
}

void CLevelInfo::InitLI()
{
    story_script = -1;
    ai_script = -1;
    v30 = -1;
    radar_map = -1;
    not_winter = 0;
    script_count = 0;
    buildings_restricted = 0;
    units_restricted[0] = 0;
    units_restricted[1] = 0;
    superweapons_restricted = 0;
    terrain_sprite = 0;
    terrain_image = 0;
    optimized_image = 0;
    width = 0;
    height = 0;
    tilemap_file = 0;
    collision_file = 0;
    light_height_file = 0;
    entities_file = 0;
    briefing_script = 0;
    path = 0;
    minimap_file = 0;
    PMemSet(faction, 0, sizeof faction);
    PMemSet(money, 0, sizeof money);
    PMemSet(command_points, 0, sizeof command_points);
    PMemSet(build_points, 0, sizeof build_points);
    PMemSet(scripts, 0, sizeof scripts);
}

CLevelInfo::CLevelInfo()
{
    InitLI();
}

void CLevelInfo::LoadInfo(const char *file)
{
    if (!path || PStrCmp(file, path)) {
        CleanLI();
        InitLI();
        path = PStrDup(file);
        s32 number = 0;
        TiXmlDocument document(file);
        document.LoadFile(TIXML_ENCODING_UNKNOWN);
        TiXmlNode *root = document.FirstChild("LevelInfo");
        TiXmlNode *node = 0;
        while ((node = root->IterateChildren(node)) != 0) {
            const char *name = node->Value();
            if (node->Type() == TiXmlNode::ELEMENT) {
                TiXmlElement *element = (TiXmlElement *)node;
                if (!PStrCmp(name, "Player")) {
                    long side = GetKey(g_SideNames, element->Attribute("control"));
                    TiXmlNode *child = 0;
                    while ((child = node->IterateChildren(child)) != 0) {
                        const char *key = child->Value();
                        // sic: the type of the outer node, not of this one
                        if (node->Type() == TiXmlNode::ELEMENT) {
                            TiXmlElement *item = (TiXmlElement *)child;
                            if (!PStrCmp(key, "Faction")) {
                                faction[side] = GetKey(g_FactionNames, item->Attribute("value"));
                            } else if (!PStrCmp(key, "Money")) {
                                item->Attribute("value", &number);
                                money[side] = number;
                            } else if (!PStrCmp(key, "CommandPoints")) {
                                item->Attribute("value", &number);
                                command_points[side] = number;
                            } else if (!PStrCmp(key, "BuildPoints")) {
                                item->Attribute("value", &number);
                                build_points[side] = number;
                            }
                        }
                    }
                } else if (!PStrCmp(name, "StoryScript")) {
                    element->Attribute("value", &number);
                    story_script = number;
                } else if (!PStrCmp(name, "AIScript")) {
                    element->Attribute("value", &number);
                    ai_script = number;
                } else if (!PStrCmp(name, "BriefingScript")) {
                    briefing_script = PStrDup(element->Attribute("value"));
                } else if (!PStrCmp(name, "Script")) {
                    AddScript(element->Attribute("value"));
                } else if (!PStrCmp(name, "BuildingsRestricted")) {
                    element->Attribute("value", &number);
                    buildings_restricted = number;
                } else if (!PStrCmp(name, "UnitsRestricted")) {
                    element->Attribute("value1", &number);
                    units_restricted[0] = number;
                    element->Attribute("value2", &number);
                    units_restricted[1] = number;
                } else if (!PStrCmp(name, "SuperWeaponsRestricted")) {
                    superweapons_restricted =
                        GetKey(g_SuperWeaponRestrictionNames, element->Attribute("value"));
                    if (superweapons_restricted == -1)
                        superweapons_restricted = 0;
                } else if (!PStrCmp(name, "RadarMap")) {
                    radar_map = GetKey(g_RadarMapNames, element->Attribute("value"));
                } else if (!PStrCmp(name, "Terrain")) {
                    TiXmlNode *child = 0;
                    while ((child = node->IterateChildren(child)) != 0) {
                        const char *key = child->Value();
                        if (node->Type() == TiXmlNode::ELEMENT) {
                            TiXmlElement *item = (TiXmlElement *)child;
                            if (!PStrCmp(key, "Tileset")) {
                                terrain_sprite = PStrDup(item->Attribute("sprite"));
                                const char *image = item->Attribute("image");
                                terrain_image = PStrDup(image);
                                s32 length = PStrLen(image);
                                not_winter = 1;
                                for (s32 i = 0; i < length; i++)
                                    if (image[i] == 'w' && i + 5 < length && image[i + 5] == 'r')
                                        not_winter = 0;
                                optimized_image = PStrDup(item->Attribute("optimized_image"));
                                item->Attribute("width", &number);
                                width = number;
                                item->Attribute("height", &number);
                                height = number;
                            } else if (!PStrCmp(key, "Tilemap")) {
                                tilemap_file = PStrDup(item->Attribute("value"));
                            } else if (!PStrCmp(key, "CollisionMap")) {
                                collision_file = PStrDup(item->Attribute("value"));
                            } else if (!PStrCmp(key, "LightAndHeightMap")) {
                                light_height_file = PStrDup(item->Attribute("value"));
                            } else if (!PStrCmp(key, "Entities")) {
                                entities_file = PStrDup(item->Attribute("value"));
                            } else if (!PStrCmp(key, "Minimap")) {
                                const char *value = item->Attribute("value");
                                if (!value)
                                    minimap_file = 0;
                                else
                                    minimap_file = PStrDup(value);
                            }
                        }
                    }
                }
            }
        }
    }
}

s32 CLevelInfo::GetKey(const NameValue *table, const char *name)
{
    for (; table->name && PStrCmp(table->name, "") && PStrCmp(table->name, name); table++)
        ;
    return table->name ? table->value : -1;
}
