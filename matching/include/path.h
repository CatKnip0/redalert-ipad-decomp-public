// The drawn lines of the menu maps: a path is a chain of trajectories, each a list of line segments.
#ifndef MATCHING_PATH_H
#define MATCHING_PATH_H
#include "types.h"

// Graphics slot 0: (image, sx, sy, w, h, transform, x, y, anchor). Written as a function type with no struct
// declaration, because either extra declaration shifts GCC's numbering and Trajectory::Load stops matching.
typedef void DrawRegionFn(void *, s32, s32, s32, s32, s32, s32, s32, s32);
class Graphics {
public:
    virtual void drawRegion(void *, s32, s32, s32, s32, s32, s32, s32, s32) {}
    virtual void fillRect() {}
    virtual s32 getColor() { return -1; }                                          // vt+0x08
    virtual void setColor(s32 colour) {}                                           // vt+0x0c
    virtual ~Graphics() {}                                                          // vt+0x10
};
struct InStream;
s16 SDKInputStream_readShort(InStream *in);
u8 SDKInputStream_read(InStream *in);
void SDKGraphics_drawLine(Graphics *g, s32 x0, s32 y0, s32 x1, s32 y1, s32 style);

struct PathStep {                       // from the point before
    PathStep() : x(0), y(0) {}
    s32 x, y;
};

class Trajectory {
public:
    Trajectory();
    virtual ~Trajectory();
    virtual void Draw(Graphics *g, s32 x, s32 y, bool reverse, bool first, bool last);     // vt+0x08
    void LoadPoints(InStream *in);
    s8 id;                              // 0x04
    s8 count;                           // 0x05
    s16 dx, dy;                         // 0x06, the sum of the steps
    s16 v0a;
    PathStep *steps;                    // 0x0c
};

class Path {
public:
    Path();
    virtual ~Path();
    virtual void Draw(Graphics *g, s32 from_x, s32 from_y, bool reverse);
    virtual void Update();
    void LoadPath(InStream *in);
    u8 pad_4[2];
    s8 step_count;                      // 0x06
    u8 pad_7[7];
    s16 v0e, v10;
    u8 pad_12[6];
    PathStep **table;                   // 0x18, every step of every trajectory
    s16 x, y;                           // 0x1c
    s16 v20;
    s8 count;                           // 0x22
    s8 v23;
    s8 v24;
    Trajectory *parts;                  // 0x28
    s32 v2c, v30;
};
#endif
