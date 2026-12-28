// What the camera code needs besides the class (game.h).
#ifndef MATCHING_CAMERA_H
#define MATCHING_CAMERA_H
#include "keys.h"
#include "game.h"
#include "collision.h"
#include "vector_inline.h"

#define MATCHING_GLES_H                 // the wrapper's projection calls, which gles.h leaves out
struct GLES {
    void glMatrixMode(u32 mode);
    void glLoadIdentity();
    void glViewport(s32 x, s32 y, s32 w, s32 h);
    void glFrustumx(fixed left, fixed right, fixed bottom, fixed top, fixed near, fixed far);
    void glGetFixedv(u32 name, fixed *to);
    void gluLookAtx(fixed eye_x, fixed eye_y, fixed eye_z, fixed at_x, fixed at_y, fixed at_z, fixed up_x, fixed up_y, fixed up_z);
};
struct Vec4 { fixed x, y, z, w; };
struct ScreenPoint { s32 x, y; };
struct ScreenSize { s32 width, height; };

s32 PAABB3_IntersectPlane(const PAABB3 *box, const PVector3 *normal, fixed distance);    // 1 in front, -1 behind, 0 cut
extern const PVector3 AXIS_X, AXIS_Y;
#include "zero.h"
extern "C" void *PMemCopy(void *to, const void *from, u32 size);        // returns the end of what it wrote
extern "C" void *PMemSet(void *to, s32 value, u32 size);
extern "C" fixed PTan(fixed a);
u16 Crc16_Update(const void *data, s32 size, u16 crc);
CKeyController *CKeyController_GetInstance();
void Level_UpdateLOD(s32 zoom_step);                  // 0 near, 1, 2 far
void CTerrainSceneNode_ConvertPosition(World *world, fixed *x, fixed *z);

void Utils_MulM4x4V4(const Matrix4 *matrix, Vec4 *v);
void Utils_NormalizeV4byW(Vec4 *v);
void Utils_MulM3x3V3(const Matrix4 *matrix, Vec4 *v);
#endif
