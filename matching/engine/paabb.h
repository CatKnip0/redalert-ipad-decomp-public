// The box along the axes.
#ifndef ENGINE_PAABB_H
#define ENGINE_PAABB_H
#include "pmath.h"

struct GLES;

struct PAABB3 {
    PVector3 min, max;
    bool Contains(const PVector3 &p) const;
    void Zero();
    void Corners(PVector3 *to) const;
    void Translate(const PVector3 &by);
    s32 IntersectPlane(const PVector3 &normal, s32 distance) const;     // 1 in front of the plane, -1 behind it, 0 across
    fixed IntersectRay(const PVector3 &from, const PVector3 &along, PVector3 *normal) const;
    void Render(GLES *gl) const;
};
#endif
