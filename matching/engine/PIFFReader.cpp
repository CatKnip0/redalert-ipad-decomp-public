#include "piff.h"

void PIFFReader::SkipForm()
{
    s32 left = forms[depth].left;
    if (depth > 0) {
        forms[depth - 1].left -= forms[depth].size;
        depth--;
    } else
        forms[depth].left = 0;
    if (left)
        stream->Skip(left);
    inChunk = 0;
}
