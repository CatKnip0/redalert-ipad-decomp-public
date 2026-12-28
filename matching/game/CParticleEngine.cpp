// The engine: the definitions, the textures and the effects it runs itself.
#include "particles.h"
#include "level.h"
class CKeyController;
CKeyController *CKeyController_GetInstance();

CParticleEngine *g_ParticleEngine;

const char *const g_ParticleSystemNames[18] = {
    "particles/explosion_flame_particle_system.bin",
    "particles/explosion_fumes_particle_system.bin",
    "particles/explosion_debris_particle_system.bin",
    "particles/fire_flame_particle_system.bin",
    "particles/fire_fumes_particle_system.bin",
    "particles/smoke_fumes_particle_system.bin",
    "particles/dust_powder_particle_system.bin",
    "particles/rocket_fumes_particle_system.bin",
    "particles/dust_weather_system.bin",
    "particles/light_weather_system.bin",
    "particles/fire_flame_only_once_particle_system.bin",
    "particles/abomb_blast_particle_system.bin",
    "particles/abomb_ring1_particle_system.bin",
    "particles/abomb_ring2_particle_system.bin",
    "particles/stage_explosion_flame_particle_system.bin",
    "particles/stage_explosion_fumes_particle_system.bin",
    "particles/stage_explosion_debris_particle_system.bin",
    "particles/rocket_angel_trail_particle_system.bin",
};
const char *const g_ParticleEffectNames[10] = {
    "particles/explosion_particle_effect.bin",
    "particles/fire_particle_effect.bin",
    "particles/smoke_particle_effect.bin",
    "particles/dust_particle_effect.bin",
    "particles/rocket_particle_effect.bin",
    "particles/weather_particle_effect.bin",
    "particles/explosion_barrel_particle_effect.bin",
    "particles/abomb_particle_effect.bin",
    "particles/stage_explosion_particle_effect.bin",
    "particles/rocket_angel_particle_effect.bin",
};
const ParticleTexture g_ParticleTextures[12] = {
    {"particles/explosionFlameParticle.png", 0x8c80},
    {"particles/explosionFumesParticle.png", 0x8c80},
    {"particles/explosionDebrisParticle.png", 0x8c80},
    {"particles/fireFlameParticle.png", 0x8c80},
    {"particles/fireFumesParticle.png", 0x8c80},
    {"particles/smokeFumesParticle.png", 0x8c80},
    {"particles/DustPowderParticle.png", 0x8c80},
    {"particles/weatherCloud.png", 0x8c80},
    {"particles/weatherLight.png", 0x8c80},
    {"particles/abombBlast.png", 0x8c80},
    {"particles/abombSmoke.png", 0x8c80},
    {"particles/rocketAngelTrailParticle.png", 0x8c80},
};

void ParticleManager_DeleteAllEffects(CParticleEngine *engine)
{
    for (s32 i = 0; i < engine->effects.getLength(); i++) {
        if (engine->effects[i]) {
            delete engine->effects[i];
            engine->effects[i] = 0;
        }
    }
    engine->effects.Clear();
}

void CParticleEngine::Destroy()
{
    if (g_ParticleEngine) {
        delete g_ParticleEngine;
        g_ParticleEngine = 0;
    }
}

void Stub_66f34(CParticleEngine *engine)
{
}

CParticleEffect *CParticleEngine::CreateParticleEffect(PVector3 at, s32 effect)
{
    CParticleEffect *created = new CParticleEffect(at, -1);
    created->InitParticleEffect(effect_properties[effect]);
    return created;
}

s32 CParticleEngine::AddParticleEffect(PVector3 at, s32 effect)
{
    next_id++;
    CParticleEffect *created = new CParticleEffect(at, next_id);
    created->InitParticleEffect(effect_properties[effect]);
    effects.Push(created);
    return next_id;
}

void CParticleEngine::InitParticleEngine(void *unused)
{
    system_properties = new CParticleSystemProperties[18];
    for (s32 i = 0; i < 18; i++)
        system_properties[i].LoadPSProperties(g_ParticleSystemNames[i]);
    effect_properties = new CParticleEffectProperties[10];
    for (s32 i = 0; i < 10; i++)
        effect_properties[i].LoadEffect(g_ParticleEffectNames[i]);
    PTextureManager *manager = CSceneManager::GetInstance()->textures;
    for (s32 i = 0; i < 12; i++)
        textures[i] = manager->AddTexture(g_ParticleTextures[i].name, g_ParticleTextures[i].format, 0);
}

s32 CParticleEngine::RenderPE(GLES *gl)
{
    s32 triangles = 0;
    for (s32 i = 0; i < effects.getLength(); i++)
        triangles += effects[i]->RenderPEf(gl);
    return triangles;
}

void CParticleEngine::UpdatePE(u32 ms)
{
    CKeyController_GetInstance();
    u32 step = ms < 80 ? ms : 80;
    for (s32 i = 0; i < effects.getLength(); i++) {
        if (effects[i]->UpdatePEf(step) == 1) {
            if (effects[i]) {
                delete effects[i];
                effects[i] = 0;
            }
            effects.RemoveAt(i);
            i--;
        }
    }
}

CParticleEngine::~CParticleEngine()
{
    for (s32 i = 0; i < effects.getLength(); i++) {
        if (effects[i]) {
            delete effects[i];
            effects[i] = 0;
        }
    }
    effects.Clear();
    if (system_properties)
        delete[] system_properties;
    system_properties = 0;
    if (effect_properties)
        delete[] effect_properties;
    effect_properties = 0;
    PTextureManager *manager = CSceneManager::GetInstance()->textures;
    for (s32 i = 0; i < 12; i++)
        manager->FreeTexture(textures[i]);
}

CParticleEngine::CParticleEngine()
    : system_properties(0), effect_properties(0), effects(16, 16), next_id(0)
{
    PMemSet(textures, 0, sizeof(textures));
}

void CParticleEngine_CreatePEInstance(void *unused)
{
    g_ParticleEngine = new CParticleEngine;
    g_ParticleEngine->InitParticleEngine(unused);
}
