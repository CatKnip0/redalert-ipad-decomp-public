#include "path.h"

Trajectory::Trajectory()
{
    steps = 0;
    id = 0;
    count = 0;
    dx = 0;
    dy = 0;
    v0a = 0;
}

Path::Path()
{
    v20 = 0;
    count = 0;
    parts = 0;
    v2c = 0;
    v30 = 0;
    v23 = 0;
    v24 = 0;
    x = 0;
    y = 0;
    v0e = 0;
    v10 = 0;
}

void Path::Update()
{
    v24 = 0;
}

void Trajectory::LoadPoints(InStream *in)
{
    id = SDKInputStream_readShort(in);
    v0a = SDKInputStream_readShort(in);
    s8 n = SDKInputStream_readShort(in);
    count = n;
    steps = new PathStep[n];
    for (s32 i = 0; i < count; i++) {
        steps[i].x = SDKInputStream_readShort(in);
        steps[i].y = SDKInputStream_readShort(in);
        dx += steps[i].x;
        dy += steps[i].y;
    }
}

Path::~Path()
{
    delete[] parts;
    delete[] table;
}

Trajectory::~Trajectory()
{
    delete[] steps;
}

void Path::Draw(Graphics *g, s32 from_x, s32 from_y, bool reverse)
{
    s32 px = x - from_x, py = y - from_y;
    if (!reverse) {
        for (s32 i = 0; i < count; i++) {
            parts[i].Draw(g, px, py, false, i == 0, i == count - 1);
            px += parts[i].dx;
            py += parts[i].dy;
        }
    } else {
        for (s32 i = count - 1; i >= 0; i--) {
            parts[i].Draw(g, px, py, true, i == count - 1, i == 0);
            px -= parts[i].dx;
            py -= parts[i].dy;
        }
    }
}

// `first` and `last` say that this is the end of the whole path, whose outermost segment is left out.
void Trajectory::Draw(Graphics *g, s32 x, s32 y, bool reverse, bool first, bool last)
{
    g->setColor(-1);
    if (!reverse) {
        s32 to_y = y, to_x = x;
        for (s32 i = 0; i < count; i++) {
            s32 from_y = to_y, from_x = to_x;
            to_x += steps[i].x;
            to_y += steps[i].y;
            if (!first && !last)
                SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
            else if (first && last) {
                if (i != 0 && i != count - 1)
                    SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
            } else if ((first && i != 0) || (last && i != count - 1))
                SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
        }
    } else {
        s32 to_y = y, to_x = x;
        for (s32 i = count - 1; i >= 0; i--) {
            s32 from_y = to_y, from_x = to_x;
            to_x -= steps[i].x;
            to_y -= steps[i].y;
            if (!first && !last)
                SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
            else if (first && last) {
                if (i != 0 && i != count - 1)
                    SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
            } else if ((last && i != 0) || (first && i != count - 1))
                SDKGraphics_drawLine(g, from_x, from_y, to_x, to_y, 0);
        }
    }
}

void Path::LoadPath(InStream *in)
{
    step_count = 0;
    SDKInputStream_read(in);
    v20 = SDKInputStream_readShort(in);
    count = SDKInputStream_read(in);
    parts = new Trajectory[count];
    for (s32 i = 0; i < count; i++) {
        parts[i].LoadPoints(in);
        step_count += parts[i].count;
    }
    table = new PathStep *[step_count];
    step_count = 0;
    for (s32 i = 0; i < count; i++) {
        for (s32 j = 0; j < parts[i].count; j++)
            table[step_count + j] = &parts[i].steps[j];
        step_count += parts[i].count;
    }
}
