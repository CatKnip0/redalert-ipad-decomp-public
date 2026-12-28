// Free functions of the interface code.
#include "game.h"
#include "entities.h"

class CTextManager;

CEntity *Level_GetEntityById(s32 kind, s32 id);

#define SLOTS10(p) virtual void p##0(); virtual void p##1(); virtual void p##2(); virtual void p##3(); virtual void p##4(); \
    virtual void p##5(); virtual void p##6(); virtual void p##7(); virtual void p##8(); virtual void p##9();

// CBridge as this function sees it: IsUsable() answers with a bool (entities.h says s32).
class CStandingBridge {
public:
    SLOTS10(a) SLOTS10(b) SLOTS10(c) SLOTS10(d) SLOTS10(e) SLOTS10(f) SLOTS10(g) SLOTS10(h)
    virtual void i0(); virtual void i1(); virtual void i2(); virtual void i3(); virtual void i4();
    virtual void i5(); virtual void i6(); virtual void i7(); virtual void i8();
    virtual bool IsUsable();                                                      // vt+0x164
};

s32 CControlBridge_IsUsable(CEntity *hut)
{
    CStandingBridge *bridge = (CStandingBridge *)Level_GetEntityById(-1, ((CControlBridge *)hut)->bridges[0]);
    return bridge ? bridge->IsUsable() : false;
}

void Stub_3c8a0(CTextManager *, s32)
{
}
