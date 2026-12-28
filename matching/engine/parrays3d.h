// Index and vertex arrays: a header with the data behind it.
#ifndef ENGINE_PARRAYS3D_H
#define ENGINE_PARRAYS3D_H
#include "plib.h"
#include <stddef.h>


struct PIndexArray3D {
    static PIndexArray3D *Create(s32 mode, s32 count, s32 type);
    s32 count;          // 0x00
    u32 buffer;         // 0x04
    u32 v08;
    u16 mode, type;     // 0x0c
    u16 flags;          // 0x10
    u16 v12;
};

struct PVertexArray3D {
    static PVertexArray3D *Create(s32 type, s32 count, s32 size, s32 more);
    const void *Data() const { return (const u8 *)(this + 1) + offset; }
    u16 type, size;     // 0x00
    s32 count, more;    // 0x04
    s32 offset;         // 0x0c: from the end of this header
};
#endif
