// Particle effects: the engine, its definitions read from particles/*.bin, and the running effects.
#ifndef MATCHING_PARTICLES_H
#define MATCHING_PARTICLES_H
#include "types.h"
#include "pmath.h"
#include "autovec.h"
#include "gles.h"

PVector3 operator*(const PVector3 &v, fixed by);

class CParticleSystemProperties {       // one emitter's definition, 0xa0 bytes
public:
    CParticleSystemProperties();
    CParticleSystemProperties(const CParticleSystemProperties &other);
    virtual ~CParticleSystemProperties();
    void LoadPSProperties(const char *name);
    void Cleanup();
    void FixKeyframeMargins();
    void FixMissingFrames1I32(fixed **times, fixed **values, s32 *count, fixed from, fixed to);
    void FixMissingFrames4UI8(fixed **times, u8 **r, u8 **g, u8 **b, u8 **a, s32 *count, fixed from, fixed to);
    s32 texture;                        // 0x04, into CParticleEngine::textures
    s32 loop;                           // 0x08: 0 once, 1 for ever
    s32 blend;                          // 0x0c, GL texture environment: 0x104 adds
    s32 count_start, count_max;         // 0x10
    fixed emit_time;                    // 0x18, over which the count goes from start to max; seconds
    fixed lifetime;                     // 0x1c, seconds
    fixed time_scale;                   // 0x20
    PVector3 spawn_min, spawn_max;      // 0x24, box round the emitter
    fixed speed_min, speed_max;         // 0x3c
    fixed cone_min, cone_max;           // 0x44, angle from straight up, in turns
    PVector3 unused;                    // 0x4c, read and copied, never used
    PVector3 acceleration;              // 0x58
    PVector3 damping;                   // 0x64, share of the acceleration lost a second
    s32 size_keys;                      // 0x70
    fixed *size_times, *sizes;          // 0x74
    s32 colour_keys;                    // 0x7c
    fixed *colour_times;                // 0x80
    u8 *red, *green, *blue, *alpha;     // 0x84
    s32 rotation_keys;                  // 0x94
    fixed *rotation_times, *rotations;  // 0x98
};

class CParticleEffectProperties {       // one effect's definition: which emitters it has
public:
    CParticleEffectProperties();
    CParticleEffectProperties(const CParticleEffectProperties &other);
    virtual ~CParticleEffectProperties();
    void LoadEffect(const char *name);
    void Cleanup();
    s32 count;                          // 0x04
    s32 *systems;                       // 0x08, into CParticleEngine::system_properties
};

class CParticle {                       // 0x38 bytes
public:
    CParticle();
    virtual ~CParticle() {}
    void CopyFromParticle(const CParticle &other);
    bool UpdateParticle(u32 ms, const CParticleSystemProperties *properties);
    PVector3 GetPosition() const { return position; }
    PVector3 GetVelocity() const { return velocity; }
    PVector3 GetAcceleration() const { return acceleration; }
    void SetPosition(fixed x, fixed y, fixed z)
    {
        position.x = x;
        position.y = y;
        position.z = z;
    }
    void SetAcceleration(PVector3 to)
    {
        acceleration.x = to.x;
        acceleration.y = to.y;
        acceleration.z = to.z;
    }
    PVector3 position;                  // 0x04
    PVector3 velocity;                  // 0x10
    PVector3 acceleration;              // 0x1c
    fixed age;                          // 0x28
    s32 size_key, colour_key, rotation_key;     // 0x2c, the last track key passed
};

class CParticleSystem {                 // one running emitter, 0x3c bytes
public:
    CParticleSystem(PVector3 at);
    virtual ~CParticleSystem();
    virtual void InitParticleSystem(const CParticleSystemProperties *definition);             // vt+0x08
    virtual s32 UpdatePS(s32 ms);                                                 // 1 when all have died
    virtual s32 RenderPS(GLES *gl);                                                 // vt+0x10, triangles drawn
    virtual void SetLastLoop();
    virtual void ResetSystem();                                                       // vt+0x18
    virtual void ResetParticle(s32 i);
    virtual void CopyParticle(s32 to, s32 from);                            // vt+0x20
    virtual fixed GetParticleRadius(s32 i);
    virtual u32 GetParticleColor(s32 i);                                       // vt+0x28
    virtual fixed GetParticleRotation(s32 i);
    void SetEmitter(PVector3 to) { emitter = to; }
    CParticle *particles;               // 0x04
    const CParticleSystemProperties *properties;        // 0x08, its own copy
    PVector3 emitter;                   // 0x0c
    u8 one_shot;                        // 0x18
    PVector3 *vertices;                 // 0x1c, four a particle
    fixed *texcoords;                   // 0x20
    u32 *colours;                       // 0x24
    u16 *indices;                       // 0x28, two triangles a particle
    s32 count;                          // 0x2c, particles alive
    fixed age;                          // 0x30
    bool full;                          // 0x34, the emit time has passed
    s32 dead;                           // 0x38
};

class CParticleEffect {                 // 0x2c bytes
public:
    CParticleEffect(PVector3 at, s32 id);
    virtual ~CParticleEffect();
    void InitParticleEffect(const CParticleEffectProperties &definition);
    s32 UpdatePEf(s32 ms);                 // 1 when no emitter is left
    void SetOriginPEf(PVector3 at);
    void SetEffectLastLoop(s32 id);
    s32 RenderPEf(GLES *gl);
    PVector3 position;                  // 0x04
    CParticleEffectProperties *properties;      // 0x10
    s32 id;                             // 0x14, -1 for an effect its caller owns
    CAutoVec<CParticleSystem *> systems;        // 0x18
};

struct ParticleTexture { const char *name; s32 format; };

class CParticleEngine {                 // 0x54 bytes
public:
    CParticleEngine();
    virtual ~CParticleEngine();
    static void Destroy();
    CParticleEffect *CreateParticleEffect(PVector3 at, s32 effect);
    s32 AddParticleEffect(PVector3 at, s32 effect);
    void InitParticleEngine(void *unused);
    s32 RenderPE(GLES *gl);
    void UpdatePE(u32 ms);
    CParticleSystemProperties *system_properties;       // 0x04, 18
    CParticleEffectProperties *effect_properties;       // 0x08, 10
    CAutoVec<CParticleEffect *> effects;                // 0x0c, those it deletes itself
    s32 textures[12];                   // 0x20
    s32 next_id;                        // 0x50
};
extern CParticleEngine *g_ParticleEngine;
void ParticleManager_DeleteAllEffects(CParticleEngine *engine);
void Stub_66f34(CParticleEngine *engine);
void CParticleEngine_CreatePEInstance(void *unused);
#endif
