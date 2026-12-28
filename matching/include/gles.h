// The engine's wrapper around OpenGL ES.
#ifndef MATCHING_GLES_H
#define MATCHING_GLES_H
#include "types.h"
#include "pmath.h"

struct GLES {
    void glPushMatrix();
    void glPopMatrix();
    void glTranslatex(fixed x, fixed y, fixed z);
    void glFrontFace(u32 mode);
    void glCullFace(u32 mode);
    void glShadeModel(u32 mode);
    void glEnableClientState(u32 array);
    void glDisableClientState(u32 array);
    void glEnable(u32 what);
    void glDisable(u32 what);
    void glBlendFunc(u32 from, u32 to);
    void glAlphaFuncx(u32 func, fixed ref);
    void glTexEnvx(u32 target, u32 name, s32 value);
    void glDeleteTextures(s32 count, const u32 *names);
    void glDrawArrays(u32 mode, s32 first, s32 count);
    void glBindTexture(u32 target, u32 texture);
    void glTexParameterx(u32 target, u32 name, s32 value);
    void glScissor(s32 x, s32 y, s32 w, s32 h);
#ifdef GLES_TEXTURE_UPLOAD             // only for the file that uploads: more declarations move other files' code
    void glGenTextures(s32 count, u32 *names);
    void glTexImage2D(u32 target, s32 level, s32 internal, s32 width, s32 height, s32 border, u32 format, u32 type,
        const void *pixels);
#endif
    void glPushState();
    void glPopState();
    void glColor4x(fixed r, fixed g, fixed b, fixed a);
    void glVertexPointer(s32 size, u32 type, s32 stride, const void *data);
    void glColorPointer(s32 size, u32 type, s32 stride, const void *data);
    void glTexCoordPointer(s32 size, u32 type, s32 stride, const void *data);
    void glClientActiveTexture(u32 unit);
    void glActiveTexture(u32 unit);
    void glDepthMask(u8 on);
    void glDepthFunc(u32 func);
    void glHint(u32 target, u32 mode);
    void glDrawElements(u32 mode, s32 count, u32 type, const void *indices);
    void glMatrixMode(u32 mode);
    void glLoadIdentity();
    void glClear(u32 mask);
    void glClearColorx(fixed r, fixed g, fixed b, fixed a);
};
#endif
