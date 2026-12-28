#include "pstream.h"

PStream::~PStream()
{
}

s32 PStream::Skip(s32 count)
{
    u8 buffer[64];
    while (count > 0) {
        s32 n;
        if (count < 64)
            n = count;
        else
            n = 64;
        if (Read(buffer, n) <= 0)
            break;
    }
    return 0;
}

s32 PStream::GetByte()
{
    u8 value;
    if (Read(&value, 1) != 1)
        return -1;
    return value;
}

s32 PStream::Get16()
{
    u16 value;
    if (Read(&value, 2) != 2)
        return -1;
    return value;
}

s32 PStream::Get32()
{
    s32 value;
    Read(&value, 4);
    return value;
}

s32 PStream::Seek(long offset, s32 from)
{
    return -1;
}

bool PStream::CanSeek() const
{
    return false;
}

s32 PStream::Size() const
{
    return -1;
}

s32 PStreamSeekable::Skip(s32 count)
{
    if (Seek(count, 1) < 0)
        return -1;
    return count;
}

bool PStreamSeekable::CanSeek() const
{
    return true;
}
