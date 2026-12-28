// The matrix as OpenGL takes it. Engine library, Thumb.
#include "types.h"

void togl(const s32 (*from)[4], s32 (*to)[4])
{
#define COL(i) to[i][0] = from[0][i]; to[i][1] = from[1][i]; to[i][2] = from[2][i]; to[i][3]
    COL(0) = 0; COL(1) = 0; COL(2) = 0; COL(3) = 0x10000;
}
