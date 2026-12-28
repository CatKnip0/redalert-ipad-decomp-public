// One emitter: its particles and the quads that face the camera.
#include "particles.h"
#include <string.h>
#include "level.h"

PVector3 MultiplyComponents(const PVector3 &a, const PVector3 &b);

static PVector3 Fixed_ScaleVector3(fixed by, const PVector3 &v)
{
    PVector3 result;
    memset(&result, 0, sizeof(result));
    result.x = FixMul(v.x, by);
    result.y = FixMul(v.y, by);
    result.z = FixMul(v.z, by);
    return result;
}

CParticleSystem::CParticleSystem(PVector3 at)
{
    particles = 0;
    properties = 0;
    emitter = at;
    one_shot = false;
    vertices = 0;
    texcoords = 0;
    colours = 0;
    indices = 0;
    count = 0;
    age = 0;
    full = false;
    dead = 0;
}

void CParticleSystem::ResetSystem()
{
    count = properties->count_start;
    age = 0;
    full = false;
    dead = 0;
    for (s32 i = properties->count_max - 1; i >= 0; i--)
        ResetParticle(i);
}

u32 CParticleSystem::GetParticleColor(s32 i)
{
    CParticle &particle = particles[i];
    s32 key = particle.colour_key;
    fixed t = FixDiv(particle.age - properties->colour_times[key],
                     properties->colour_times[key + 1] - properties->colour_times[key]);
    fixed u = FIXED(1) - t;
    u8 r = FixMul(u, properties->red[key]) + FixMul(t, properties->red[key + 1]);
    u8 g = FixMul(u, properties->green[key]) + FixMul(t, properties->green[key + 1]);
    u8 b = FixMul(u, properties->blue[key]) + FixMul(t, properties->blue[key + 1]);
    u8 a = FixMul(u, properties->alpha[key]) + FixMul(t, properties->alpha[key + 1]);
    return a << 24 | b << 16 | g << 8 | r;
}

void CParticleSystem::SetLastLoop()
{
    one_shot = true;
}

void CParticleSystem::CopyParticle(s32 to, s32 from)
{
    particles[to].CopyFromParticle(particles[from]);
    PMemCopy(&vertices[to * 4], &vertices[from * 4], 4 * sizeof(PVector3));
    PMemCopy(&colours[to * 4], &colours[from * 4], 4 * sizeof(u32));
}

s32 CParticleSystem::RenderPS(GLES *gl)
{
    PTextureManager *manager = CSceneManager::GetInstance()->textures;
    gl->glVertexPointer(3, 0x140c, 0, vertices);
    gl->glTexCoordPointer(2, 0x140c, 0, texcoords);
    gl->glColorPointer(4, 0x1401, 0, colours);
    gl->glEnableClientState(0x8074);
    gl->glEnableClientState(0x8078);
    gl->glEnableClientState(0x8076);
    gl->glDisable(0xb44);
    gl->glShadeModel(0x1d00);
    gl->glDepthMask(0);
    gl->glEnable(0xb71);
    gl->glDisable(0xbc0);
    gl->glTexEnvx(0x2300, 0x2200, properties->blend);
    gl->glTexParameterx(0xde1, 0x2801, 0x2601);
    gl->glTexParameterx(0xde1, 0x2800, 0x2601);
    manager->SetTexture(g_ParticleEngine->textures[properties->texture]);
    gl->glEnable(0xde1);
    gl->glEnable(0xbe2);
    if (properties->blend == 0x104)
        gl->glBlendFunc(0x302, 1);
    else
        gl->glBlendFunc(0x302, 0x303);
    gl->glDrawElements(4, count * 6, 0x1403, indices);
    gl->glDisable(0xde1);
    gl->glDepthMask(1);
    gl->glDisableClientState(0x8074);
    gl->glDisableClientState(0x8078);
    gl->glDisableClientState(0x8076);
    gl->glBlendFunc(0x302, 0x303);
    return count * 2;
}

void CParticleSystem::InitParticleSystem(const CParticleSystemProperties *definition)
{
    properties = new CParticleSystemProperties(*definition);
    count = definition->count_start;
    switch (properties->loop) {
    case 0: one_shot = true; break;
    case 1: one_shot = false; break;
    }
    particles = new CParticle[properties->count_max];
    vertices = new PVector3[properties->count_max * 4];
    colours = new u32[properties->count_max * 4];
    ResetSystem();
    texcoords = new fixed[properties->count_max * 8];
    for (s32 i = 0; i < properties->count_max; i++) {
        texcoords[i * 8] = 0;
        texcoords[i * 8 + 1] = 0;
        texcoords[i * 8 + 2] = FIXED(1);
        texcoords[i * 8 + 3] = 0;
        texcoords[i * 8 + 4] = 0;
        texcoords[i * 8 + 5] = FIXED(1);
        texcoords[i * 8 + 6] = FIXED(1);
        texcoords[i * 8 + 7] = FIXED(1);
    }
    indices = new u16[(properties->count_max << 2) + (properties->count_max << 1)];
    for (s32 i = 0; i < properties->count_max; i++) {
        indices[(i << 2) + (i << 1)] = (i << 2);
        indices[(i << 2) + (i << 1) + 1] = (i << 2) + 2;
        indices[(i << 2) + (i << 1) + 2] = (i << 2) + 3;
        indices[(i << 2) + (i << 1) + 3] = (i << 2);
        indices[(i << 2) + (i << 1) + 4] = (i << 2) + 3;
        indices[(i << 2) + (i << 1) + 5] = (i << 2) + 1;
    }
}

CParticleSystem::~CParticleSystem()
{
    if (particles)
        delete[] particles;
    particles = 0;
    if (properties) {
        delete properties;
        properties = 0;
    }
    if (vertices)
        delete[] vertices;
    vertices = 0;
    if (texcoords)
        delete[] texcoords;
    texcoords = 0;
    if (colours)
        delete[] colours;
    colours = 0;
    if (indices)
        delete[] indices;
    indices = 0;
}

fixed CParticleSystem::GetParticleRadius(s32 i)
{
    CParticle &particle = particles[i];
    s32 key = particle.size_key;
    fixed t = FixDiv(particle.age - properties->size_times[key],
                     properties->size_times[key + 1] - properties->size_times[key]);
    return FixMul(FIXED(1) - t, properties->sizes[key]) + FixMul(t, properties->sizes[key + 1]);
}

fixed CParticleSystem::GetParticleRotation(s32 i)
{
    CParticle &particle = particles[i];
    s32 key = particle.rotation_key;
    fixed t = FixDiv(particle.age - properties->rotation_times[key],
                     properties->rotation_times[key + 1] - properties->rotation_times[key]);
    return FixMul(FIXED(1) - t, properties->rotations[key]) + FixMul(t, properties->rotations[key + 1]);
}

void CParticleSystem::ResetParticle(s32 i)
{
    PVector3 at;
    CCamera *camera = CSceneManager::GetInstance()->camera;
    particles[i].age = 0;
    particles[i].size_key = 0;
    particles[i].colour_key = 0;
    particles[i].rotation_key = 0;
    fixed size = GetParticleRadius(i);
    PVector3 right = Fixed_ScaleVector3(size, PVector3(camera->right));
    PVector3 up = Fixed_ScaleVector3(size, PVector3(camera->up));
    fixed x = emitter.x + Utils_Random(properties->spawn_min.x, properties->spawn_max.x);
    fixed y = emitter.y + Utils_Random(properties->spawn_min.y, properties->spawn_max.y);
    fixed z = emitter.z + Utils_Random(properties->spawn_min.z, properties->spawn_max.z);
    at.x = x;
    at.y = y;
    at.z = z;
    particles[i].SetPosition(x, y, z);
    vertices[i * 4] = at - right - up;
    vertices[i * 4 + 1] = at + right - up;
    vertices[i * 4 + 2] = at - right + up;
    vertices[i * 4 + 3] = at + right + up;
    fixed angle = GetParticleRotation(i);
    PVector3 axis = camera->forward;
    vertices[i * 4] -= at;
    vertices[i * 4].Rotate(angle, axis);
    vertices[i * 4] += at;
    vertices[i * 4 + 1] -= at;
    vertices[i * 4 + 1].Rotate(angle, axis);
    vertices[i * 4 + 1] += at;
    vertices[i * 4 + 2] -= at;
    vertices[i * 4 + 2].Rotate(angle, axis);
    vertices[i * 4 + 2] += at;
    vertices[i * 4 + 3] -= at;
    vertices[i * 4 + 3].Rotate(angle, axis);
    vertices[i * 4 + 3] += at;
    fixed speed = Utils_Random(properties->speed_min, properties->speed_max);
    fixed cone = Utils_Random(properties->cone_min, properties->cone_max);
    fixed turn = Utils_Random(0, 359) * 65536 / 360;
    s64 flat = FixMul(speed, PSin(cone));
    PVector3 &velocity = particles[i].velocity;
    velocity.x = flat * PCos(turn) >> 16;
    velocity.y = FixMul(speed, PCos(cone));
    velocity.z = flat * PSin(turn) >> 16;
    particles[i].SetAcceleration(properties->acceleration);
    u32 colour = GetParticleColor(i);
    colours[i * 4] = colour;
    colours[i * 4 + 1] = colour;
    colours[i * 4 + 2] = colour;
    colours[i * 4 + 3] = colour;
}

static inline void Translate(PVector3 &point, fixed x, fixed y, fixed z)
{
    point.x += x;
    point.y += y;
    point.z += z;
}

s32 CParticleSystem::UpdatePS(s32 ms)
{
    u32 step = (u32)(properties->time_scale * ms) >> 16;
    CCamera *camera = CSceneManager::GetInstance()->camera;
    fixed dt = FIXED(step / 1000.0f);
    PVector3 moved, by(dt, dt, dt);
    age += dt;
    if (!full) {
        fixed t = FixDiv(age, properties->emit_time);
        if (t >= FIXED(1))
            t = FIXED(1);
        s32 wanted = FixToInt(properties->count_start * (FIXED(1) - t) + properties->count_max * t);
        if (wanted > dead + count)
            count = wanted - dead;
        if (age >= properties->emit_time)
            full = true;
    }
    for (s32 i = 0; i < count; i++) {
        moved = MultiplyComponents(particles[i].GetVelocity(), by);
        Translate(vertices[i * 4], moved.x, moved.y, moved.z);
        Translate(vertices[i * 4 + 1], moved.x, moved.y, moved.z);
        Translate(vertices[i * 4 + 2], moved.x, moved.y, moved.z);
        Translate(vertices[i * 4 + 3], moved.x, moved.y, moved.z);
        fixed size = GetParticleRadius(i);
        PVector3 right = Fixed_ScaleVector3(size, PVector3(camera->right));
        PVector3 up = Fixed_ScaleVector3(size, PVector3(camera->up));
        PVector3 at = particles[i].GetPosition();
        vertices[i * 4] = at - right - up;
        vertices[i * 4 + 1] = at + right - up;
        vertices[i * 4 + 2] = at - right + up;
        vertices[i * 4 + 3] = at + right + up;
        fixed angle = GetParticleRotation(i);
        PVector3 axis = camera->forward;
        vertices[i * 4] -= at;
        vertices[i * 4].Rotate(angle, axis);
        vertices[i * 4] += at;
        vertices[i * 4 + 1] -= at;
        vertices[i * 4 + 1].Rotate(angle, axis);
        vertices[i * 4 + 1] += at;
        vertices[i * 4 + 2] -= at;
        vertices[i * 4 + 2].Rotate(angle, axis);
        vertices[i * 4 + 2] += at;
        vertices[i * 4 + 3] -= at;
        vertices[i * 4 + 3].Rotate(angle, axis);
        vertices[i * 4 + 3] += at;
        u32 colour = GetParticleColor(i);
        colours[i * 4] = colour;
        colours[i * 4 + 1] = colour;
        colours[i * 4 + 2] = colour;
        colours[i * 4 + 3] = colour;
        if (particles[i].UpdateParticle(step, properties)) {
            if (one_shot == 1) {
                if (++dead == properties->count_max)
                    return 1;
                if (--count > 0)
                    CopyParticle(i, count);
                ResetParticle(count);
                i--;
            } else {
                ResetParticle(i);
            }
        }
    }
    return 0;
}
