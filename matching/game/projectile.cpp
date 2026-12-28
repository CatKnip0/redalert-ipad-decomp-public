#include "combat.h"
#include "zero.h"
#define TO(p) ((s32 *)RECORD(p))        // where it flies to: three numbers, not a vector

// the two timers seen from the entity itself; combat.h's TIMES makes the compiler keep their address
struct ProjectileView { u8 pad_0[276]; s32 elapsed_ms, homing_ms; };
#undef TIMES
#define TIMES(p) ((ProjectileView *)(p))
#define RECORD(p) ((ProjectileRecord *)(p)->waypoint)
#define TRAIL(p) (*(CParticleEffect **)&(p)->object_110)

bool Projectile_StepHitTest(CEntity *p, s32 speed, s32 dt_ms, bool with_height)
{
    Waypoint *to = p->waypoint;
    s32 left = Abs(p->position.x - to->x) + Abs(p->position.z - to->z);
    if (with_height)
        left += Abs(p->position.y - to->y);
    float step = dt_ms / 1000.0f * speed;
    if (left <= (s32)(step * 65536.0f))
        return false;
    p->SetPosition(p->position.x + p->direction.x * step, p->position.y + p->direction.y * step, p->position.z + p->direction.z * step);
    return true;
}

float Projectile_HomingWeight(CEntity *p, u32 ms)
{
    if (ms >= 2000)
        return 1.0f;
    float t = ms / 2000.0f;
    return t * t * t;
}

void CEntity_Bullet_Explode(CEntity *p)
{
    s32 warhead = GetBulletStat(RECORD(p)->bullet, BULLET_WARHEAD);
    CEntity *target = Level_GetEntity(RECORD(p)->target);
    if (target)
        target->TakeDamage(RECORD(p)->damage, warhead, RECORD(p)->attacker, 0);
    Event_bullet_explode(p);
    Level_DeleteEntity(p->slot);
}

static inline PVector3 Cross(const PVector3 &a, const PVector3 &b)
{
    PVector3 result;
    Vec3_CrossReturnOut(&result, &a, &b);
    return result;
}

static inline void TiltAlong(CEntity *p, PVector3 &dir, bool tilt)
{
    PVector3 axis, along, flat;
    ConstVector *to = (ConstVector *)&flat;                             // of another type: its address is taken here, before the call
    along.x = dir.x;
    along.y = dir.y;
    along.z = dir.z;
    along.Normalize();
    *to = (ConstVector &)along;
    flat.y = 0;
    flat.Normalize();
    fixed dot = PVector3_Dot(&flat, &along);
    axis = Cross(flat, along);
    axis.Normalize();
    if (!tilt)
        axis.x = 0x8000;
    CMeshKeyFrameAnimation *model = p->body;
    fixed degrees = IntToFix(FixToInt(PAcos(dot) * 360));
    CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(model, degrees, axis.x, axis.y, axis.z);
}

void Projectile_Update(CEntity *p, s32 ms)
{
    if (RECORD(p)->arrived) {
        if (RECORD(p)->bullet == 12 || RECORD(p)->bullet == 24)
            g_ParticleEngine->AddParticleEffect(p->position, 6);
        CEntity_Bullet_Explode(p);
        return;
    }

    bool with_height, tilt;
    switch (RECORD(p)->bullet) {
    case 20: case 21: case 22: case 23: case 26: case 27:
        with_height = true;
        tilt = true;
        break;
    case 12: case 24:
        with_height = true;
        tilt = false;
        break;
    default:
        with_height = false;
        tilt = true;
    }

    s32 guidance = GetBulletStat(RECORD(p)->bullet, BULLET_GUIDANCE);
    if (guidance == 1 || guidance == 2) {
        CEntity *attacker = Level_GetEntity(RECORD(p)->attacker);
        if (attacker && attacker->GetTarget() == RECORD(p)->target) {
            CEntity *target = Level_GetEntity(RECORD(p)->target);
            if (target) {
                TO(p)[0] = target->position.x;
                TO(p)[1] = target->position.y;
                TO(p)[2] = target->position.z;
            }
        }
    }

    s32 *record = TO(p);
    PVector3 want;
    want.x = record[0] - p->position.x;
    want.y = record[1] - p->position.y;
    want.z = record[2] - p->position.z;
    want.Normalize();
    TIMES(p)->elapsed_ms += ms;
    float w = Projectile_HomingWeight(p, TIMES(p)->elapsed_ms + TIMES(p)->homing_ms);
    PVector3 dir;
    dir.x = (1.0f - w) * p->direction.x + w * want.x;
    dir.y = (1.0f - w) * p->direction.y + w * want.y;
    dir.z = (1.0f - w) * p->direction.z + w * want.z;
    dir.Normalize();
    ((CUnit *)p)->TurnTowards3D(dir.x, 0, dir.z, false, 0, 0);
    p->direction = dir;

    PVector3 centre;
    TiltAlong(p, dir, tilt);

    u32 gained = GetBulletStat(RECORD(p)->bullet, BULLET_ACCEL) * TIMES(p)->elapsed_ms;
    gained /= 1000;
    s32 left = ms;
    while (left > 0) {
        s32 step = left < 15 ? left : 15;
        if (!Projectile_StepHitTest(p, RECORD(p)->speed + gained, step, with_height)) {
            RECORD(p)->arrived = 1;
            if (TRAIL(p))
                TRAIL(p)->SetEffectLastLoop(-1);
        }
        if (TRAIL(p)) {
            PAABB3_Center(CMeshKeyFrameAnimation_GetCollisionBox(p->body), &centre);
            TRAIL(p)->SetOriginPEf(p->position + centre);
            if (TRAIL(p)->UpdatePEf(step) == 1 && TRAIL(p)) {
                delete TRAIL(p);
                TRAIL(p) = 0;
            }
        }
        left -= step;
    }
}

void Projectile_Launch(CEntity *p, s32 bullet, s32 faction, s32 owner, PVector3 from, fixed to_x, fixed to_y, fixed to_z,
                       s32 target, s32 damage, s32 attacker)
{
    p->SetPosition(from);
    TO(p)[0] = to_x;
    TO(p)[1] = to_y;
    TO(p)[2] = to_z;
    RECORD(p)->bullet = bullet;
    RECORD(p)->owner = owner;
    RECORD(p)->damage = GetBulletStat(bullet, BULLET_DAMAGE);
    RECORD(p)->speed = GetBulletStat(bullet, BULLET_SPEED);
    RECORD(p)->splash = GetBulletStat(bullet, BULLET_SPLASH);
    RECORD(p)->target = target;
    RECORD(p)->first_target = target;
    RECORD(p)->attacker = attacker;
    RECORD(p)->first_attacker = attacker;
    RECORD(p)->arrived = 0;

    switch (bullet) {
    case 12:
        Instance_SetMesh(p->body, 329, -1, -1);
        p->SetFaction(faction);
        p->SetAllegiance(owner);
        CMeshKeyFrameAnimation_UpdateAnimTexData(p->body, ((CUnit *)p)->GetColorScheme(), 0);
        break;
    case 24:
        Instance_SetMesh(p->body, 328, -1, -1);
        p->SetFaction(faction);
        p->SetAllegiance(owner);
        CMeshKeyFrameAnimation_UpdateAnimTexData(p->body, ((CUnit *)p)->GetColorScheme(), 0);
        break;
    case 29:
        Instance_SetMesh(p->body, 435, -1, -1);
        break;
    case 30:
        Instance_SetMesh(p->body, 438, -1, -1);
        break;
    default:
        Instance_SetMesh(p->body, 24, -1, -1);
    }
    CSceneManager::GetInstance()->RegisterSceneNode(p);

    PVector3 dir;
    dir.x = to_x - p->position.x;
    dir.y = to_y - p->position.y;
    dir.z = to_z - p->position.z;
    dir.Normalize();
    fixed x = p->position.x, y = p->position.y, z = p->position.z;
    fixed arc = IntToFix(GetBulletStat(RECORD(p)->bullet, BULLET_ARC));
    if (arc == 0)
        arc = FIXED(1);
    s64 dy = to_y - y, dx = to_x - x, dz = to_z - z;
    fixed length = PFSqrt((dx * dx >> 16) + (dy * dy >> 16) + (dz * dz >> 16));
    TIMES(p)->homing_ms = FIXED(0.1) - FixDiv(length, arc);
    if (TIMES(p)->homing_ms < 0)
        TIMES(p)->homing_ms = 0;
    TIMES(p)->homing_ms = FixToInt(TIMES(p)->homing_ms * 2000);

    s32 yaw_min = GetBulletStat(RECORD(p)->bullet, BULLET_YAW_MIN);
    s32 yaw_max = GetBulletStat(RECORD(p)->bullet, BULLET_YAW_MAX);
    s32 pitch_min = GetBulletStat(RECORD(p)->bullet, BULLET_PITCH_MIN);
    s32 pitch_max = GetBulletStat(RECORD(p)->bullet, BULLET_PITCH_MAX);
    fixed yaw = Utils_Random(IntToFix(yaw_min), IntToFix(yaw_max));
    fixed pitch = Utils_Random(IntToFix(pitch_min), IntToFix(pitch_max));
    Utils_RotateDirection(&dir, yaw, pitch);
    ((CUnit *)p)->TurnTowards3D(dir.x, dir.y, dir.z, false, 0, 0);

    PVector3 centre;
    PAABB3_Center(CMeshKeyFrameAnimation_GetCollisionBox(p->body), &centre);
    if (TRAIL(p)) {
        delete TRAIL(p);
        TRAIL(p) = 0;
    }
    switch (GetBulletStat(RECORD(p)->bullet, BULLET_GUIDANCE)) {
    case 1:
        TRAIL(p) = g_ParticleEngine->CreateParticleEffect(p->position + centre, 4);
        break;
    case 2:
        TRAIL(p) = g_ParticleEngine->CreateParticleEffect(p->position + centre, 9);
        break;
    }
    TIMES(p)->elapsed_ms = 0;
}

// What weapons do damage to: units, buildings and the classes 0 and 11.
static inline bool InRange(s32 v, s32 low, s32 high) { return v >= low && v <= high; }

static inline __attribute__((always_inline)) bool CanBeDamaged(CEntity *e)
{
    return e->kind == 0 || (e->kind >= CLASS_UNIT && e->kind <= CLASS_BUILDING) || e->kind == 11;
}

// the warhead is read before the test
#define HIT(target, damage, warhead, from) { \
    s32 kind_of_damage = warhead; \
    if (CanBeDamaged(target)) \
        target->TakeDamage(damage, kind_of_damage, from->slot, 0); }

void CEntity::GetBeamStart(PVector3 *start)
{
    *start = position;
    switch (GetBulletId()) {
    case 11:
    case 31: {
        CMeshKeyFrameAnimation *model = turret;
        if (model->mesh->muzzles == 0) {
            start->y += 0x28000;
        } else {
            PVector3 muzzle = *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
            model->world_matrix.TransformPoint(&muzzle);
            model->matrix.TransformPoint(&muzzle);
            *start = *start + muzzle;
        }
        break;
    }
    case 23: {
        PVector3 offset(0, -0x8000, 0x2ab85);
        PMatrix3D matrix = body->matrix;
        PVector3 turned;
        PMatrix3D_RotatePoint(&matrix, &turned, &offset);
        start->x += turned.x;
        start->y += turned.y;
        start->z += turned.z;
        break;
    }
    case 25: {
        PVector3 offset(-0x9999, 0x13333, 0xe666);
        PMatrix3D matrix = body->matrix;
        PVector3 turned;
        PMatrix3D_RotatePoint(&matrix, &turned, &offset);
        start->x += turned.x;
        start->y += turned.y;
        start->z += turned.z;
        break;
    }
    }
}

CEntity *CEntity_FireBullet(CEntity *from, s32 owner, s32 bullet, s32 damage, s32 target, PVector3 at, bool use_at)
{
    CEntity *shot = 0;
    CEntity *victim = Level_GetEntity(target);
    if (damage < 0)
        damage = GetBulletStat(bullet, BULLET_DAMAGE);
    PVector3 start;
    if (use_at)
        start = at;
    else
        start = from->position;
    // no direct fire up or down to another layer
    if (victim && !from->IsAirUnit() && !victim->IsAirUnit() && from->layer != victim->layer &&
        Abs(from->position.y - victim->position.y) > 0x2ffff) {
        target = -1;
        victim = 0;
    }

    switch (bullet) {
    case 11:
    case 23:
    case 25:
        if (victim) {
            if (bullet == 11) {
                CMeshKeyFrameAnimation *model = from->turret;
                if (model->mesh->muzzles == 0) {
                    start.y += 0x28000;
                } else {
                    PVector3 muzzle = *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
                    model->world_matrix.TransformPoint(&muzzle);
                    model->matrix.TransformPoint(&muzzle);
                    start = start + muzzle;
                }
            } else if (bullet == 23) {
                PVector3 offset(0, -0x8000, 0x2ab85);
                PMatrix3D matrix = from->body->matrix;
                PVector3 turned;
                PMatrix3D_RotatePoint(&matrix, &turned, &offset);
                start.x += turned.x;
                start.y += turned.y;
                start.z += turned.z;
            } else if (bullet == 25 && !use_at) {
                PVector3 offset(-0x9999, 0x13333, 0xe666);
                PMatrix3D matrix = from->body->matrix;
                PVector3 turned;
                PMatrix3D_RotatePoint(&matrix, &turned, &offset);
                start.x += turned.x;
                start.y += turned.y;
                start.z += turned.z;
            }
            s32 warhead = GetBulletStat(bullet, BULLET_WARHEAD);
            Event_building_fire(from);
            if (from->faction != 2)
                cHUDData_AddTesla(g_SelectionManager, &start, target, 1, 0x4000, 0, 1, from->slot);
            else
                cHUDData_AddTesla(g_SelectionManager, &start, target, 11, 0x5999, 0, 1, from->slot);
            if (victim->GetAllegiance() != owner)
                HIT(victim, damage, warhead, from);
        }
        break;
    case 16:
        if (victim) {
            CMeshKeyFrameAnimation *model = from->body;
            if (model->mesh->muzzles == 0)
                start.y += 0x28000;
            else
                start = start + *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
            s32 warhead = GetBulletStat(bullet, BULLET_WARHEAD);
            Event_building_fire(from);
            cHUDData_AddTesla(g_SelectionManager, &start, target, 1, 0x4000, 0, 0, -1);
            if (victim->GetAllegiance() != owner)
                HIT(victim, damage, warhead, from);
        }
        break;
    case 4:
        if (victim) {
            if (!use_at)
                start.y += 0x28000;
            switch (from->faction) {
            case 0:
            case 1:
                cHUDData_AddTesla(g_SelectionManager, &start, target, 0, 0x10000, 0, 0, -1);
                break;
            case 2:
                cHUDData_AddTesla(g_SelectionManager, &start, target, 10, 0x4ccc, 0, 0, -1);
                break;
            }
            HIT(victim, damage, GetBulletStat(bullet, BULLET_WARHEAD), from);
        }
        break;
    case 3:
        if (victim) {
            s32 warhead = GetBulletStat(3, BULLET_WARHEAD);
            PVector3 top = from->position;
            top.y += 0x58000;
            cHUDData_AddTesla(g_SelectionManager, &top, victim->slot, 0, 0x10000, 0, 0, -1);
            Event_building_fire(from);
            HIT(victim, damage, warhead, from);
        }
        break;
    case 31:
        if (victim) {
            CMeshKeyFrameAnimation *model = from->turret;
            if (model->mesh->muzzles == 0) {
                start.y += 0x28000;
            } else {
                PVector3 muzzle = *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
                model->world_matrix.TransformPoint(&muzzle);
                model->matrix.TransformPoint(&muzzle);
                start = start + muzzle;
            }
            s32 warhead = GetBulletStat(bullet, BULLET_WARHEAD);
            Event_building_fire(from);
            cHUDData_AddTesla(g_SelectionManager, &start, target, 11, 0x5999, 0, 1, from->slot);
            if (victim->GetAllegiance() != owner)
                HIT(victim, damage, warhead, from);
        }
        break;
    case 0:
        if (victim) {
            if (!use_at)
                start.y += 0x18000;
            switch (from->GetFaction()) {
            case 0:
                cHUDData_AddTesla(g_SelectionManager, &start, target, 2, 0x4000, 0, 0, -1);
                break;
            case 1:
                cHUDData_AddTesla(g_SelectionManager, &start, target, 5, 0x8000, 0, 0, -1);
                break;
            case 2:
                cHUDData_AddTesla(g_SelectionManager, &start, target, 8, 0x4000, 0, 0, -1);
                break;
            }
            HIT(victim, damage, GetBulletStat(bullet, BULLET_WARHEAD), from);
        }
        break;
    case 26:
        if (victim) {
            PVector3 offset(-0xcccc, 0x30000, 0x9999);
            PMatrix3D matrix = from->extra->matrix;
            PVector3 turned;
            PMatrix3D_RotatePoint(&matrix, &turned, &offset);
            PVector3 barrel = from->position + turned;
            cHUDData_AddTesla(g_SelectionManager, &barrel, target, 2, 0x4000, 0, 0, -1);
            offset.x = 0x16666;
            offset.y = 0x30000;
            offset.z = 0x9999;
            PMatrix3D_RotatePoint(&matrix, &turned, &offset);
            barrel = from->position + turned;
            cHUDData_AddTesla(g_SelectionManager, &barrel, target, 2, 0x4000, 0, 0, -1);
            s32 warhead = GetBulletStat(26, BULLET_WARHEAD);
            Event_building_fire(from);
            HIT(victim, damage, warhead, from);
        }
        break;
    case 7:
        if (victim) {
            if (!use_at)
                start.y += 0x18000;
            cHUDData_AddTesla(g_SelectionManager, &start, target, 6, 0x8000, 0, 0, -1);
            HIT(victim, damage, GetBulletStat(7, BULLET_WARHEAD), from);
        }
        break;
    case 6:
        if (victim) {
            if (!use_at)
                start.y += 0x18000;
            cHUDData_AddTesla(g_SelectionManager, &start, target, 3, 0x8000, 0, 0, -1);
            HIT(victim, damage, GetBulletStat(6, BULLET_WARHEAD), from);
        }
        break;
    case 2:
    case 15:
        if (victim) {
            s32 warhead = GetBulletStat(bullet, BULLET_WARHEAD);
            Event_building_fire(from);
            HIT(victim, damage, warhead, from);
        }
        break;
    case 8:
    case 14:
    case 17:
        if (victim) {
            HIT(victim, damage, GetBulletStat(bullet, BULLET_WARHEAD), from);
        }
        break;
    case 18: {
        s32 warhead = GetBulletStat(18, BULLET_WARHEAD);
        s32 splash_damage = GetBulletStat(18, BULLET_DAMAGE);
        SplashDamage(at, GetBulletStat(18, BULLET_SPLASH), splash_damage, warhead, from->slot, 18);
        break;
    }
    case 28:
        if (victim) {
            if (!use_at)
                start.y += 0x18000;
            cHUDData_AddTesla(g_SelectionManager, &start, target, 7, 0x8000, 0, 0, -1);
            if (victim->kind == CLASS_UNIT) {
                AttachMeshToTarget(g_SelectionManager, target, from->slot, 433);
                AttachMeshToTarget(g_SelectionManager, target, from->slot, 434);
            }
            HIT(victim, damage, GetBulletStat(28, BULLET_WARHEAD), from);
        }
        break;
    case 27:
        Event_building_fire(from);
    case 20:
        if (from->faction == 2) {
            CMeshKeyFrameAnimation *model = from->body;
            if (model->mesh->muzzles) {
                PVector3 muzzle = *CMeshKeyFrame_GetHooksForFrame(model->mesh, model->frame)[0][0];
                model->world_matrix.TransformPoint(&muzzle);
                model->matrix.TransformPoint(&muzzle);
                start = start + muzzle;
            }
            cHUDData_AddTesla(g_SelectionManager, &start, target, 8, 0x4000, 0, 0, -1);
            // no test for a missing target here
            HIT(victim, damage, GetBulletStat(bullet, BULLET_WARHEAD), from);
            break;
        }
    default:
        if (victim) {
            CEntity *p = Level_SpawnEntity(103, true);
            shot = p;
            if (p)
                Projectile_Launch(p, bullet, from->faction, owner, at, victim->position.x, victim->position.y,
                                  victim->position.z, target, damage, from->slot);
        }
        break;
    }
    return shot;
}

PVector3 *Vec3_CrossReturnOut(PVector3 *result, const PVector3 *a, const PVector3 *b)
{
    PVector3_Cross(result, a, b);
    return result;
}

void PAABB3_Center(const PAABB3 *box, PVector3 *centre)
{
    fixed x = (box->min.x + box->max.x) / 2, y = (box->min.y + box->max.y) / 2, z = (box->min.z + box->max.z) / 2;
    centre->x = x;
    centre->y = y;
    centre->z = z;
}

PVector3 ***CMeshKeyFrame_GetHooksForFrame(CMesh *mesh, u16 frame)
{
    PVector3 ***frames = *(PVector3 ****)((u8 *)mesh + 0x38);
    if (!frames)
        return 0;
    u16 count = *(u16 *)((u8 *)mesh + 0x2c);
    return frame < count ? (PVector3 ***)frames[frame] : (PVector3 ***)frames[count - 1];
}

void cHUDData_AddSelection(CSelectionManager *manager, CEntity *entity)
{
    SelectionList *list = (SelectionList *)manager;
    list->selected[list->selected_count++] = entity;
    list->mask |= entity->GetCommands();
    list->mask &= ~1;
    if (list->selected_count > 1)
        list->mask &= ~2;
}
