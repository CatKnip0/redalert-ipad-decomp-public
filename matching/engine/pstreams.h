// The library's files, packed streams and the packed file system.
#ifndef ENGINE_PSTREAMS_H
#define ENGINE_PSTREAMS_H
#include "pstream.h"

class PVFS;

class PFile : public PStreamSeekable {
public:
    PFile();
    PFile(const char *name, s32 mode);
    virtual ~PFile();
    virtual bool IsOpen() const;
    virtual s32 Read(void *to, s32 size);
    virtual s32 Write(const void *from, s32 size);
    virtual s32 Seek(long offset, s32 from);
    virtual s32 Size() const;
    s32 Open(const char *name, s32 mode);       // 0 when it opened. mode: 1 read, 2 write, 4 truncate, 8 create, 16 exclusive
    void Close();
    static s32 Delete(const char *name, s32 mode);
    s32 file;               // 0x04
    PStream *packed;        // 0x08: the file inside the packed file system
};

struct z_stream_s;

class PZStream : public PStreamSeekable {
public:
    enum { WRITE = 2, RAW = 0x40000000, OWNER = 0x80000000 };
    PZStream(void *data, long size, s32 mode);
    PZStream(PStream *stream, s32 mode);
    virtual ~PZStream();
    virtual bool IsOpen() const;
    virtual s32 Read(void *to, s32 size);
    virtual s32 Write(const void *from, s32 size);
    virtual s32 Seek(long offset, s32 from);
    virtual s32 Size() const;
    void TransferOwnership();
    void Cleanup();
    void InitRead();
    void InitWrite();
    static PStream *DoOpen(PStream *stream, s32 mode);      // unpacks when the stream begins with PLZP
    static PStream *Open(const char *name, s32 mode);
    PStream *stream;        // 0x04
    u32 flags;              // 0x08
    s32 size;               // 0x0c: unpacked
    s32 packedSize;         // 0x10
    u32 waiting;            // 0x14: bytes of the buffer not used yet
    s32 start;              // 0x18: where the packed data begins, -1 when the stream cannot seek
    s32 at;                 // 0x1c
    s32 status;             // 0x20: zlib's last answer
    z_stream_s *z;          // 0x24
    u8 *buffer;             // 0x28
    u8 *next;               // 0x2c
};

class PVFS {
public:
    struct FAT { u32 offset, hash, size; };
    enum { OWNER = 1, IN_MEMORY = 2, IGNORE_CASE = 4 };
    PVFS();
    ~PVFS();
    static s32 Hash(const char *name, s32 ignoreCase);
    void Close();
    bool Init();
    bool OpenVFS(PStream *stream, s32 owner, s32 inMemory);
    bool OpenVFS(const char *name);
    FAT *Find(u32 hash);
    PStream *Open(u32 hash, s32 mode);
    PStream *Open(const char *name, s32 mode);
    u32 flags;              // 0x00
    s32 count;              // 0x04
    FAT *files;             // 0x08
    PStream *stream;        // 0x0c
    PStream *current;       // 0x10: the file the stream stands in
};

class PStreamVFS : public PStreamSeekable {
public:
    PStreamVFS(PVFS *vfs, PVFS::FAT *file);
    virtual ~PStreamVFS();
    virtual bool IsOpen() const;
    virtual s32 Read(void *to, s32 size);
    virtual s32 Write(const void *from, s32 size);
    virtual s32 Seek(long offset, s32 from);
    virtual s32 Size() const;
    PVFS *vfs;              // 0x04
    PVFS::FAT *file;        // 0x08
    s32 at;                 // 0x0c
};
#endif
