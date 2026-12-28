// The engine library's fixed-point mathematics, as the library itself sees it.
#ifndef ENGINE_PMATH_H
#define ENGINE_PMATH_H
#include "types.h"

typedef s32 fixed;                      // 16.16
#define FixMul(a, b) ((fixed)((s64)(a) * (s64)(b) >> 16))
#define FixDiv(a, b) ((fixed)(((s64)(a) << 16) / (b)))
static inline s32 Abs(s32 a) { s32 sign = a >> 31; return (a + sign) ^ sign; }

extern "C" {
    fixed PSin(fixed turns);
    fixed PCos(fixed turns);
    fixed PSind(fixed degrees);
    fixed PCosd(fixed degrees);
    s64 PSinCos(fixed turns);           // the sine in the low word, the cosine in the high one
    s64 PSinCosd(fixed degrees);
    fixed PTan(fixed turns);
    fixed PAsin(fixed value);
    fixed PAcos(fixed value);
    fixed PFSqrt(u32 value);
    fixed PFRSqrt(fixed value);
}

enum NoInit { NO_INIT };                // some of the vectors are not cleared when they are made
struct PVector3 {
    PVector3(NoInit) {}
    PVector3() { __builtin_memset(this, 0, sizeof *this); }
    PVector3(fixed x, fixed y, fixed z) : x(x), y(y), z(z) {}
    bool operator==(const PVector3 &other) const;
    PVector3 &operator/=(fixed by);
    PVector3 operator/(fixed by) const;
    fixed LengthSafe() const;
    fixed LengthSqrSafe() const;
    void Normalize2();
    void Normalize();
    void Rotate(fixed degrees, const PVector3 &axis);
    void RotateY(fixed degrees);
    fixed x, y, z;
};
#endif
