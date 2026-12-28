// The engine library's streams.
#ifndef ENGINE_PSTREAM_H
#define ENGINE_PSTREAM_H
#include "plib.h"


class PStream {
public:
    virtual ~PStream();
    virtual bool IsOpen() const = 0;                    // vt+0x08
    virtual s32 Read(void *to, s32 size) = 0;           // vt+0x0c
    virtual s32 Write(const void *from, s32 size) = 0;  // vt+0x10
    virtual s32 Seek(long offset, s32 from);            // vt+0x14
    virtual s32 Skip(s32 count);                        // vt+0x18
    virtual bool CanSeek() const;                       // vt+0x1c
    virtual s32 Size() const;                           // vt+0x20
    s32 GetByte();
    s32 Get16();
    s32 Get32();
};

class PStreamSeekable : public PStream {
public:
    virtual ~PStreamSeekable() {}
    virtual s32 Skip(s32 count);
    virtual bool CanSeek() const;
};

class PMemStream : public PStreamSeekable {
public:
    PMemStream(void *from, long length);
    virtual ~PMemStream() {}
    virtual bool IsOpen() const;
    virtual s32 Read(void *to, s32 size);
    virtual s32 Write(const void *from, s32 size);
    virtual s32 Seek(long offset, s32 from);
    virtual s32 Size() const;
    u8 *GetPointer(u32 at, u32 *left);
    u8 *data;       // 0x04
    s32 at;         // 0x08
    u32 size;       // 0x0c
};
#endif
