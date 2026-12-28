#include "pstreams.h"

void operator delete(void *);

bool PStreamVFS::IsOpen() const
{
    return true;
}

s32 PStreamVFS::Read(void *to, s32 size)
{
    if ((u32)at >= file->size)
        return 0;
    if (this != vfs->current) {
        s32 where = file->offset + at;
        if (vfs->stream->Seek(where, 0) != where)
            return -1;
        vfs->current = this;
    }
    if ((u32)(at + size) > file->size)
        size = file->size - at;
    s32 done = vfs->stream->Read(to, size);
    if (done > 0)
        at += done;
    return done;
}

s32 PStreamVFS::Write(const void *from, s32 size)
{
    if ((u32)at >= file->size)
        return -1;
    if (this != vfs->current) {
        s32 where = file->offset + at;
        if (vfs->stream->Seek(where, 0) != where)
            return -1;
        vfs->current = this;
    }
    if ((u32)(at + size) > file->size)
        size = file->size - at;
    s32 done = vfs->stream->Write(from, size);
    if (done > 0)
        at += done;
    return done;
}

s32 PStreamVFS::Seek(long offset, s32 from)
{
    s32 to;
    if (from == 1) {
        if (offset == 0)
            return at;
        to = file->offset + at + offset;
    } else if (from == 2)
        to = file->offset + file->size + offset;
    else
        to = file->offset + offset;
    if (to < (s32)file->offset)
        return -1;
    if (to > (s32)(file->offset + file->size))
        to = file->offset + file->size;
    at = to - file->offset;
    if (this == vfs->current) {
        s32 now = vfs->stream->Seek(to, 0);
        if (now < (s32)file->offset)
            return 0;
        return now - file->offset;
    }
    return to - file->offset;
}

s32 PStreamVFS::Size() const
{
    return file->size;
}

s32 PVFS::Hash(const char *name, s32 ignoreCase)
{
    const u8 *p = (const u8 *)name;
    if (*p == '\\' || *p == '/')
        p++;
    s32 hash = 0;
    u8 c;
    if (ignoreCase) {
        while ((c = *p)) {
            p++;
            if (c == '\\')
                c = '/';
            else if (c >= 'a' && c <= 'z')
                c -= 'a' - 'A';
            hash = hash * 67 + c - 113;
        }
    } else {
        while ((c = *p)) {
            p++;
            if (c == '\\')
                c = '/';
            hash = hash * 67 + c - 113;
        }
    }
    return hash;
}

PVFS::PVFS() : flags(0), count(0), files(0), stream(0), current(0)
{
}

PVFS::~PVFS()
{
    if (flags & OWNER)
        delete stream;
    delete[] files;
}

void PVFS::Close()
{
    if (flags & OWNER)
        delete stream;
    stream = 0;
    delete[] files;
    files = 0;
    count = 0;
    flags = 0;
}

bool PVFS::Init()
{
    u8 tag[4];
    if (stream && stream->IsOpen() && stream->Read(tag, 4) == 4 && TAG_IS(tag, 'F', 'U', 'F', 'S')) {
        s32 version = stream->Get32();
        count = stream->Get32();
        if (count > 0) {
            files = new FAT[count];
            if (files) {
                if (stream->Read(files, count * sizeof(FAT)) != (s32)(count * sizeof(FAT))) {
                    delete[] files;
                    files = 0;
                } else {
                    if (version < 0)
                        flags |= IGNORE_CASE;
                    return 1;
                }
            }
        }
    }
    Close();
    return 0;
}

bool PVFS::OpenVFS(PStream *from, s32 owner, s32 inMemory)
{
    Close();
    flags = owner ? OWNER : 0;
    if (inMemory)
        flags |= IN_MEMORY;
    stream = from;
    return Init();
}

PVFS::FAT *PVFS::Find(u32 hash)
{
    s32 low = 0, high = count - 1, middle = -1;
    while (low <= high) {
        middle = low + ((high - low) >> 1);
        if (files[middle].hash < hash)
            low = middle + 1;
        else if (files[middle].hash == hash)
            break;
        else
            high = middle - 1;
    }
    if (middle >= 0 && middle < count && files[middle].hash == hash)
        return &files[middle];
    return 0;
}

PStreamVFS::PStreamVFS(PVFS *vfs, PVFS::FAT *file) : vfs(vfs), file(file), at(0)
{
}

PStream *PVFS::Open(u32 hash, s32 mode)
{
    if (!stream)
        return 0;
    FAT *file = Find(hash);
    if (!file)
        return 0;
    if (flags & IN_MEMORY) {
        u8 *data = ((PMemStream *)stream)->GetPointer(file->offset, 0);
        if (TAG_IS(data, 'P', 'L', 'Z', 'P'))
            return new PZStream(data, file->size, 1);
        return new PMemStream(data, file->size);
    }
    if (stream->Seek(file->offset, 0) != (s32)file->offset)
        return 0;
    current = new PStreamVFS(this, file);
    if (current) {
        u8 tag[4];
        s32 done = current->Read(tag, 4);
        if (done == 4) {
            if (TAG_IS(tag, 'P', 'L', 'Z', 'P')) {
                current->Seek(0, 0);
                PZStream *unpacked = new PZStream(current, 1);
                if (unpacked && unpacked->IsOpen()) {
                    unpacked->TransferOwnership();
                    return unpacked;
                }
                delete unpacked;
                delete current;
                current = 0;
            } else
                current->Seek(0, 0);
        } else if (done > 0)
            current->Seek(0, 0);
    }
    return current;
}

PStream *PVFS::Open(const char *name, s32 mode)
{
    return Open(Hash(name, flags & IGNORE_CASE), mode);
}

PStreamVFS::~PStreamVFS()
{
    if (this == vfs->current)
        vfs->current = 0;
}

bool PVFS::OpenVFS(const char *name)
{
    Close();
    return OpenVFS(new PFile(name, 1), 1, 0);
}
