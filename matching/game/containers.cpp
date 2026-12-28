// Instances of the game's small containers.
#include "autovec.h"

class CParticleSystem;
class CParticleEffect;
class CBridge;
class ISceneNode;
class cBuildingShadow;
struct CFogNode;                        // what the three below hold is known only by the game's use
struct CFogRefresh;
struct CBridgeDeck;

template void CAutoVec<CParticleSystem *>::Clear();
template void CAutoVec<CParticleSystem *>::RemoveAt(s32);
template void CAutoVec<CParticleSystem *>::Free();
template s32 CAutoVec<CParticleSystem *>::Push(CParticleSystem *);
template void CAutoVec<CParticleEffect *>::Clear();
template void CAutoVec<CParticleEffect *>::RemoveAt(s32);
template void CAutoVec<CParticleEffect *>::Free();
template s32 CAutoVec<CParticleEffect *>::Push(CParticleEffect *);
template void CAutoVec<CBridge *>::Clear();
template void CAutoVec<CBridge *>::RemoveAt(s32);
template void CAutoVec<CFogNode *>::RemoveAt(s32);
template void CAutoVec<CFogRefresh *>::RemoveAt(s32);
template s32 CAutoVec<CFogNode *>::Push(CFogNode *);
template s32 CAutoVec<CBridgeDeck *>::Push(CBridgeDeck *);
template void CAutoVec<CBridge *>::Free();
template void CAutoVec<s32>::Clear();
template void CAutoVec<s32>::Free();
template void CAutoVec<ISceneNode *>::Clear();
template void CAutoVec<ISceneNode *>::Free();
template void CAutoVec<cBuildingShadow *>::Clear();
template void CAutoVec<cBuildingShadow *>::Free();

// A singly linked list with a head node.
template <class T> class CList {
public:
    virtual ~CList() {}
    void RemoveAt(s32 index);
    void Clear();
    CList *next;                        // 0x04
};

template <class T> void CList<T>::RemoveAt(s32 index)
{
    CList *at = this;
    for (s32 i = 0; at && i < index; i++)
        at = at->next;
    if (at) {
        CList *gone = at->next;
        at->next = gone->next;
        delete gone;
    }
}

template <class T> void CList<T>::Clear()
{
    s32 count = 0;
    for (CList *at = next; at; at = at->next)
        count++;
    for (s32 i = 0; i < count; i++)
        RemoveAt(0);
}

template class CList<ISceneNode *>;

struct SHookAnim;

struct PMatrix3D;
struct PVector3;
struct SMesh;
class cHUDItem;
class cColPair;
class CUnit;
template void CAutoVec<cColPair *>::Clear();
template void CAutoVec<cHUDItem *>::Clear();
template void CAutoVec<cHUDItem *>::RemoveAt(s32);
template void CAutoVec<CUnit *>::Clear();
template s32 CAutoVec<CFogRefresh *>::Push(CFogRefresh *);
template void CAutoVec<SMesh *>::Free();
template void CAutoVec<SHookAnim *>::Free();
template void CAutoVec<PMatrix3D *>::Free();
template void CAutoVec<u8 *>::Free();
template void CAutoVec<s32 *>::Free();
template void CAutoVec<PVector3 *>::Free();
template s32 CAutoVec<SHookAnim *>::Push(SHookAnim *);
template s32 CAutoVec<PMatrix3D *>::Push(PMatrix3D *);
template s32 CAutoVec<s32 *>::Push(s32 *);
template s32 CAutoVec<u8 *>::Push(u8 *);
template s32 CAutoVec<PVector3 *>::Push(PVector3 *);
template s32 CAutoVec<SMesh *>::Push(SMesh *);

struct SmePositions { SmePositions(); CAutoVec<PVector3 *> *list; u8 *data; };
SmePositions::SmePositions()
{
    list = new CAutoVec<PVector3 *>(16, 16);
}

struct Event { s32 v[3]; };
struct EventRing {
    Event *DeQ();
    Event *events;
    s32 v04;
    s32 count;                          // 0x08
    s32 read;                           // 0x0c
    s32 mask;                           // 0x10
};

Event *EventRing::DeQ()
{
    count--;
    if (count < 0)
        count = 0;
    s32 at = read;
    read = (at + 1) & mask;
    return &events[at];
}
