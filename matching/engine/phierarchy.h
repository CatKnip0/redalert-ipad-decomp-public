#ifndef ENGINE_PHIERARCHY_H
#define ENGINE_PHIERARCHY_H
#include "plib.h"

class PHierarchyNode {
public:
    enum { ON_HEAP = 0x40000000 };              // the parent deletes it
    PHierarchyNode();
    virtual ~PHierarchyNode();
    virtual PHierarchyNode *Clone(bool children);           // vt+0x08
    static s32 CloneHierarchy(PHierarchyNode *from, PHierarchyNode *to);
    s32 CopyData(PHierarchyNode *from, bool children);
    PHierarchyNode *child, *next;               // 0x04, 0x08
    u32 id;                                     // 0x0c
    u32 flags;                                  // 0x10
};
#endif
