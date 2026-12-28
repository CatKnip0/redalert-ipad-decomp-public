// A running effect: the emitters its definition names.
#include "particles.h"

CParticleEffect::CParticleEffect(PVector3 at, s32 id)
    : position(at), properties(0), id(id), systems(16, 16)
{
}

void CParticleEffect::InitParticleEffect(const CParticleEffectProperties &definition)
{
    properties = new CParticleEffectProperties(definition);
    for (s32 i = 0; i < properties->count; i++) {
        CParticleSystemProperties *system = &g_ParticleEngine->system_properties[properties->systems[i]];
        CParticleSystem *emitter = new CParticleSystem(position);
        emitter->InitParticleSystem(system);
        systems.Push(emitter);
    }
}

s32 CParticleEffect::UpdatePEf(s32 ms)
{
    s32 count = systems.getLength();
    for (s32 i = 0; i < count; i++) {       // see Terrain::Update
        if (systems[i] && systems[i]->UpdatePS(ms) == 1) {
            if (systems[i]) {
                delete systems[i];
                systems[i] = 0;
            }
            systems.RemoveAt(i);
            i--;
            count--;
        }
    }
    return systems.last == -1;
}

void CParticleEffect::SetOriginPEf(PVector3 at)
{
    position = at;
    for (s32 i = 0; i < systems.getLength(); i++)
        systems[i]->SetEmitter(position);
}

void CParticleEffect::SetEffectLastLoop(s32 which)
{
    if (id != which)
        return;
    for (s32 i = 0; i < systems.getLength(); i++)
        systems[i]->SetLastLoop();
}

s32 CParticleEffect::RenderPEf(GLES *gl)
{
    s32 triangles = 0;
    for (s32 i = 0; i < systems.getLength(); i++)
        triangles += systems[i]->RenderPS(gl);
    return triangles;
}

CParticleEffect::~CParticleEffect()
{
    if (properties) {
        delete properties;
        properties = 0;
    }
    for (s32 i = 0; i < systems.getLength(); i++) {
        if (systems[i]) {
            delete systems[i];
            systems[i] = 0;
        }
    }
    systems.Clear();
}
