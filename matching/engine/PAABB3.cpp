#include "paabb.h"
#include "gles/gles_state.h"

static inline void Set(PVector3 &v, fixed x, fixed y, fixed z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

enum { GL_LINE_LOOP = 2, GL_TRIANGLES = 4, GL_TEXTURE_2D = 0xde1, GL_UNSIGNED_BYTE = 0x1401, GL_FIXED = 0x140c,
       GL_VERTEX_ARRAY = 0x8074, GL_NORMAL_ARRAY, GL_COLOR_ARRAY, GL_TEXTURE_COORD_ARRAY = 0x8078 };
static const u8 g_BoxIndices[36] = {
    0, 1, 2, 1, 3, 2, 2, 3, 6, 3, 7, 6, 6, 7, 4, 7, 5, 4, 4, 5, 0, 5, 1, 0, 1, 5, 3, 5, 7, 3, 4, 0, 6, 0, 2, 6
};
const fixed NO_INTERSECTION = 0x20000;

bool PAABB3::Contains(const PVector3 &p) const
{
    return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y && p.z >= min.z && p.z <= max.z;
}

void PAABB3::Zero()
{
    Set(min, 0x7fffffff, 0x7fffffff, 0x7fffffff);
    Set(max, 0x80000000, 0x80000000, 0x80000000);
}

void PAABB3::Corners(PVector3 *to) const
{
    Set(to[0], min.x, min.y, min.z);
    Set(to[1], max.x, min.y, min.z);
    Set(to[2], min.x, max.y, min.z);
    Set(to[3], max.x, max.y, min.z);
    Set(to[4], min.x, min.y, max.z);
    Set(to[5], max.x, min.y, max.z);
    Set(to[6], min.x, max.y, max.z);
    Set(to[7], max.x, max.y, max.z);
}

void PAABB3::Translate(const PVector3 &by)
{
    min.x += by.x;
    min.y += by.y;
    min.z += by.z;
    max.x += by.x;
    max.y += by.y;
    max.z += by.z;
}

s32 PAABB3::IntersectPlane(const PVector3 &normal, s32 distance) const
{
    fixed nearest, farthest;
    if (normal.x > 0) {
        nearest = FixMul(normal.x, min.x);
        farthest = FixMul(normal.x, max.x);
    } else {
        nearest = FixMul(normal.x, max.x);
        farthest = FixMul(normal.x, min.x);
    }
    if (normal.y > 0) {
        nearest += FixMul(normal.y, min.y);
        farthest += FixMul(normal.y, max.y);
    } else {
        nearest += FixMul(normal.y, max.y);
        farthest += FixMul(normal.y, min.y);
    }
    if (normal.z > 0) {
        nearest += FixMul(normal.z, min.z);
        farthest += FixMul(normal.z, max.z);
    } else {
        nearest += FixMul(normal.z, max.z);
        farthest += FixMul(normal.z, min.z);
    }
    if (nearest >= distance)
        return 1;
    if (farthest <= distance)
        return -1;
    return 0;
}

fixed PAABB3::IntersectRay(const PVector3 &from, const PVector3 &along, PVector3 *normal) const
{
    bool inside;
    fixed xt, xn;
    if (from.x < min.x) {
        xt = min.x - from.x;
        if (xt > along.x)
            return NO_INTERSECTION;
        xt = FixDiv(xt, along.x);
        xn = -0x10000;
        inside = false;
    } else if (from.x > max.x) {
        xt = max.x - from.x;
        if (xt < along.x)
            return NO_INTERSECTION;
        xt = FixDiv(xt, along.x);
        xn = 0x10000;
        inside = false;
    } else {
        xt = -0x10000;
        inside = true;
    }
    fixed yt, yn;
    if (from.y < min.y) {
        yt = min.y - from.y;
        if (yt > along.y)
            return NO_INTERSECTION;
        yt = FixDiv(yt, along.y);
        inside = false;
        yn = -0x10000;
    } else if (from.y > max.y) {
        yt = max.y - from.y;
        if (yt < along.y)
            return NO_INTERSECTION;
        yt = FixDiv(yt, along.y);
        inside = false;
        yn = 0x10000;
    } else
        yt = -0x10000;
    fixed zt, zn;
    if (from.z < min.z) {
        zt = min.z - from.z;
        if (zt > along.z)
            return NO_INTERSECTION;
        zt = FixDiv(zt, along.z);
        inside = false;
        zn = -0x10000;
    } else if (from.z > max.z) {
        zt = max.z - from.z;
        if (zt < along.z)
            return NO_INTERSECTION;
        zt = FixDiv(zt, along.z);
        inside = false;
        zn = 0x10000;
    } else
        zt = -0x10000;
    if (inside) {
        if (normal) {
            *normal = along;
            normal->x = -normal->x;
            normal->y = -normal->y;
            normal->z = -normal->z;
            normal->Normalize();
        }
        return 0;
    }
    s32 which = 0;                      // the farthest plane is the one that is hit
    fixed t = xt;
    if (yt > t) {
        which = 1;
        t = yt;
    }
    if (zt > t) {
        which = 2;
        t = zt;
    }
    if (which == 0) {
        fixed y = from.y + FixMul(along.y, t);
        if (y < min.y || y > max.y)
            return NO_INTERSECTION;
        fixed z = from.z + FixMul(along.z, t);
        if (z < min.z || z > max.z)
            return NO_INTERSECTION;
        if (normal) {
            normal->x = xn;
            normal->y = 0;
            normal->z = 0;
        }
    } else if (which == 1) {
        fixed x = from.x + FixMul(along.x, t);
        if (x < min.x || x > max.x)
            return NO_INTERSECTION;
        fixed z = from.z + FixMul(along.z, t);
        if (z < min.z || z > max.z)
            return NO_INTERSECTION;
        if (normal) {
            normal->x = 0;
            normal->y = yn;
            normal->z = 0;
        }
    } else {
        fixed x = from.x + FixMul(along.x, t);
        if (x < min.x || x > max.x)
            return NO_INTERSECTION;
        fixed y = from.y + FixMul(along.y, t);
        if (y < min.y || y > max.y)
            return NO_INTERSECTION;
        if (normal) {
            normal->x = 0;
            normal->y = 0;
            normal->z = zn;
        }
    }
    return t;
}

void PAABB3::Render(GLES *gl) const
{
    s32 corners[8 * 3];
    Corners((PVector3 *)corners);
    gl->glDisable(GL_TEXTURE_2D);
    gl->glColor4x(0x10000, 0x10000, 0x10000, 0x8000);
    gl->glVertexPointer(3, GL_FIXED, 0, corners);
    gl->glEnableClientState(GL_VERTEX_ARRAY);
    gl->glDisableClientState(GL_COLOR_ARRAY);
    gl->glDisableClientState(GL_NORMAL_ARRAY);
    gl->glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    gl->glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, g_BoxIndices);
    gl->glEnable(GL_TEXTURE_2D);
}
