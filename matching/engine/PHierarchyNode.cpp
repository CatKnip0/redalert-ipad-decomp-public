#include "phierarchy.h"

PHierarchyNode::PHierarchyNode() : child(0), next(0), id(0), flags(ON_HEAP)
{
}

s32 PHierarchyNode::CloneHierarchy(PHierarchyNode *from, PHierarchyNode *to)
{
    for (PHierarchyNode *node = from->child; node; node = node->next) {
        PHierarchyNode *copy = node->Clone(false);
        if (!copy)
            return 0;
        if (!to->child)
            to->child = copy;
        else {
            PHierarchyNode *last = to->child;
            while (1) {
                if (!last->next)
                    break;
                last = last->next;
            }
            last->next = copy;
        }
        if (!CloneHierarchy(node, copy))
            return 0;
    }
    return 1;
}

s32 PHierarchyNode::CopyData(PHierarchyNode *from, bool children)
{
    if (!from)
        return 0;
    id = from->id;
    flags = from->flags;
    if (children && !CloneHierarchy(from, this))
        return 0;
    return 1;
}

PHierarchyNode *PHierarchyNode::Clone(bool children)
{
    PHierarchyNode *copy = new PHierarchyNode;
    if (!copy->CopyData(this, children)) {
        delete copy;
        return 0;
    }
    return copy;
}

PHierarchyNode::~PHierarchyNode()
{
    for (PHierarchyNode *node = child, *after; node; node = after) {
        after = node->next;
        if (node->flags & ON_HEAP)
            delete node;
    }
}
