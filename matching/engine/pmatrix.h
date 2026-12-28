#ifndef ENGINE_PMATRIX_H
#define ENGINE_PMATRIX_H
#include "gles/gles_state.h"

struct PMatrix3D {
    void SetupScale(fixed x, fixed y, fixed z);
    void SetIdentity();
    void RotateY(fixed degrees);
    void SetupRotate(fixed degrees, fixed x, fixed y, fixed z);
    void MultiplyGL(GLES *gl) const;
    void Transpose3x3();
    void SetupRotateY(fixed degrees);
    void TransformPoint(PVector3 &point) const;
    fixed m[3][4];
};
#endif
