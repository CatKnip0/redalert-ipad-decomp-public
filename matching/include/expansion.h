// CExpansionPoint: a place a building can be set up on. Its base, CDecorator, is in decorator.h.
#ifndef MATCHING_EXPANSION_H
#define MATCHING_EXPANSION_H
#include "game.h"

class CExpansionPoint : public CDecorator {
public:
    CExpansionPoint();
    CExpansionPoint(s32 slot);
    virtual ~CExpansionPoint();
    virtual void Update(s32 ms);
    virtual bool Render();
    virtual void Load2(CStream *stream);
    virtual u16 SaveToFile(CStream *stream, u16 crc);
    virtual void LoadFromFile(CStream *stream);
    virtual bool IsSelected() { return selected; }
    virtual void SetSelected(bool on)
    {
        if (!taken)
            selected = on;
    }
    virtual bool IsTaken() { return taken; }                                        // vt+0x164
    virtual void SetTaken(bool on)
    {
        taken = on;
        selected = 0;
    }

    s32 value;                          // 0x17c
    bool selected;                      // 0x180
    bool taken;                         // 0x181
};
#endif
