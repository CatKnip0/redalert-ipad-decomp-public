// ISceneNode: what the scene draws; CEntity derives from it. The defaults do nothing.
#include "types.h"

class ISceneNode {
public:
    virtual ~ISceneNode();
    virtual bool IsEntity();
    virtual void CheckFOW();
    virtual void CheckEmpty();
};

bool ISceneNode::IsEntity()
{
    return false;
}

void ISceneNode::CheckFOW()
{
}

void ISceneNode::CheckEmpty()
{
}

ISceneNode::~ISceneNode()
{
}
