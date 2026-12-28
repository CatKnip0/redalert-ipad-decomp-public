// Vector operators, as the original has them: inline functions of a header, emitted behind the first file that uses them.
#ifndef MATCHING_VECTOR_INLINE_H
#define MATCHING_VECTOR_INLINE_H
#include "pmath.h"
#include "entity.h"
extern "C" void *memset(void *, s32, __SIZE_TYPE__);
#define ZEROED PVector3 r; memset(&r, 0, sizeof(r))
inline PVector3 operator+(const PVector3 &a, const PVector3 &b) { ZEROED; r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; return r; }
inline PVector3 operator-(const PVector3 &a, const PVector3 &b) { ZEROED; r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; return r; }
inline PVector3 operator-(const PVector3 &v) { ZEROED; r.x = -v.x; r.y = -v.y; r.z = -v.z; return r; }
inline PVector3 operator*(const PVector3 &v, fixed by) { ZEROED; r.x = FixMul(v.x, by); r.y = FixMul(v.y, by); r.z = FixMul(v.z, by); return r; }
#undef ZEROED
inline fixed PVector3_Dot(const PVector3 *a, const PVector3 *b)
{
    return FixMul(a->x, b->x) + FixMul(a->y, b->y) + FixMul(a->z, b->z);
}
inline void PVector3_Cross(PVector3 *result, const PVector3 *a, const PVector3 *b)
{
    fixed x = FixMul(a->y, b->z) - FixMul(a->z, b->y);
    fixed y = FixMul(a->z, b->x) - FixMul(a->x, b->z);
    fixed z = FixMul(a->x, b->y) - FixMul(a->y, b->x);
    result->x = x; result->y = y; result->z = z;
}
#define M(i, a) FixMul(v->a, m[i])
inline void PMatrix3D_TransformPointAffine(const PMatrix3D *matrix, PVector3 *result, const PVector3 *v)
{
    const fixed *m = &matrix->m[0][0];
    result->x = M(0, x) + M(1, y) + M(2, z) + m[3];
    result->y = M(4, x) + M(5, y) + M(6, z) + m[7];
    result->z = M(8, x) + M(9, y) + M(10, z) + m[11];
}
inline void PMatrix3D_RotatePoint(PMatrix3D *matrix, PVector3 *result, const PVector3 *v)
{
    const fixed *m = &matrix->m[0][0];
    result->x = M(0, x) + M(1, y) + M(2, z);
    result->y = M(4, x) + M(5, y) + M(6, z);
    result->z = M(8, x) + M(9, y) + M(10, z);
}
#undef M
inline void PAABB3_Add(PAABB3 *box, fixed x, fixed y, fixed z)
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
inline void AddPoint(PAABB3 &box, fixed x, fixed y, fixed z) { PAABB3_Add(&box, x, y, z); }
inline void AddPoint(PAABB3 &box, const PVector3 &v) { PAABB3_Add(&box, v.x, v.y, v.z); }
static inline PVector3 Cross(const PVector3 &a, const PVector3 &b) { PVector3 r; PVector3_Cross(&r, &a, &b); return r; }
static inline fixed Dot(const PVector3 &a, const PVector3 &b) { return PVector3_Dot(&a, &b); }
static inline void Rotate(PMatrix3D &matrix, PVector3 &to, const PVector3 &v) { PMatrix3D_RotatePoint(&matrix, &to, &v); }
static inline PVector3 Transform(const PMatrix3D &matrix, const PVector3 &v) { PVector3 r; PMatrix3D_TransformPointAffine(&matrix, &r, &v); return r; }
#endif
