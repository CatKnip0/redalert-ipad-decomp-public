// An emitter's definition, read from a particle system file.
#include "particles.h"
#include "pfile.h"

#define MAX(a, b) ((a) >= (b) ? (a) : (b))

CParticleSystemProperties::CParticleSystemProperties()
    : texture(0), loop(0), blend(0x2100), count_start(0), count_max(0), emit_time(0), lifetime(0),
      time_scale(0), speed_min(0), speed_max(0), cone_min(0), cone_max(0), size_keys(0), size_times(0),
      sizes(0), colour_keys(0), colour_times(0), red(0), green(0), blue(0), alpha(0), rotation_keys(0),
      rotation_times(0), rotations(0)
{
    spawn_min.x = 0;
    spawn_min.y = 0;
    spawn_min.z = 0;
    spawn_max.x = 0;
    spawn_max.y = 0;
    spawn_max.z = 0;
    unused.x = 0;
    unused.y = 0;
    unused.z = 0;
    acceleration.x = 0;
    acceleration.y = 0;
    acceleration.z = 0;
    damping.x = 0;
    damping.y = 0;
    damping.z = 0;
}

static inline void SetVector(PVector3 &v, fixed x, fixed y, fixed z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

CParticleSystemProperties::CParticleSystemProperties(const CParticleSystemProperties &other)
{
    texture = other.texture;
    loop = other.loop;
    blend = other.blend;
    count_start = other.count_start;
    count_max = other.count_max;
    emit_time = other.emit_time;
    lifetime = other.lifetime;
    time_scale = other.time_scale;
    SetVector(spawn_min, other.spawn_min.x, other.spawn_min.y, other.spawn_min.z);
    SetVector(spawn_max, other.spawn_max.x, other.spawn_max.y, other.spawn_max.z);
    speed_min = other.speed_min;
    speed_max = other.speed_max;
    cone_min = other.cone_min;
    cone_max = other.cone_max;
    SetVector(unused, other.unused.x, other.unused.y, other.unused.z);
    SetVector(acceleration, other.acceleration.x, other.acceleration.y, other.acceleration.z);
    SetVector(damping, other.damping.x, other.damping.y, other.damping.z);
    size_keys = other.size_keys;
    size_times = new fixed[size_keys];
    PMemCopy(size_times, other.size_times, size_keys * 4);
    sizes = new fixed[size_keys];
    PMemCopy(sizes, other.sizes, size_keys * 4);
    colour_keys = other.colour_keys;
    colour_times = new fixed[colour_keys];
    PMemCopy(colour_times, other.colour_times, colour_keys * 4);
    red = new u8[colour_keys];
    PMemCopy(red, other.red, colour_keys);
    green = new u8[colour_keys];
    PMemCopy(green, other.green, colour_keys);
    blue = new u8[colour_keys];
    PMemCopy(blue, other.blue, colour_keys);
    alpha = new u8[colour_keys];
    PMemCopy(alpha, other.alpha, colour_keys);
    rotation_keys = other.rotation_keys;
    rotation_times = new fixed[rotation_keys];
    PMemCopy(rotation_times, other.rotation_times, rotation_keys * 4);
    rotations = new fixed[rotation_keys];
    PMemCopy(rotations, other.rotations, rotation_keys * 4);
}

void CParticleSystemProperties::FixMissingFrames4UI8(fixed **times, u8 **r, u8 **g, u8 **b, u8 **a, s32 *count,
                                               fixed from, fixed to)
{
    s32 more = *count;
    if (from < (*times)[0])
        more++;
    if ((*times)[*count - 1] < to)
        more++;
    if (more != *count) {
        fixed *new_times = new fixed[more];
        PMemSet(new_times, 0, more * 4);
        u8 *new_r = new u8[more];
        PMemSet(new_r, 0, more);
        u8 *new_g = new u8[more];
        PMemSet(new_g, 0, more);
        u8 *new_b = new u8[more];
        PMemSet(new_b, 0, more);
        u8 *new_a = new u8[more];
        PMemSet(new_a, 0, more);
        s32 at = 0;
        if (from < (*times)[0]) {
            new_times[0] = from;
            new_r[0] = (*r)[0];
            new_g[0] = (*g)[0];
            new_b[0] = (*b)[0];
            new_a[0] = (*a)[0];
            at = 1;
        }
        PMemCopy(new_times + at, *times, *count * 4);
        PMemCopy(new_r + at, *r, *count);
        PMemCopy(new_g + at, *g, *count);
        PMemCopy(new_b + at, *b, *count);
        PMemCopy(new_a + at, *a, *count);
        if (to > (*times)[*count - 1]) {
            s32 end = at + *count;
            new_times[end] = to;
            new_r[end] = (*r)[*count - 1];
            new_g[end] = (*g)[*count - 1];
            new_b[end] = (*b)[*count - 1];
            new_a[end] = (*a)[*count - 1];
        }
        if (*times)
            delete[] *times;
        *times = 0;
        if (*r)
            delete[] *r;
        *r = 0;
        if (*g)
            delete[] *g;
        *g = 0;
        if (*b)
            delete[] *b;
        *b = 0;
        if (*a)
            delete[] *a;
        *a = 0;
        *times = new_times;
        *r = new_r;
        *g = new_g;
        *b = new_b;
        *a = new_a;
        *count = more;
    }
}

void CParticleSystemProperties::FixMissingFrames1I32(fixed **times, fixed **values, s32 *count, fixed from, fixed to)
{
    s32 more = *count;
    if (from < (*times)[0])
        more++;
    if ((*times)[*count - 1] < to)
        more++;
    if (more != *count) {
        fixed *new_times = new fixed[more];
        PMemSet(new_times, 0, more * 4);
        fixed *new_values = new fixed[more];
        PMemSet(new_values, 0, more * 4);
        s32 at = 0;
        if (from < (*times)[0]) {
            new_times[0] = from;
            new_values[0] = (*values)[0];
            at = 1;
        }
        PMemCopy(new_times + at, *times, *count * 4);
        PMemCopy(new_values + at, *values, *count * 4);
        if (to > (*times)[*count - 1]) {
            s32 end = at + *count;
            new_times[end] = to;
            new_values[end] = (*values)[*count - 1];
        }
        if (*times)
            delete[] *times;
        *times = 0;
        if (*values)
            delete[] *values;
        *values = 0;
        *times = new_times;
        *values = new_values;
        *count = more;
    }
}

void CParticleSystemProperties::FixKeyframeMargins()
{
    fixed end = MAX(size_times[size_keys - 1], colour_times[colour_keys - 1]);
    end = MAX(end, lifetime);
    end = MAX(end, rotation_times[rotation_keys - 1]);
    FixMissingFrames1I32(&size_times, &sizes, &size_keys, 0, end);
    FixMissingFrames4UI8(&colour_times, &red, &green, &blue, &alpha, &colour_keys, 0, end);
    FixMissingFrames1I32(&rotation_times, &rotations, &rotation_keys, 0, end);
}

void CParticleSystemProperties::Cleanup()
{
    if (size_times)
        delete[] size_times;
    size_times = 0;
    if (sizes)
        delete[] sizes;
    sizes = 0;
    if (colour_times)
        delete[] colour_times;
    colour_times = 0;
    if (red)
        delete[] red;
    red = 0;
    if (green)
        delete[] green;
    green = 0;
    if (blue)
        delete[] blue;
    blue = 0;
    if (alpha)
        delete[] alpha;
    alpha = 0;
    if (rotation_times)
        delete[] rotation_times;
    rotation_times = 0;
    if (rotations)
        delete[] rotations;
    rotations = 0;
}

CParticleSystemProperties::~CParticleSystemProperties()
{
    Cleanup();
}

void CParticleSystemProperties::LoadPSProperties(const char *name)
{
    PFile *file = new PFile(name, 1);
    if (file && !file->IsOpen()) {
        delete file;
        return;
    }
    if (file) {
        Cleanup();
        file->Read(&texture, 4);
        file->Read(&loop, 4);
        file->Read(&blend, 4);
        file->Read(&count_start, 4);
        file->Read(&count_max, 4);
        file->Read(&emit_time, 4);
        emit_time = FIXED(emit_time / 1000.0f);
        file->Read(&lifetime, 4);
        file->Read(&time_scale, 4);
        lifetime = FIXED(lifetime / 1000.0f);
        time_scale = FIXED(time_scale / 1000.0f);
        file->Read(&spawn_min.x, 4);
        file->Read(&spawn_max.x, 4);
        file->Read(&spawn_min.y, 4);
        file->Read(&spawn_max.y, 4);
        file->Read(&spawn_min.z, 4);
        file->Read(&spawn_max.z, 4);
        spawn_min.x = FIXED(spawn_min.x / 1000.0f);
        spawn_min.y = FIXED(spawn_min.y / 1000.0f);
        spawn_min.z = FIXED(spawn_min.z / 1000.0f);
        spawn_max.x = FIXED(spawn_max.x / 1000.0f);
        spawn_max.y = FIXED(spawn_max.y / 1000.0f);
        spawn_max.z = FIXED(spawn_max.z / 1000.0f);
        file->Read(&speed_min, 4);
        file->Read(&speed_max, 4);
        file->Read(&cone_min, 4);
        file->Read(&cone_max, 4);
        file->Read(&unused.x, 4);
        file->Read(&unused.y, 4);
        file->Read(&unused.z, 4);
        speed_min = FIXED(speed_min / 1000.0f);
        speed_max = FIXED(speed_max / 1000.0f);
        cone_min = FIXED(cone_min / 360.0f);
        cone_max = FIXED(cone_max / 360.0f);
        file->Read(&acceleration.x, 4);
        file->Read(&acceleration.y, 4);
        file->Read(&acceleration.z, 4);
        acceleration.x = FIXED(acceleration.x / 1000.0f);
        acceleration.y = FIXED(acceleration.y / 1000.0f);
        acceleration.z = FIXED(acceleration.z / 1000.0f);
        file->Read(&damping.x, 4);
        file->Read(&damping.y, 4);
        file->Read(&damping.z, 4);
        damping.x = FIXED(damping.x / 1000.0f);
        damping.y = FIXED(damping.y / 1000.0f);
        damping.z = FIXED(damping.z / 1000.0f);
        file->Read(&size_keys, 4);
        size_times = new fixed[size_keys];
        PMemSet(size_times, 0, size_keys * 4);
        sizes = new fixed[size_keys];
        PMemSet(sizes, 0, size_keys * 4);
        for (s32 i = 0; i < size_keys; i++) {
            file->Read(&size_times[i], 4);
            file->Read(&sizes[i], 4);
            size_times[i] = FIXED(size_times[i] / 1000.0f);
            sizes[i] = FIXED(sizes[i] / 1000.0f);
        }
        file->Read(&colour_keys, 4);
        colour_times = new fixed[colour_keys];
        PMemSet(colour_times, 0, colour_keys * 4);
        red = new u8[colour_keys];
        PMemSet(red, 0, colour_keys);
        green = new u8[colour_keys];
        PMemSet(green, 0, colour_keys);
        blue = new u8[colour_keys];
        PMemSet(blue, 0, colour_keys);
        alpha = new u8[colour_keys];
        PMemSet(alpha, 0, colour_keys);
        for (s32 i = 0; i < colour_keys; i++) {
            s32 value;
            file->Read(&colour_times[i], 4);
            colour_times[i] = FIXED(colour_times[i] / 1000.0f);
            file->Read(&value, 4);
            red[i] = value;
            file->Read(&value, 4);
            green[i] = value;
            file->Read(&value, 4);
            blue[i] = value;
            file->Read(&value, 4);
            alpha[i] = value;
        }
        file->Read(&rotation_keys, 4);
        rotation_times = new fixed[rotation_keys];
        PMemSet(rotation_times, 0, rotation_keys * 4);
        rotations = new fixed[rotation_keys];
        PMemSet(rotations, 0, rotation_keys * 4);
        for (s32 i = 0; i < rotation_keys; i++) {
            file->Read(&rotation_times[i], 4);
            file->Read(&rotations[i], 4);
            rotation_times[i] = FIXED(rotation_times[i] / 1000.0f);
            rotations[i] = IntToFix(rotations[i]);
        }
        file->Close();
        delete file;
        FixKeyframeMargins();
    }
}
