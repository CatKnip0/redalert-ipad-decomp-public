// Vector operators. In the original they are inline functions of a header, emitted in the first file that uses them.
#include "entity.h"

extern "C" void *memset(void *, s32, __SIZE_TYPE__);
#define ZEROED PVector3 r; memset(&r, 0, sizeof(r))

PVector3 operator+(const PVector3 &a, const PVector3 &b)
{
    ZEROED;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    return r;
}

PVector3 operator-(const PVector3 &a, const PVector3 &b)
{
    ZEROED;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

PVector3 operator-(const PVector3 &v)
{
    ZEROED;
    r.x = -v.x;
    r.y = -v.y;
    r.z = -v.z;
    return r;
}

PVector3 operator*(const PVector3 &v, fixed by)
{
    ZEROED;
    r.x = FixMul(v.x, by);
    r.y = FixMul(v.y, by);
    r.z = FixMul(v.z, by);
    return r;
}

fixed PVector3_Dot(const PVector3 *a, const PVector3 *b)
{
    return FixMul(a->x, b->x) + FixMul(a->y, b->y) + FixMul(a->z, b->z);
}

void PVector3_Cross(PVector3 *result, const PVector3 *a, const PVector3 *b)
{
    fixed x = FixMul(a->y, b->z) - FixMul(a->z, b->y);
    fixed y = FixMul(a->z, b->x) - FixMul(a->x, b->z);
    fixed z = FixMul(a->x, b->y) - FixMul(a->y, b->x);
    result->x = x; result->y = y; result->z = z;
}

#define M(i, a) FixMul(v->a, m[i])
void PMatrix3D_TransformPointAffine(const PMatrix3D *matrix, PVector3 *result, const PVector3 *v)
{
    const fixed *m = &matrix->m[0][0];
    result->x = M(0, x) + M(1, y) + M(2, z) + m[3];
    result->y = M(4, x) + M(5, y) + M(6, z) + m[7];
    result->z = M(8, x) + M(9, y) + M(10, z) + m[11];
}

void PMatrix3D_RotatePoint(PMatrix3D *matrix, PVector3 *result, const PVector3 *v)
{
    const fixed *m = &matrix->m[0][0];
    result->x = M(0, x) + M(1, y) + M(2, z);
    result->y = M(4, x) + M(5, y) + M(6, z);
    result->z = M(8, x) + M(9, y) + M(10, z);
}

fixed Vec_LengthSq(const PVector3 *v)
{
    return FixMul(v->x, v->x) + FixMul(v->y, v->y) + FixMul(v->z, v->z);
}

void PAABB3_Add(PAABB3 *box, fixed x, fixed y, fixed z)
{
    if (x < box->min.x)
        box->min.x = x;
    if (y < box->min.y)
        box->min.y = y;
    if (z < box->min.z)
        box->min.z = z;
    if (x > box->max.x)
        box->max.x = x;
    if (y > box->max.y)
        box->max.y = y;
    if (z > box->max.z)
        box->max.z = z;
}

fixed PVector3_Length(const PVector3 *v)
{
    return PFSqrt(FixMul(v->x, v->x) + FixMul(v->y, v->y) + FixMul(v->z, v->z));
}

void FixedVec3_ScaleInPlace(PVector3 *v, fixed by)
{
    v->x = FixMul(v->x, by);
    v->y = FixMul(v->y, by);
    v->z = FixMul(v->z, by);
}

struct RectLRTB { s32 left, right, top, bottom; };
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) < (b) ? (b) : (a))

RectLRTB &Rectangle_Intersect(RectLRTB &r, const RectLRTB &by)
{
    r.left = MAX(r.left, by.left);
    r.right = MIN(r.right, by.right);
    r.top = MAX(r.top, by.top);
    r.bottom = MIN(r.bottom, by.bottom);
    if (r.left > r.right)
        r.right = r.left;
    if (r.top > r.bottom)
        r.bottom = r.top;
    return r;
}

bool CheckInRadius(fixed x, fixed z, fixed radius, fixed at_x, fixed at_z)
{
    fixed dx = at_x - x, dz = at_z - z;
    return FixMul(dx, dx) + FixMul(dz, dz) < FixMul(radius, radius);
}

struct Point { fixed x, y; };

fixed PVector2_Distance(const Point *a, const Point *b)
{
    fixed x = a->x - b->x, y = a->y - b->y;
    return PFSqrt(FixMul(x, x) + FixMul(y, y));
}

void PVector2_Normalize(Point *v)
{
    fixed x = v->x, y = v->y;
    fixed square = FixMul(x, x) + FixMul(y, y);
    if (square) {
        fixed by = 0x80000000u / ((u32)PFSqrt(square) >> 1);
        v->x = FixMul(x, by);
        v->y = FixMul(y, by);
    }
}
