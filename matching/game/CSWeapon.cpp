#include "combat.h"

void CSWeapon::Load2(CStream *stream)
{
}

void CSWeapon::LoadFromFile(CStream *stream)
{
    CEntity::LoadFromFile(stream);
    s32 size = 0;
    u8 data[4096];
    u8 *at = data;
    stream->Read(&size, sizeof size);
    stream->Read(data, size);
    PMemCopy(&elapsed_ms, at, sizeof elapsed_ms); at += sizeof elapsed_ms;
    PMemCopy(&pulses, at, sizeof pulses); at += sizeof pulses;
    PMemCopy(&weapon, at, sizeof weapon);
}

u16 CSWeapon::SaveToFile(CStream *stream, u16 crc)
{
    u8 data[4096];
    void *at = data;
    u16 sum = CEntity::SaveToFile(stream, crc);
    at = PMemCopy(at, &elapsed_ms, sizeof elapsed_ms);
    at = PMemCopy(at, &pulses, sizeof pulses);
    at = PMemCopy(at, &weapon, sizeof weapon);
    s32 size = (u8 *)at - data;
    s32 written = size;
    stream->Write(&written, sizeof written);
    sum = Crc16_Update(&written, sizeof written, sum);
    stream->Write(data, size);
    return Crc16_Update(data, size, sum);
}

s32 CSWeapon::Render(GLES *gl)
{
    s32 drawn = 0;
    if (effect)
        drawn = effect->RenderPEf(gl);
    if (model) {
        gl->glPushMatrix();
        gl->glTranslatex(position.x, position.y, position.z);
        drawn += CMeshKeyFrameAnimation_Render(model, gl);
        if (second_model)
            drawn += CMeshKeyFrameAnimation_Render(second_model, gl);
        gl->glPopMatrix();
    }
    return drawn;
}

void CSWeapon::Init2(bool a)
{
    CSceneManager::GetInstance()->RegisterSceneNode(this);
    elapsed_ms = 0;
    pulses = 0;
}

CSWeapon::~CSWeapon()
{
    if (effect) {
        delete effect;
        effect = 0;
    }
    if (model) {
        delete model;
        model = 0;
    }
    if (second_model) {
        delete second_model;
        second_model = 0;
    }
}

// What the storms and blasts hit: units, garrisons, and buildings other than the types 8, 15 and 16.
static inline __attribute__((always_inline)) bool IsBlastTarget(CEntity *e)
{
    if (e->kind != CLASS_UNIT && e->kind != CLASS_BUILDING && e->kind != 11)
        return false;
    if (e->kind == CLASS_BUILDING && (e->GetSubType() == 8 || e->GetSubType() == 15 || e->GetSubType() == 16))
        return false;
    return true;
}

void CSWeapon::Update(s32 ms)
{
    CEntity::Update(ms);
    elapsed_ms += ms;
    CEntity *hit[1540];

    switch (weapon) {
    case 0:
        if (!effect) {
            position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
            effect = g_ParticleEngine->CreateParticleEffect(position, 7);
        }
        if (elapsed_ms > 500 && elapsed_ms / GetSuperWeaponStat(weapon, SW_PULSE_INTERVAL) > pulses) {
            pulses++;
            s32 count = 0;
            // the blast grows by one unit a pulse
            s32 max = GetSuperWeaponStat(weapon, SW_RADIUS);
            float radius = pulses + 5;
            if (radius > max)
                radius = max;
            for (s32 i = 0; i < 1540; i++) {
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = Level_GetEntity(i);
                    if (!IsBlastTarget(e))
                        continue;
                    if (e->GetLife() > 0 && DISTANCE_SQ(position, e->position) <
                                                    (s32)(radius * radius * 65536.0f))
                        hit[count++] = e;
                }
            }
            s32 damage = GetSuperWeaponStat(weapon, SW_DAMAGE);
            if (count > 0)
                for (s32 i = 0; i < count; i++)
                    hit[i]->TakeDamage(damage, 3, -1, 0);
            if (radius >= max)
                effect->SetEffectLastLoop(-1);
        }
        break;

    case 1:
        if (!effect) {
            position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0) + 0x78000;
            effect = g_ParticleEngine->CreateParticleEffect(position, 5);
        }
        if (elapsed_ms > 21000) {
            effect->SetEffectLastLoop(-1);
        } else if ((elapsed_ms - 3000) / 1500 > pulses) {
            pulses++;
            if (pulses > GetSuperWeaponStat(weapon, SW_PULSE_COUNT)) {
                pulses = 99999;
                break;
            }
            s32 count = 0;
            s32 radius = GetSuperWeaponStat(weapon, SW_RADIUS);
            s32 damage = GetSuperWeaponStat(weapon, SW_DAMAGE);
            for (s32 i = 0; i < 1540; i++) {
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = Level_GetEntity(i);
                    if (!IsBlastTarget(e))
                        continue;
                    if (e->GetLife() > 0 && DISTANCE_SQ(position, e->position) < radius * radius * 65536) {
                        hit[count++] = e;
                        if (count == 10)
                            break;
                    }
                }
            }
            // lightning strikes on some of the first ten found; this weapon reads the last column as strikes a pulse
            if (count > 0) {
                for (s32 n = 0; n < GetSuperWeaponStat(weapon, SW_PULSE_INTERVAL); n++) {
                    CEntity *e = hit[Utils_Random(count - 1)];
                    PVector3 from;
                    PVector3 to = e->position;
                    from.x = position.x + FixMul(to.x - position.x, (fixed)(Utils_Random(0, 10) * 0.1f * 65536.0f));
                    from.y = position.y;
                    from.z = position.z + FixMul(to.z - position.z, (fixed)(Utils_Random(0, 10) * 0.1f * 65536.0f));
                    cHUDData_AddTesla(g_SelectionManager, &from, e->slot, 4, 0xd999, 0, 0, -1);
                    e->TakeDamage(damage, 3, -1, 0);
                }
            }
        }
        break;

    case 2:
        if (!model) {
            position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
            model = new CMeshKeyFrameAnimation;
            second_model = new CMeshKeyFrameAnimation;
            Instance_SetMesh(model, 436, -1, -1);
            Instance_SetMesh(second_model, 437, -1, -1);
        }
        if (elapsed_ms > 500 && elapsed_ms / GetSuperWeaponStat(weapon, SW_PULSE_INTERVAL) > pulses) {
            pulses++;
            s32 count = 0;
            s32 max = GetSuperWeaponStat(weapon, SW_RADIUS);
            float radius = pulses + 5;
            if (radius > max)
                radius = max;
            for (s32 i = 0; i < 1540; i++) {
                if (g_EntitySlotInUse[i] == 1) {
                    CEntity *e = Level_GetEntity(i);
                    if (!IsBlastTarget(e))
                        continue;
                    if (e->GetLife() > 0 && DISTANCE_SQ(position, e->position) <
                                                    (s32)(radius * radius * 65536.0f))
                        hit[count++] = e;
                }
            }
            s32 damage = GetSuperWeaponStat(weapon, SW_DAMAGE);
            if (count > 0)
                for (s32 i = 0; i < count; i++)
                    hit[i]->TakeDamage(damage, 3, -1, 0);
            if (effect && radius >= max)
                effect->SetEffectLastLoop(-1);
        }
        break;

    case 3:
        if (!model) {
            position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
            model = new CMeshKeyFrameAnimation;
            Instance_SetMesh(model, 432, -1, -1);
        }
        if (elapsed_ms > 500 && elapsed_ms / GetSuperWeaponStat(weapon, SW_PULSE_INTERVAL) > pulses) {
            pulses++;
            s32 count = 0;
            s32 max = GetSuperWeaponStat(weapon, SW_RADIUS);
            float radius = pulses + 5;
            if (radius > max) {
                radius = max;
            } else {
                for (s32 i = 0; i < 1540; i++) {
                    if (g_EntitySlotInUse[i] != 1)
                        continue;
                    CEntity *e = Level_GetEntity(i);
                    // only the other side's units, of these types
                    if (e->owner == owner || e->kind != CLASS_UNIT)
                        continue;
                    switch (e->type) {
                    case 0: case 2: case 4: case 5: case 6: case 7: case 9: case 10: case 12: case 18: case 24:
                    case 25: case 27: case 28: case 29: case 30: case 31: case 32:
                        if (e->GetLife() > 0 && DISTANCE_SQ(position, e->position) <
                                                    (s32)(radius * radius * 65536.0f))
                            hit[count++] = e;
                    }
                }
                s32 damage = GetSuperWeaponStat(weapon, SW_DAMAGE);
                if (count > 0)
                    for (s32 i = 0; i < count; i++)
                        hit[i]->TakeDamage(damage, 3, -1, 0);
            }
            if (effect && radius >= max)
                effect->SetEffectLastLoop(-1);
        }
        break;
    }

    if (effect && effect->UpdatePEf(ms) == 1) {
        if (effect) {
            delete effect;
            effect = 0;
        }
        if (model) {
            delete model;
            model = 0;
        }
        if (second_model) {
            delete second_model;
            second_model = 0;
        }
        Level_DeleteEntity(slot);
    }
    if (model) {
        CMeshKeyFrameAnimation_Update(model, ms);
        if (second_model)
            CMeshKeyFrameAnimation_Update(second_model, ms);
        if (model->EndedAnimation()) {
            if (model) {
                delete model;
                model = 0;
            }
            if (second_model) {
                delete second_model;
                second_model = 0;
            }
            if (effect) {
                delete effect;
                effect = 0;
            }
            Level_DeleteEntity(slot);
        }
    }
}
