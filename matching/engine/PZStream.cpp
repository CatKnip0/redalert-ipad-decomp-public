#include "pstreams.h"
#include "zlib.h"

void operator delete(void *);

enum { BUFFER = 0x1000 };

void PZStream::TransferOwnership()
{
    flags |= OWNER;
}

bool PZStream::IsOpen() const
{
    if (stream && stream->IsOpen())
        if ((flags & WRITE) || (buffer && z))
            return true;
    return false;
}

void PZStream::Cleanup()
{
    if (z) {
        if (flags & WRITE) {
            Write("", 0);
            if (!(flags & RAW) && start >= 0) {
                stream->Seek(4, 0);
                stream->Write(&at, 4);
                stream->Write(&packedSize, 4);
            }
            deflateEnd(z);
        } else
            inflateEnd(z);
        PFree(z);
        z = 0;
    }
    PFree(buffer);
    buffer = 0;
    if (flags & OWNER) {
        delete stream;
        stream = 0;
    }
    status = Z_DATA_ERROR;
}

PZStream::~PZStream()
{
    Cleanup();
}

void PZStream::InitWrite()
{
    if (stream->CanSeek())
        start = stream->Seek(0, 1);
    buffer = next = (u8 *)PAlloc(BUFFER);
    if (!buffer)
        return;
    z = (z_stream *)PAllocZ(sizeof(z_stream));
    if (!z) {
        Cleanup();
        return;
    }
    if (flags & RAW)
        status = deflateInit2(z, 1, Z_DEFLATED, -15, 8, 0);
    else
        status = deflateInit(z, 1);
    if (status != Z_OK) {
        PFree(z);
        z = 0;
        Cleanup();
        return;
    }
    // The tag, and room for the two sizes that Cleanup fills in.
    if (!(flags & RAW) && start >= 0)
        for (s32 i = 0; i < 3; i++)
            if (stream->Write("PLZP", 4) != 4) {
                start = -1;
                Cleanup();
                return;
            }
    z->next_out = buffer;
    z->avail_out = BUFFER;
}

s32 PZStream::Size() const
{
    return size;
}

s32 PZStream::Read(void *to, s32 count)
{
    if (flags & WRITE)
        return -1;
    if (status != Z_OK) {
        if (status == Z_STREAM_END)
            return 0;
        return -1;
    }
    z->next_out = (Bytef *)to;
    z->avail_out = count;
    while (z->avail_out) {
        if (z->avail_in == 0) {
            if (waiting == 0) {
                next = buffer;
                z->avail_in = waiting = stream->Read(buffer, BUFFER);
            } else
                z->avail_in = waiting;
            z->next_in = next;
        }
        status = inflate(z, Z_SYNC_FLUSH);
        next += waiting - z->avail_in;
        waiting = z->avail_in;
        if (status != Z_OK)
            break;
    }
    count -= z->avail_out;
    at += count;
    if (status == Z_OK)
        return count;
    if (status == Z_STREAM_END) {
        if (packedSize < 0)
            packedSize = z->total_in;
        if (size < 0)
            size = at;
        return count;
    }
    if (count)
        return count;
    return -1;
}

s32 PZStream::Write(const void *from, s32 count)
{
    if (!(flags & WRITE))
        return -1;
    if (status != Z_OK) {
        if (status == Z_STREAM_END)
            return 0;
        return -1;
    }
    z->next_in = (Bytef *)from;
    z->avail_in = count;
    for (;;) {
        status = deflate(z, count == 0 ? Z_FINISH : Z_NO_FLUSH);
        if (status == Z_STREAM_END || z->avail_out == 0) {
            s32 filled = BUFFER - z->avail_out;
            if (stream->Write(buffer, filled) != filled) {
                status = Z_DATA_ERROR;
                return -1;
            }
            z->next_out = buffer;
            z->avail_out = BUFFER;
        }
        if (count == 0) {
            if (status != Z_OK)
                break;
        } else if (count > 0 && z->avail_in == 0)
            break;
    }
    if ((u32)status <= Z_STREAM_END)
        at += count;
    packedSize = z->total_out;
    if ((u32)status > Z_STREAM_END)
        return -1;
    return count;
}

s32 PZStream::Seek(long offset, s32 from)
{
    u8 skipped[512];
    if ((flags & WRITE) || (u32)status > Z_STREAM_END)
        return -1;
    status = Z_OK;
    if (from == 1) {
        if (offset == 0)
            return at;
        offset += at;
    } else if (from == 2) {
        if (offset > 0)
            goto fail;
        if (size == 0)
            offset = 0x7fffffff;
        else
            offset += size;
    } else if (offset < 0)
        goto fail;
    if (offset < at) {          // back to the beginning, then unpack up to there
        if (start < 0 || !stream->CanSeek() || stream->Seek(start, 0) != start)
            return -1;
        inflateReset(z);
        z->avail_in = 0;
        at = 0;
        waiting = 0;
        next = buffer;
    }
    while (at < offset) {
        s32 part = offset < at + 512 ? offset - at : 512;
        if (Read(skipped, part) != part)
            return at;
    }
    return at;
fail:
    return -1;
}

PStream *PZStream::DoOpen(PStream *stream, s32 mode)
{
    u8 tag[4];
    s32 done = stream->Read(tag, 4);
    if (done < 0) {
        delete stream;
        return 0;
    }
    stream->Seek(0, 0);
    if (done == 4 && TAG_IS(tag, 'P', 'L', 'Z', 'P')) {
        PZStream *unpacked = new PZStream(stream, mode);
        if (!unpacked || !unpacked->IsOpen()) {
            delete stream;
            delete unpacked;
            return 0;
        }
        unpacked->flags |= OWNER;
        return unpacked;
    }
    return stream;
}

static inline bool IsPacked(const u8 *data)
{
    return TAG_IS(data, 'P', 'L', 'Z', 'P');
}

void PZStream::InitRead()
{
    if (stream->CanSeek()) {
        start = stream->Seek(0, 1);
        if (start < 0)
            start = 0;
    }
    buffer = next = (u8 *)PAlloc(BUFFER);
    if (buffer) {
        z = (z_stream *)PAllocZ(sizeof(z_stream));
        if (z) {
            if (flags & RAW)
                status = inflateInit2(z, -15);
            else {
                s32 done = stream->Read(buffer, BUFFER);
                if (done <= 0) {
                    Cleanup();
                    if (done == 0)
                        status = Z_STREAM_END;
                    return;
                }
                if (done >= 12 && IsPacked(buffer)) {
                    size = ((s32 *)buffer)[1];
                    packedSize = ((s32 *)buffer)[2];
                    next = buffer + 12;
                    if (start >= 0)
                        start += 12;
                    waiting = done - 12;
                } else
                    waiting = done;
                status = inflateInit(z);
            }
            if (status == Z_OK)
                return;
            PFree(z);
            z = 0;
        }
    }
    Cleanup();
}

PStream *PZStream::Open(const char *name, s32 mode)
{
    PFile *file = new PFile(name, mode);
    if (!file || !file->IsOpen()) {
        delete file;
        return 0;
    }
    return DoOpen(file, mode);
}
