#include "pstreams.h"

void operator delete(void *);

PZStream::PZStream(void *data, long length, s32 mode)
    : stream(0), flags((mode & (RAW | 3)) | OWNER), size(-1), packedSize(length), waiting(0), start(-1), at(0), status(0), z(0), buffer(0)
{
    stream = new PMemStream(data, length);
    if (stream && stream->IsOpen()) {
        if (flags & WRITE)
            InitWrite();
        else
            InitRead();
    } else {
        delete stream;
        stream = 0;
    }
}

PZStream::PZStream(PStream *from, s32 mode)
    : stream(0), flags(mode & (RAW | 3)), size(-1), packedSize(0), waiting(0), start(-1), at(0), status(0), z(0), buffer(0)
{
    if (from->IsOpen()) {
        stream = from;
        if (flags & WRITE)
            InitWrite();
        else
            InitRead();
    }
}
