#include "parrays3d.h"

void *operator new[](size_t) throw();
enum { GL_UNSIGNED_SHORT = 0x1403 };

PIndexArray3D *PIndexArray3D::Create(s32 mode, s32 count, s32 type)
{
    PIndexArray3D *array = (PIndexArray3D *)new u8[(type == GL_UNSIGNED_SHORT ? count * 2 : count) + sizeof *array];
    if (array) {
        array->mode = mode;
        array->count = count;
        array->type = type;
        array->flags = 0;
        array->buffer = 0;
    }
    return array;
}
