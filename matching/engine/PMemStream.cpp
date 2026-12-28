#include "pstream.h"

PMemStream::PMemStream(void *from, long length) : data((u8 *)from), at(0), size(length)
{
}

s32 PMemStream::Read(void *to, s32 count)
{
    if (count < 0)
        return -1;
    u32 where = at;
    if (where + count > size)
        count = size - where;
    if (count) {
        PMemCopy(to, data + at, count);
        at += count;
    }
    return count;
}

s32 PMemStream::Write(const void *from, s32 count)
{
    if (at + count > size)
        count = size - at;
    PMemCopy(data + at, from, count);
    at += count;
    return count;
}

s32 PMemStream::Seek(long offset, s32 from)
{
    if (from == 1)
        offset += at;
    else if (from == 2)
        offset += size;
    if (offset < 0)
        offset = 0;
    else if ((u32)offset > size)
        offset = size;
    at = offset;
    return offset;
}

bool PMemStream::IsOpen() const
{
    return data != 0;
}

u8 *PMemStream::GetPointer(u32 where, u32 *left)
{
    if (where >= size) {
        if (left)
            *left = 0;
        return 0;
    }
    if (left)
        *left = size - where;
    return data + where;
}

s32 PMemStream::Size() const
{
    return size;
}
