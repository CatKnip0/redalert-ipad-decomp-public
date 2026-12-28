// The reader of PNG pictures.
#ifndef ENGINE_PPNG_H
#define ENGINE_PPNG_H
#include "psurface.h"
#include "zlib.h"

class PPNGLoader {
public:
    enum { INFLATING = 1, KEYED = 2, BUFFER = 0x1000 };
    enum { GREY_ONLY, RGB = 2, INDEXED, GREY_ALPHA, RGB_ALPHA = 6 };
    PPNGLoader(PStream &from);
    ~PPNGLoader();
    static s32 CheckSignature(const u8 *data);
    PSurface *ObtainSurface();
    s32 ReadIDAT(void *to, s32 size);
    s32 SetColorKeyFromBuf(PSurface *surface);
    s32 LoadChunks(PSurface *surface);
    s32 LoadHeader(s32 flags);
    s32 Load(s32 flags, s32 x, s32 y, PSurface *into);
    PStream *stream;            // 0x00
    PSurface *surface;          // 0x04
    PGraphicsFormat format;     // 0x08: of the file
    PSurfaceFormat to;          // 0x0c
    PPalette *palette;          // 0x10
    u8 *alpha;                  // 0x14
    u8 *rows;                   // 0x18: the row being read and the one above it
    u32 width, height;          // 0x1c
    u8 colorType;               // 0x24
    u8 depth;                   // 0x25: bits a sample
    s32 left;                   // 0x28: bytes of the chunk not read yet
    s32 waiting;                // 0x2c: bytes of the buffer not used yet
    u32 flags;                  // 0x30
    u8 buffer[BUFFER];          // 0x34
    u8 *next;                   // 0x1034
    z_stream z;                 // 0x1038
};

// What true colour pictures become.
#define TRUE_COLOR_FORMAT(to, flags) \
    if ((flags) & 0x2000) { \
        if ((flags) & 0x200) \
            to = SURFACE_888; \
        else \
            to = SURFACE_8888; \
    } else if ((flags) & 0x800) \
        to = SURFACE_888; \
    else if ((flags) & 0x1000) \
        to = SURFACE_8888; \
    else \
        to = SURFACE_565

void pol_filter_decode_paeth(u8 *row, const u8 *above, s32 size, s32 pixel);
#endif
