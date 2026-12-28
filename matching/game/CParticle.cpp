// One particle: a point with a velocity and an acceleration.
#include "particles.h"
#include <string.h>

static PVector3 ScaleVector(fixed by, const PVector3 &v)
{
    PVector3 result;
    memset(&result, 0, sizeof(result));
    result.x = FixMul(v.x, by);
    result.y = FixMul(v.y, by);
    result.z = FixMul(v.z, by);
    return result;
}

PVector3 MultiplyComponents(const PVector3 &a, const PVector3 &b);

CParticle::CParticle()
{
    age = 0;
    size_key = 0;
    colour_key = 0;
    rotation_key = 0;
    position.x = 0;
    position.y = 0;
    position.z = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    acceleration.x = 0;
    acceleration.y = 0;
    acceleration.z = 0;
}

void CParticle::CopyFromParticle(const CParticle &other)
{
    position = other.GetPosition();
    velocity = other.GetVelocity();
    acceleration = other.GetAcceleration();
    age = other.age;
    size_key = other.size_key;
    colour_key = other.colour_key;
    rotation_key = other.rotation_key;
}

bool CParticle::UpdateParticle(u32 ms, const CParticleSystemProperties *properties)
{
    PVector3 one(FIXED(1), FIXED(1), FIXED(1));
    fixed dt = FIXED(ms / 1000.0f);
    age += dt;
    if (age > properties->lifetime)
        return true;
    position += ScaleVector(dt, velocity);
    velocity += ScaleVector(dt, acceleration);
    acceleration = MultiplyComponents(one - properties->damping * dt, acceleration);
    while (properties->size_times[size_key + 1] < age)
        size_key++;
    while (properties->colour_times[colour_key + 1] < age)
        colour_key++;
    while (properties->rotation_times[rotation_key + 1] < age)
        rotation_key++;
    return false;
}

PVector3 MultiplyComponents(const PVector3 &a, const PVector3 &b)
{
    PVector3 result;
    memset(&result, 0, sizeof(result));
    result.x = FixMul(a.x, b.x);
    result.y = FixMul(a.y, b.y);
    result.z = FixMul(a.z, b.z);
    return result;
}
