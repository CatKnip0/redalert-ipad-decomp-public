#include "pmath.h"

bool PVector3::operator==(const PVector3 &other) const
{
    return x == other.x && y == other.y && z == other.z;
}

PVector3 &PVector3::operator/=(fixed by)
{
    fixed r = FixDiv(0x10000, by);
    x = FixMul(x, r);
    y = FixMul(y, r);
    z = FixMul(z, r);
    return *this;
}

PVector3 PVector3::operator/(fixed by) const
{
    PVector3 out;
    fixed r = FixDiv(0x10000, by);
    out.x = FixMul(x, r);
    out.y = FixMul(y, r);
    out.z = FixMul(z, r);
    return out;
}

fixed PVector3::LengthSafe() const
{
    fixed sq = FixMul(x, x) + FixMul(y, y) + FixMul(z, z);
    if (sq < 0)
        return 0x7fffffff;
    return PFSqrt(sq);
}

fixed PVector3::LengthSqrSafe() const
{
    s64 sq = ((s64)x * x + (s64)y * y + (s64)z * z) >> 16;
    if (sq > 0x7fffffff)
        return 0x7fffffff;
    return sq;
}

void PVector3::Normalize2()
{
    fixed vx = x, vy = y, vz = z;
    fixed sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
    if (sq < 0) {
        do {
            vx >>= 1;
            vy >>= 1;
            vz >>= 1;
            sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
        } while (sq < 0);
    } else if (sq == 0) {
        vx <<= 1;
        vy <<= 1;
        vz <<= 1;
        sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
    }
    fixed length = PFSqrt(sq);
    if (length) {
        x = FixDiv(vx, length);
        y = FixDiv(vy, length);
        z = FixDiv(vz, length);
    }
}

void PVector3::Normalize()
{
    fixed vx = x, vy = y, vz = z;
    goto test;
halve:
    vx >>= 1;
    vy >>= 1;
    vz >>= 1;
test:
    if (Abs(vx) > 0x800000 || Abs(vy) > 0x800000 || Abs(vz) > 0x800000)
        goto halve;
    fixed sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
    if (sq < 0) {
        do {
            vx >>= 1;
            vy >>= 1;
            vz >>= 1;
            sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
        } while (sq < 0);
    } else if (sq == 0) {
        vx <<= 4;
        vy <<= 4;
        vz <<= 4;
        sq = FixMul(vx, vx) + FixMul(vy, vy) + FixMul(vz, vz);
    }
    fixed r = PFRSqrt(sq);
    x = FixMul(vx, r);
    y = FixMul(vy, r);
    z = FixMul(vz, r);
}

static inline void SinCos(fixed turns, fixed &s, fixed &c)
{
    s64 both = PSinCos(turns);
    s = both;
    c = both >> 32;
}

void PVector3::Rotate(fixed degrees, const PVector3 &axis)
{
    s32 turns = degrees / 360;
    if (turns & 0xffff) {
        s64 both = PSinCos(turns);
        fixed s = both, c = both >> 32;
        s64 ax = axis.x;                        // wide from the start, the other two are not
        fixed ay = axis.y, az = axis.z;
        fixed t = 0x10000 - c;
        fixed m00 = FixMul(FixMul(ax, ax), t) + c, m01 = FixMul(t, FixMul(ax, ay)) - FixMul(s, az), m02 = FixMul(t, FixMul(ax, az)) + FixMul(ay, s);
        fixed m10 = FixMul(t, FixMul(ax, ay)) + FixMul(s, az), m11 = FixMul(t, FixMul(ay, ay)) + c, m12 = FixMul(t, FixMul(ay, az)) - FixMul(ax, s);
        fixed m20 = FixMul(t, FixMul(ax, az)) - FixMul(ay, s), m21 = FixMul(t, FixMul(ay, az)) + FixMul(ax, s), m22 = FixMul(t, FixMul(az, az)) + c;
        fixed vx = x, vy = y, vz = z;
        x = FixMul(vx, m00) + FixMul(vy, m01) + FixMul(vz, m02);
        y = FixMul(vx, m10) + FixMul(vy, m11) + FixMul(vz, m12);
        z = FixMul(vx, m20) + FixMul(vy, m21) + FixMul(vz, m22);
    }
}

void PVector3::RotateY(fixed degrees)
{
    s32 turns = degrees / 360;
    if (turns & 0xffff) {
        fixed s, c;
        SinCos(turns, s, c);
        fixed vx = x, vz = z;
        fixed nz = FixMul(-s, vx) + FixMul(vz, c);
        x = FixMul(vx, c) + FixMul(vz, s);
        z = nz;
    }
}
