#include "psurface.h"
#include <stdlib.h>

// PNG's fourth filter: adds whichever of left, above and above left is nearest to left + above - above left.
void pol_filter_decode_paeth(u8 *row, const u8 *above, s32 size, s32 pixel)
{
    u8 *to = row;
    s32 i;
    for (i = 0; i < pixel; i++, to++)
        *to += above[i];
    const u8 *over = above + i;
    const u8 *left = row, *corner = above;
    for (; i < size; i++, to++) {
        s32 a = *left++, b = *over++, c = *corner++;
        s32 down = b - c, across = a - c;
        s32 pa = abs(down), pb = abs(across), pc = abs(down + across);
        s32 best = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
        *to += best;
    }
}
