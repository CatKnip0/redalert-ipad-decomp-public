#include "pmath.h"

extern fixed PSinTab[];                 // a quarter turn further on stands the cosine

// The arc sine in 256ths of the unit PSin takes, in steps of 1/32, 1/128, 1/512, 1/4096 and 1/65536.
static const fixed g_AsinTable0[27] = {
    -0x14601, 0x0, 0x14601, 0x28c53, 0x3d349, 0x51b37, 0x66474, 0x7af57, 0x8fc3f, 0xa4b8d, 0xb9daa, 0xcf305, 0xe4c19,
    0xfa967, 0x110b83, 0x12730c, 0x13e0b9, 0x155555, 0x16d1cc, 0x18572d, 0x19e6b6, 0x1b81e1, 0x1d2a76, 0x1ee2a7,
    0x20ad31, 0x228d9c, 0x248890
};
static const fixed g_AsinTable1[28] = {
    0x221339, 0x228d9c, 0x2309a5, 0x23876b, 0x240706, 0x248890, 0x250c26, 0x2591e7, 0x2619f5, 0x26a476, 0x273194,
    0x27c17d, 0x285465, 0x28ea85, 0x298420, 0x2a217e, 0x2ac2f5, 0x2b68e6, 0x2c13c1, 0x2cc40b, 0x2d7a5e, 0x2e3777,
    0x2efc36, 0x2fc9b5, 0x30a152, 0x3184d3, 0x32768f, 0x3379c1
};
static const fixed g_AsinTable2[27] = {
    0x3238a2, 0x32768f, 0x32b592, 0x32f5ba, 0x333719, 0x3379c1, 0x33bdc8, 0x340345, 0x344a52, 0x34930c, 0x34dd94,
    0x352a10, 0x3578a9, 0x35c991, 0x361d01, 0x36733a, 0x36cc8b, 0x372953, 0x378a02, 0x37ef25, 0x38596e, 0x38c9be,
    0x394144, 0x39c19e, 0x3a4d1f, 0x3ae75a, 0x3b9654
};
static const fixed g_AsinTable3[33] = {
    0x3ad319, 0x3ae75a, 0x3afbed, 0x3b10d5, 0x3b2617, 0x3b3bb7, 0x3b51ba, 0x3b6827, 0x3b7f02, 0x3b9654, 0x3bae22,
    0x3bc677, 0x3bdf5a, 0x3bf8d6, 0x3c12f8, 0x3c2dcb, 0x3c4960, 0x3c65c7, 0x3c8314, 0x3ca160, 0x3cc0c5, 0x3ce165,
    0x3d0369, 0x3d2702, 0x3d4c6e, 0x3d73ff, 0x3d9e1e, 0x3dcb5f, 0x3dfc94, 0x3e3300, 0x3e70c5, 0x3eba0a, 0x3f1984
};
static const fixed g_AsinTop[32] = {
    0x3ebf2c, 0x3ec464, 0x3ec9b2, 0x3ecf17, 0x3ed496, 0x3eda2f, 0x3edfe4, 0x3ee5b6, 0x3eeba8, 0x3ef1bb, 0x3ef7f2,
    0x3efe4f, 0x3f04d5, 0x3f0b88, 0x3f126c, 0x3f1984, 0x3f20d5, 0x3f2867, 0x3f303e, 0x3f3865, 0x3f40e5, 0x3f49c9,
    0x3f5323, 0x3f5d06, 0x3f678d, 0x3f72dc, 0x3f7f28, 0x3f8cc2, 0x3f9c33, 0x3fae83, 0x3fc661, 0x400000
};
static const fixed g_RSqrtStart[8] = {
    0xb504, 0xaaaa, 0xa1e8, 0x9a5f, 0x93cd, 0x8e00, 0x88d6, 0x8432
};

extern "C" {

fixed PAcos(fixed value)
{
    if (value < -0x10000)
        value = -0x10000;
    if (value > 0x10000)
        value = 0x10000;
    return 0x4000 - PAsin(value);
}

fixed interp(const fixed *table, u32 at, u32 shift)
{
    s32 i = (s32)at >> shift;
    fixed a = table[i], b = table[i + 1], c = table[i + 2], d = table[i + 3];
    at &= (1 << shift) - 1;
    fixed second = ((c - a) - (d - b)) >> 2;
    fixed first = second + (c - b);
    first -= (s32)(at * second) >> shift;
    first = at * first >> shift;
    return b + first;
}

fixed PAsin(fixed value)
{
    u32 a = value < 0 ? -value : value;
    fixed result;
    if (a < 0xc000)
        result = interp(g_AsinTable0, a, 11);
    else if (a < 0xf200)
        result = interp(g_AsinTable1, a - 0xc000, 9);
    else if (a < 0xfe00)
        result = interp(g_AsinTable2, a - 0xf200, 7);
    else if (a < 0xffe1)
        result = interp(g_AsinTable3, a - 0xfe00, 4);
    else if (a < 0x10001)
        result = g_AsinTop[a - 0xffe1];
    else
        result = 0x400000;
    result = (result + 0x80) >> 8;
    if (value < 0)
        result = -result;
    return result;
}

fixed PCos(fixed turns)
{
    s32 i = (turns & 0xffff) >> 6;
    fixed from = PSinTab[i + 0x100], part = (turns << 10) & 0xffff;
    return from + FixMul(PSinTab[i + 0x101] - from, part);
}

fixed PCosd(fixed degrees)
{
    s32 turns = degrees / 360;
    s32 i = (turns & 0xffff) >> 6;
    fixed from = PSinTab[i + 0x100], part = (turns << 10) & 0xffff;
    return from + FixMul(PSinTab[i + 0x101] - from, part);
}

fixed PFSqrt(u32 value)
{
    u32 low = 1, high = (value >> 5) + 8;
    if (high > 0xffff)
        high = 0xffff;
    do {
        u32 mid = (low + high) >> 1;
        if (value < mid * mid)
            high = mid - 1;
        else
            low = mid + 1;
    } while (low <= high);
    return (low - 1) << 8;
}

fixed PFRSqrt(fixed value)
{
    if (value == 0)
        return 0x7fffffff;
    if (value == 0x10000)
        return value;
    s32 t, bit;
    if (value & 0xffff0000) {
        t = value >> 16;
        bit = 15;
    } else {
        t = value;
        bit = 31;
    }
    if (t & 0xff00) {
        bit -= 8;
        t >>= 8;
    }
    if (t & 0xf0) {
        bit -= 4;
        t >>= 4;
    }
    if (t & 0xc) {
        bit -= 2;
        t >>= 2;
    }
    if (t & 2)
        bit -= 1;
    fixed r = g_RSqrtStart[(value >> (28 - bit)) & 7] * 2;
    s32 power = bit - 16;
    if (power <= 0)
        r >>= -power >> 1;
    else
        r <<= (power >> 1) + (power & 1);
    if (power & 1)
        r = FixMul(r, 0xb504);
    s32 i = 0;
    do {
        r = FixMul(r >> 1, 0x30000 - FixMul(r, FixMul(value, r)));
        i++;
    } while (i != 3);
    return r;
}

fixed PSin(fixed turns)
{
    s32 i = (turns & 0xffff) >> 6;
    fixed from = PSinTab[i], part = (turns << 10) & 0xffff;
    return from + FixMul(PSinTab[i + 1] - from, part);
}

fixed PSind(fixed degrees)
{
    s32 turns = degrees / 360;
    s32 i = (turns & 0xffff) >> 6;
    fixed from = PSinTab[i], part = (turns << 10) & 0xffff;
    return from + FixMul(PSinTab[i + 1] - from, part);
}

s64 PSinCos(fixed turns)
{
    s32 i = (turns & 0xffff) >> 6;
    fixed part = (turns << 10) & 0xffff;
    fixed s = PSinTab[i];
    s += FixMul(PSinTab[i + 1] - s, part);
    fixed c = PSinTab[i + 0x100];
    c += FixMul(PSinTab[i + 0x101] - c, part);
    return (u32)s | (s64)c << 32;
}

s64 PSinCosd(fixed degrees)
{
    return PSinCos(degrees / 360);
}

fixed PTan(fixed turns)
{
    s32 i = (turns & 0xffff) >> 6;
    fixed part = (turns << 10) & 0xffff;
    fixed cosine = PSinTab[i + 0x100];
    cosine += FixMul(PSinTab[i + 0x101] - cosine, part);
    fixed sine = PSinTab[i];
    sine += FixMul(PSinTab[i + 1] - sine, part);
    if (cosine == 0)
        return 0;
    return FixDiv(sine, cosine);
}

}
