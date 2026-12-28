#include "parrays3d.h"

enum { GL_SHORT = 0x1402, GL_UNSIGNED_SHORT = 0x1403, GL_FLOAT = 0x1406, GL_FIXED = 0x140c };

void *operator new[](size_t) throw();

PVertexArray3D *PVertexArray3D::Create(s32 type, s32 count, s32 size, s32 more)
{
    s32 stride = count + more;
    if (type == GL_FIXED || type == GL_FLOAT)
        stride *= 4;
    else if (type == GL_SHORT || type == GL_UNSIGNED_SHORT)
        stride *= 2;
    PVertexArray3D *array = (PVertexArray3D *)new u8[size * stride + sizeof *array];
    if (array) {
        array->type = type;
        array->size = size;
        array->count = count;
        array->more = more;
        array->offset = 0;
    }
    return array;
}
