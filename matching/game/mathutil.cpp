// Mathematics and small helpers that no class owns (0x8f37c to 0x90370).
#include "entity.h"
#include "pfile.h"
#include "gles.h"

extern "C" void *PMemSet(void *to, s32 value, u32 size);
PRand g_PRandState(PGetTime());
extern "C" void *memset(void *, s32, __SIZE_TYPE__);
fixed PVector3_DistanceSqr(const PVector3 *a, const PVector3 *b);
void PVector3_Cross(PVector3 *result, const PVector3 *a, const PVector3 *b);

PVector3 operator*(fixed by, const PVector3 &v)
{
    PVector3 r;
    memset(&r, 0, sizeof(r));
    r.x = FixMul(v.x, by);
    r.y = FixMul(v.y, by);
    r.z = FixMul(v.z, by);
    return r;
}

struct RectLRTB { s32 left, right, top, bottom; };

bool PointInRect(const RectLRTB *rect, s32 x, s32 y)
{
    return x >= rect->left && y >= rect->top && x <= rect->right && y <= rect->bottom;
}

struct Vec4 { fixed x, y, z, w; };
struct Matrix4 { fixed m[4][4]; };
#define T(i, a) FixMul(m[i], v->a)
void Utils_MulM3x3V3(const PMatrix3D *matrix, PVector3 *v)
{
    const fixed *m = &matrix->m[0][0];
    fixed x = T(0, x) + T(4, y) + T(8, z);
    fixed y = T(1, x) + T(5, y) + T(9, z);
    fixed z = T(2, x) + T(6, y) + T(10, z);
    v->x = x;
    v->y = y;
    v->z = z;
}

void Utils_MulM4x4V4(const Matrix4 *matrix, Vec4 *v)
{
    const fixed *m = &matrix->m[0][0];
    fixed x = T(0, x) + T(4, y) + T(8, z) + T(12, w);
    fixed y = T(1, x) + T(5, y) + T(9, z) + T(13, w);
    fixed z = T(2, x) + T(6, y) + T(10, z) + T(14, w);
    fixed w = T(3, x) + T(7, y) + T(11, z) + T(15, w);
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

void Utils_NormalizeV4byW(fixed *v)
{
    if (v[3] == 0)
        return;
    fixed w = v[3];
    v[0] = FixDiv(v[0], w);
    v[1] = FixDiv(v[1], w);
    v[2] = FixDiv(v[2], w);
    v[3] = FixDiv(w, w);
}

s32 Utils_LeastSignifiantOneBitPosition(u32 bits)
{
    if (!bits)
        return -1;
    u32 mask = 1;
    for (s32 i = 0; i < 32; i++) {
        if (bits & mask)
            return i;
        mask <<= 1;
    }
    return -1;
}

s32 Utils_GetBuildingName(s32 type, s32 faction)
{
    switch (faction) {
    case 0:
        return type + 7;
    case 1:
        switch (type) {
        case 0: return 0x94;
        case 1: return 0x95;
        case 2: return 0x96;
        case 3: return 0x97;
        case 4: return 0x99;
        case 5: return 0x9b;
        case 6: return 0x9b;
        case 7: return 0x9c;
        case 8: return 0x0f;
        case 9: return 0x10;
        case 10: return 0x9d;
        case 11: return 0x9d;
        case 12: return 0x9d;
        case 13: return 0x9e;
        case 14: return 0x94;
        }
        break;
    case 2:
        switch (type) {
        case 0: return 7;
        case 1: return 784;
        case 2: return 9;
        case 3: return 785;
        case 4: return 786;
        case 5: return 787;
        case 6: return 787;
        case 7: return 789;
        case 8: return 0x0f;
        case 9: return 0x10;
        case 10: return 788;
        case 11: return 788;
        case 12: return 788;
        case 13: return 0x14;
        case 14: return 799;
        }
    }
    return -1;
}

struct __attribute__((packed)) TGAHeader {
    s8 id_length, palette_type, type;
    s16 palette_first, palette_count;
    s8 palette_bits;
    s16 x, y, width, height;
    s8 bits, flags;
};

bool Utils_TgaLoader(const char *path, u8 **pixels, s32 *width, s32 *height, s32 *bpp, u8 **palette)
{
    PFile file;
    if (file.Open(path, 1))
        return false;
    TGAHeader header;
    file.PFile::Read(&header, sizeof(header));
    *height = header.height;
    *width = header.width;
    file.PFile::Seek(header.id_length, 1);
    if (palette) {
        *palette = new u8[header.palette_bits / 8 * header.palette_count];
        file.PFile::Read(*palette, header.palette_bits / 8 * header.palette_count);
    } else {
        file.PFile::Seek(header.palette_bits / 8 * header.palette_count, 1);
    }
    *bpp = header.bits / 8;
    *pixels = new u8[*bpp * *width * *height];
    file.PFile::Read(*pixels, *height * *width * *bpp);
    file.Close();
    return true;
}

s32 Utils_Random(s32 from, s32 to)
{
    return (s32)(from + (to - from + 1) * (g_PRandState() * (1.0f / 65536)));
}

s32 Utils_Random(s32 to)
{
    return Utils_Random(0, to);
}

static fixed g_LinePoints[6];
static u8 g_LineColours[8];

void RenderLine(GLES *gl, const PVector3 *from, const PVector3 *to, u8 r, u8 g, u8 b, u8 a)
{
    g_LinePoints[0] = from->x;
    g_LinePoints[1] = from->y;
    g_LinePoints[2] = from->z;
    g_LinePoints[3] = to->x;
    g_LinePoints[4] = to->y;
    g_LinePoints[5] = to->z;
    g_LineColours[0] = r;
    g_LineColours[1] = g;
    g_LineColours[2] = b;
    g_LineColours[3] = a;
    g_LineColours[4] = r;
    g_LineColours[5] = g;
    g_LineColours[6] = b;
    g_LineColours[7] = a;
    gl->glVertexPointer(3, 0x140c, 0, g_LinePoints);
    gl->glEnableClientState(0x8074);
    gl->glColorPointer(4, 0x1401, 0, g_LineColours);
    gl->glEnableClientState(0x8076);
    gl->glDisableClientState(0x8078);
    gl->glColor4x(0, 0x10000, 0, 0x10000);
    gl->glDisable(0x0de1);
    gl->glEnable(0x0be2);
    gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
    gl->glShadeModel(0x1d00);
    gl->glDrawArrays(1, 0, 2);
    gl->glDisableClientState(0x8076);
}

static inline s32 Sign(s32 a) { return (a >> 31) | ((u32)-a >> 31); }

bool RayAABB(const PVector3 &from, PVector3 to, const PAABB3 &box, PVector3 *at)
{
    PVector3 start = from, end = to;
    for (s32 i = 0; i < 6; i++) {
        fixed a, b;
        const fixed *q = &box.min.x;
        if (i < 3) {
            a = q[i] - ((fixed *)&start)[i];
            b = q[i] - ((fixed *)&end)[i];
        } else {
            a = ((fixed *)&start)[i - 3] - q[i];
            b = ((fixed *)&end)[i - 3] - q[i];
        }
        if (Sign(a) == Sign(b)) {
            if (a > 0.0f)
                return false;
        } else if (a > 0.0f) {
            start += FixDiv(a, a - b) * (end - start);
        } else {
            end = start + FixDiv(a, a - b) * (end - start);
        }
    }
    *at = start;
    return true;
}

// The middle of the group around the unit with the most company. Near units count 100, those between `radius` and `reach` more the
// further away they are.
PVector3 Utils_ComputeGroupCenter(CEntity **units, s32 count, fixed radius, fixed reach)
{
    s32 weights[128], members[128];
    PVector3 sums[128];
    PMemSet(weights, 0, sizeof(weights));
    PMemSet(members, 0, sizeof(members));
    for (s32 i = 0; i < 128; i++)
        sums[i].x = 0, sums[i].y = 0, sums[i].z = 0;
    for (s32 i = 0; i < count; i++) {
        sums[i] = units[i]->position;
        members[i] = 1;
    }
    for (s32 i = 0; i < count - 1; i++) {
        CEntity *a = units[i];
        for (s32 j = i + 1; j < count; j++) {
            CEntity *b = units[j];
            fixed distance = PVector3_DistanceSqr(&a->position, &b->position);
            if (distance < reach) {
                s32 weight;
                if (distance < radius)
                    weight = 100;
                else
                    weight = FixToInt(FixMul(FixDiv(distance - radius, reach - radius), IntToFix(100)));
                weights[i] += weight;
                weights[j] += weight;
                members[i]++;
                members[j]++;
                sums[i] += b->position;
                sums[j] += a->position;
            }
        }
    }
    s32 best = 0;
    for (s32 i = 1; i < count; i++) {
        if (weights[i] > weights[best])
            best = i;
    }
    return sums[best] / IntToFix(members[best]);
}

void Utils_RotateDirection(PVector3 *direction, fixed yaw, fixed pitch)
{
    PVector3 up(0, FIXED(1), 0);
    direction->Rotate(yaw, up);
    PVector3 side;
    PVector3_Cross(&side, direction, &up);
    side.Normalize();
    direction->Rotate(pitch, side);
}

void Utils_GetTM(const PVector3 *direction, const PVector3 *up, fixed *m)
{
    PVector3 right, top;
    PVector3_Cross(&right, up, direction);
    right.Normalize2();
    PVector3_Cross(&top, direction, &right);
    top.Normalize2();
    m[0] = right.x;
    m[4] = right.y;
    m[8] = right.z;
    m[1] = direction->x;
    m[5] = direction->y;
    m[9] = direction->z;
    m[2] = top.x;
    m[6] = top.y;
    m[10] = top.z;
}

fixed PVector3_DistanceSqr(const PVector3 *a, const PVector3 *b)
{
    fixed x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return FixMul(x, x) + FixMul(y, y) + FixMul(z, z);
}
