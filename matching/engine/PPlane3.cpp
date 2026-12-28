#include "pmath.h"

// Inline functions of a header; the copy of Cross that the linker kept is the game's.
inline void Vec16_16_Sub(PVector3 *to, const PVector3 *a, const PVector3 *b)
{
    to->x = a->x - b->x;
    to->y = a->y - b->y;
    to->z = a->z - b->z;
}

inline void PVector3_Cross(PVector3 *to, const PVector3 *a, const PVector3 *b)
{
    fixed x = FixMul(a->y, b->z) - FixMul(a->z, b->y);
    fixed y = FixMul(a->z, b->x) - FixMul(a->x, b->z);
    fixed z = FixMul(a->x, b->y) - FixMul(a->y, b->x);
    to->x = x;
    to->y = y;
    to->z = z;
}

class PPlane3 {
public:
    void Create(const PVector3 &a, const PVector3 &b, const PVector3 &c);
    PVector3 normal;
    fixed distance;
};

void PPlane3::Create(const PVector3 &a, const PVector3 &b, const PVector3 &c)
{
    fixed cross[3], ab[3], ac[3];
    Vec16_16_Sub((PVector3 *)ab, &b, &a);
    Vec16_16_Sub((PVector3 *)ac, &c, &a);
    PVector3_Cross((PVector3 *)cross, (PVector3 *)ab, (PVector3 *)ac);
    normal = *(PVector3 *)cross;
    normal.Normalize();
    distance = -(FixMul(a.x, normal.x) + FixMul(a.y, normal.y) + FixMul(a.z, normal.z));
}
