// CDecorator (scenery) and the classes built on it: garrisons here, bridges and animated scenery in entities.h,
// expansion points in expansion.h. Part of game.h.
#ifndef MATCHING_DECORATOR_H
#define MATCHING_DECORATOR_H

struct GLES;

class CDecorator : public CEntity {
public:
    CDecorator();
    CDecorator(s32 slot);
    virtual ~CDecorator();
    virtual void Update(s32 ms);
    virtual bool Render();
    s32 Render(GLES *gl);                 // the real signature of vt+0x0c
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit);
    virtual void Init2(bool a);
    virtual void ReAdd2Scene();
    virtual void TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote);
    virtual void Load2(CStream *stream);
    virtual bool IsExplozible() { return destructible; }
    virtual void SetVisible(bool on)
    {
        drawn = on;
        if (!on)
            flags |= FLAG_HIDDEN;
        else
            flags &= ~FLAG_HIDDEN;
    }
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual void Release() {}                                                  // vt+0x158
    virtual void ReInit();                                                       // vt+0x15c
    virtual bool NeedHit() { return IsExplozible(); }                           // vt+0x160

    void v15c() { ReInit(); }
    s32 GetColorScheme();

    u8 pad_11d[0x120 - 0x11d];
    PVector3 corners[4];                // 0x120: the flat picture on the ground
    fixed uv[4][2];                     // 0x150
    s32 texture;                        // 0x170
    union {
        s16 mesh;                       // 0x174, -1: the flat picture
        s16 name;
    };
    bool destructible;                  // 0x176
    u8 pad_177;
    s32 fuse_ms;                        // 0x178, -1: not burning
};

class CGarrison : public CDecorator {   // a building units can go into, and the outpost on an expansion point
public:
    CGarrison(s32 slot);
    virtual ~CGarrison();
    virtual void Update(s32 ms);
    virtual bool Render();
    s32 Render(GLES *gl);
    virtual void CheckFOW();
    virtual void Init2(bool deployed);
    virtual void Destructor();
    virtual void TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote);
    virtual void Load2(CStream *stream);
    virtual bool GarrisonBld_AddUnit(s32 slot);
    virtual bool GarrisonBld_IsOccupied() { return occupant_count > 0; }
    virtual CEntity *GarrisonBld_RemoveUnitByGarrsionId(s32 place);
    virtual void GarrisonBld_RemoveUnitByLevelId(s32 slot);
    virtual void GarrisonBld_Evacuate(bool silent);
    virtual bool GarrisonBld_IsFriendly(s32 unit_owner)
    {
        if (owner == 2 || owner == 3)
            return true;
        return owner == unit_owner;
    }
    virtual void SellBuilding();
    virtual s32 GetSubType() { return 14; }
    virtual bool IsSelected() { return selected; }
    virtual void SetSelected(bool on) { selected = on; }
    virtual s32 GetCommands() { return occupant_count > 0 ? 4 : 0; }
    virtual void AddLife(s32 add) { hp += add; }
    virtual void SetLife(s32 to) { hp = to; }
    virtual fixed GetFOWRange() { return reveal_radius; }
    virtual s32 GetSelFrame() { return bracket_stamp; }
    virtual void SetSelFrame(s32 stamp) { bracket_stamp = stamp; }
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual void ReInit();
    virtual bool NeedHit() { return true; }
    virtual s32 GetHp()                                                             // vt+0x164
    {
        if (!destructible_building)
            return GarrisonBld_IsOccupied() ? 1 : -1;
        return hp;
    }
    virtual s32 GetMaxTargetHp()                                                    // vt+0x168
    {
        if (!destructible_building)
            return GarrisonBld_IsOccupied() ? 1 : -1;
        return max_hp;
    }
    virtual void v16c(s32 to)          // vt+0x16c: the owner stays when the building empties
    {
        keep_owner = true;
        owner = to;
    }

    void KeepOwner(s32 to) { v16c(to); }
    void ReCount();
    void SetFlagColour();
    bool Garrison(s32 slot);

    s32 reserve;                        // 0x17c: an expansion point's money, -1 without end
    union {
        s16 capacity;                   // 0x180: 1 to 5
        s16 v180;
    };
    bool selected;                      // 0x182
    bool keep_owner;                    // 0x183: stays with its owner when empty
    union {
        bool destructible_building;     // 0x184: has hit points of its own
        bool placed_by_vehicle;
    };
    s32 hp;                             // 0x188
    s32 max_hp;                         // 0x18c
    s32 occupants[5];                   // 0x190: unit slots, -1 free
    PVector3 windows[20];               // 0x1a4
    s32 window_count;                   // 0x294
    PVector3 flag_pos;                  // 0x298
    CMeshKeyFrameAnimation *flag;       // 0x2a4
    CMeshKeyFrameAnimation *colours;    // 0x2a8
    s32 occupant_count;                 // 0x2ac
    s32 damage_pool;                    // 0x2b0: damage not yet passed on to the occupants
    fixed reveal_radius;                // 0x2b4
    s32 bracket_stamp;                  // 0x2b8
};
#endif
