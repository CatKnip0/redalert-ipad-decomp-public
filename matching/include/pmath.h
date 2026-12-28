// Fixed-point mathematics (16.16) and vectors.
#ifndef MATCHING_PMATH_H
#define MATCHING_PMATH_H
#include "types.h"

typedef s32 fixed;                      // 16.16
#define FIXED(a) ((fixed)((a) * 65536))
#define FixMul(a, b) ((fixed)((s64)(a) * (s64)(b) >> 16))
#define FixDiv(a, b) ((fixed)(((s64)(a) << 16) / (b)))
#define FixToInt(a) ((a) / 65536)
#define IntToFix(a) ((a) * 65536)
static inline s32 Abs(s32 a) { s32 sign = a >> 31; return (a + sign) ^ sign; }

struct PVector3 {
    PVector3() {}
    PVector3(fixed x, fixed y, fixed z) : x(x), y(y), z(z) {}
    void Normalize();
    void Normalize2();
    bool operator==(const PVector3 &other) const;
    PVector3 &operator/=(fixed by);
    PVector3 operator/(fixed by) const;
    void RotateY(fixed degrees);
    void Rotate(fixed angle, const PVector3 &axis);
    PVector3 &operator+=(const PVector3 &by) { x += by.x; y += by.y; z += by.z; return *this; }
    PVector3 &operator-=(const PVector3 &by) { x -= by.x; y -= by.y; z -= by.z; return *this; }
    fixed LengthSafe() const;
    fixed LengthSqrSafe() const;
    fixed x, y, z;
};
extern const PVector3 ZERO;

static inline s64 DistanceSq(const PVector3 &a, const PVector3 &b)       // on the ground
{
    fixed x = a.x - b.x, z = a.z - b.z;
    return ((s64)x * x + (s64)z * z) >> 16;
}

// The same, written out in place. Which of the two was used shows in the order of the stack slots.
#define DISTANCE_SQ(a, b) (((s64)((a).x - (b).x) * ((a).x - (b).x) + (s64)((a).z - (b).z) * ((a).z - (b).z)) >> 16)

struct PAABB3 {
    void Translate(const PVector3 &by);
    void Render(struct GLES *gl);
    bool Contains(const PVector3 &point) const;
    void Zero();
    fixed IntersectRay(const PVector3 &from, const PVector3 &direction, PVector3 *at) const;
    PVector3 min, max;
};

fixed PVector3_Dot(const PVector3 *a, const PVector3 *b);
void Vec16_16_Sub(PVector3 *result, const PVector3 *a, const PVector3 *b);
PVector3 operator+(const PVector3 &a, const PVector3 &b);
PVector3 operator-(const PVector3 &a, const PVector3 &b);
extern "C" fixed PFSqrt(fixed a);
fixed PVector3_Length(const PVector3 *a);
fixed Vec_LengthSq(const PVector3 *a);
extern "C" fixed PAcos(fixed a);
extern "C" fixed PSin(fixed a);
extern "C" fixed PCos(fixed a);
extern "C" s32 PGetTime();
class PRand {
public:
    PRand(u32 seed);
    u32 operator()();
    u32 state;
};
s32 Utils_Random(s32 from, s32 to);
#endif
