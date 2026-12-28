// An effect's definition: a count and that many emitter numbers.
#include "particles.h"
#include "pfile.h"

void CParticleEffectProperties::Cleanup()
{
    if (systems)
        delete[] systems;
    systems = 0;
}

void CParticleEffectProperties::LoadEffect(const char *name)
{
    PFile *file = new PFile(name, 1);
    if (file) {
        if (!file->IsOpen()) {
            delete file;
            return;
        }
        Cleanup();
        file->Read(&count, 4);
        systems = new s32[count];
        PMemSet(systems, 0, count * 4);
        file->Read(systems, count * 4);
        file->Close();
        delete file;
    }
}

CParticleEffectProperties::~CParticleEffectProperties()
{
    Cleanup();
}

CParticleEffectProperties::CParticleEffectProperties(const CParticleEffectProperties &other)
{
    count = other.count;
    systems = new s32[count];
    PMemCopy(systems, other.systems, count * 4);
}

CParticleEffectProperties::CParticleEffectProperties()
    : count(0), systems(0)
{
}
