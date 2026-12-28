// The part of the engine that is built with the game: the classes the game's own program class comes from.
#ifndef ENGINE_PGAMEAPP_H
#define ENGINE_PGAMEAPP_H
#include "pdisplay.h"

class PGameApp : public PGameDispatcher {
public:
    virtual ~PGameApp();
};

PGameDispatcher *PGameApp_Create();
#endif
