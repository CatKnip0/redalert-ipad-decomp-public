#include "pmatrix.h"

static inline void SinCos(fixed turns, fixed &s, fixed &c)
{
    s64 both = PSinCos(turns);
    s = both;
    c = both >> 32;
}
#define SET(a, b, c, d, e, f, g, h, i, j, k, l) \
    m[0][0] = a; m[0][1] = b; m[0][2] = c; m[0][3] = d; \
    m[1][0] = e; m[1][1] = f; m[1][2] = g; m[1][3] = h; \
    m[2][0] = i; m[2][1] = j; m[2][2] = k; m[2][3] = l

void PMatrix3D::SetupScale(fixed x, fixed y, fixed z)
{
    SET(x, 0, 0, 0,  0, y, 0, 0,  0, 0, z, 0);
}

void PMatrix3D::SetIdentity()
{
    SET(0x10000, 0, 0, 0,  0, 0x10000, 0, 0,  0, 0, 0x10000, 0);
}

#define ROTATE_ROW(row) { \
    fixed x = row[0], z = row[2]; \
    fixed nx = FixMul(x, c) - FixMul(z, s); \
    row[2] = FixMul(x, s) + FixMul(z, c); \
    row[0] = nx; }

void PMatrix3D::RotateY(fixed degrees)
{
    s32 turns = degrees / 360;
    if (turns & 0xffff) {
        fixed s, c;
        SinCos(turns, s, c);
        ROTATE_ROW(m[0]);
        ROTATE_ROW(m[1]);
        ROTATE_ROW(m[2]);
    }
}

void PMatrix3D::SetupRotate(fixed degrees, fixed x, fixed y, fixed z)
{
    s32 turns = degrees / 360;
    if (turns & 0xffff) {
        fixed xz, sy, yz, sx, xy, sz, s, c, t;
        SinCos(turns, s, c);
        t = 0x10000 - c;
        m[0][0] = c + FixMul(FixMul(x, x), t);
        xy = FixMul(t, FixMul(x, y));
        sz = FixMul(s, z);
        m[0][1] = xy - sz;
        xz = FixMul(t, FixMul(x, z));
        sy = FixMul(y, s);
        m[0][2] = xz + sy;
        m[0][3] = 0;
        m[1][0] = xy + sz;
        m[1][1] = c + FixMul(t, FixMul(y, y));
        yz = FixMul(t, FixMul(y, z));
        sx = FixMul(x, s);
        m[1][2] = yz - sx;
        m[1][3] = 0;
        m[2][0] = xz - sy;
        m[2][1] = yz + sx;
        m[2][2] = c + FixMul(t, FixMul(z, z));
        m[2][3] = 0;
    } else {
        SET(0x10000, 0, 0, 0,  0, 0x10000, 0, 0,  0, 0, 0x10000, 0);
    }
}

// The 3 x 4 matrix as OpenGL wants it: 4 x 4, column by column.
void togl(const fixed *from, fixed *to)
{
    to[0] = from[0];
    to[1] = from[4];
    to[2] = from[8];
    to[3] = 0;
    to[4] = from[1];
    to[5] = from[5];
    to[6] = from[9];
    to[7] = 0;
    to[8] = from[2];
    to[9] = from[6];
    to[10] = from[10];
    to[11] = 0;
    to[12] = from[3];
    to[13] = from[7];
    to[14] = from[11];
    to[15] = 0x10000;
}

void PMatrix3D::MultiplyGL(GLES *gl) const
{
    fixed all[16];
    togl(m[0], all);
    gl->glMultMatrixx(all);
}

void PMatrix3D::Transpose3x3()
{
    fixed t;
    t = m[1][0]; m[1][0] = m[0][1]; m[0][1] = t;
    t = m[2][0]; m[2][0] = m[0][2]; m[0][2] = t;
    t = m[2][1]; m[2][1] = m[1][2]; m[1][2] = t;
}

void PMatrix3D::SetupRotateY(fixed degrees)
{
    s32 turns = degrees / 360;
    if (turns & 0xffff) {
        s64 both = PSinCos(turns);
        fixed s = both, c = both >> 32;
        SET(c, 0, s, 0,  0, 0x10000, 0, 0,  -s, 0, c, 0);
    } else
        SetIdentity();
}

void PMatrix3D::TransformPoint(PVector3 &point) const
{
    fixed x = point.x, y = point.y, z = point.z;
    fixed nx = FixMul(x, m[0][0]) + FixMul(y, m[0][1]) + FixMul(z, m[0][2]) + m[0][3];
    fixed ny = FixMul(x, m[1][0]) + FixMul(y, m[1][1]) + FixMul(z, m[1][2]) + m[1][3];
    fixed nz = FixMul(x, m[2][0]) + FixMul(y, m[2][1]) + FixMul(z, m[2][2]) + m[2][3];
    point.x = nx;
    point.y = ny;
    point.z = nz;
}
