#ifndef ENGINE_PIFF_H
#define ENGINE_PIFF_H
#include "pstream.h"

class PIFFReader {
public:
    struct Form { u32 id, size, left; };
    void SkipForm();
    u32 v00;
    Form forms[4];          // 0x04: the open ones
    s32 depth;              // 0x34
    s32 v38;
    s32 inChunk;            // 0x3c
    s32 v40;
    PStream *stream;        // 0x44
};
#endif
