// CEntity, the base of everything on the map. Functions in the order of the original addresses; the short virtual
// methods are in the class (entity.h).
#define ENTITY_WITH_PARTS
#include "audio.h"
#include "entities.h"

class GLES {
public:
    void glDepthMask(bool on);
    void glPushMatrix();
    void glPopMatrix();
    void glTranslatex(fixed x, fixed y, fixed z);
};
struct ScaleMatrix : PMatrix3D {
    void SetupScale(fixed x, fixed y, fixed z);
    void MultiplyGL(GLES *gl);
};
extern "C" void *memcpy(void *to, const void *from, u32 size);
s32 CEntity_Bullet_Render(CEntity *entity, GLES *gl);
void CEntity_UpdateTurretPitch(CEntity *entity);
void Projectile_Update(CEntity *entity, s32 ms);
void cHUDData_AddSelection(CSelectionManager *selection, CEntity *entity);
void CCamera_GetScreenCoordinatesOfWorldPoint(CCamera *camera, const PVector3 *at, void *screen);
PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &map);
void Terrain_UnmarkBuildingFootprint(Terrain *terrain, CEntity *entity);
void Terrain_MarkBuildingFootprint(Terrain *terrain, CEntity *entity);
void CTerrainEOS_ClearFOW(Terrain *terrain, fixed x, fixed z, fixed radius);
void CTerrainEOS_SetFOW(Terrain *terrain, fixed x, fixed z, fixed radius);
void UtilEntity_CheckTriggers(CUnit *unit, fixed x, fixed y, fixed z);

s32 CEntity::GetLife()
{
    switch (kind) {
    case CLASS_UNIT:
        return ((CUnit *)this)->hp;
    case CLASS_BUILDING:
        return ((CBuilding *)this)->hp;
    case 11:
        return ((CGarrison *)this)->GetHp();
    case 13:
        return ((s32 *)waypoint)[3];
    default:
        return 1;
    }
}

s32 CEntity::GetInitialLife()
{
    switch (kind) {
    case CLASS_UNIT:
        return ((CUnit *)this)->max_hp;
    case CLASS_BUILDING:
        return ((CBuilding *)this)->max_hp;
    case 11:
        return ((CGarrison *)this)->GetMaxTargetHp();
    case 13:
        return ((s32 *)waypoint)[2];
    default:
        return 1;
    }
}

static inline u8 *Put(u8 *to, const void *from, u32 size) { return (u8 *)PMemCopy(to, from, size); }

u16 CEntity::SaveToFile(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *at = buffer;
    at = Put(at, &owner, 4);
    at = Put(at, &kind, 1);
    at = Put(at, pad_14, 8);
    at = Put(at, &id, 4);
    switch (kind) {
    case 103:
        at = Put(at, waypoint, 0x58);
        break;
    case 13:
        at = Put(at, waypoint, 0x14);
        break;
    case CLASS_UNIT:
        at = Put(at, waypoint, sizeof(Waypoint));
        break;
    }
    at = Put(at, &flags, 4);
    at = Put(at, &status, 4);
    at = Put(at, &pad_2c, 4);
    at = Put(at, &octant, 1);
    at = Put(at, &status_timer, 8);
    at = Put(at, &slot, 2);
    at = Put(at, &drawn, 1);
    at = Put(at, &faction, 4);
    at = Put(at, &move_start, 12);
    at = Put(at, &direction, 12);
    at = Put(at, &cells.x0, 4);
    at = Put(at, &cells.x1, 4);
    at = Put(at, &cells.z0, 4);
    at = Put(at, &cells.z1, 4);
    at = Put(at, &position, 12);
    at = Put(at, &layer, 4);
    at = Put(at, &forward, 12);
    at = Put(at, &aim_flat, 0x24);
    at = Put(at, &body_angle, 4);
    at = Put(at, &prop_angle, 4);
    at = Put(at, &body_yaw, 12);
    at = Put(at, &turret_yaw, 12);
    at = Put(at, &barrel_yaw, 12);
    at = Put(at, &turret_angle, 4);
    at = Put(at, pad_100, 4);
    at = Put(at, &body_turn_updates, 4);
    at = Put(at, &turret_turn_updates, 4);
    at = Put(at, &stun_ms, 4);
    at = Put(at, &v114, 4);
    at = Put(at, &v118, 4);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

void CEntity::Destructor()
{
    CSceneManager::GetInstance()->RemoveSceneNode(this);
    flags = 0;
}

void CEntity::Release()
{
    kind = -1;
    id = 0;
    flags = 0;
    status_timer = 0;
    delete[] (u8 *)waypoint;
    waypoint = 0;
    pad_2c = 0;
    octant = 0;
}

void CEntity::EntityConstructor(s32 to)
{
    if (kind != to) {
        Release();
        switch (to) {
        case 103:
            waypoint = (Waypoint *)new u8[0x58];
            break;
        case 13:
            waypoint = (Waypoint *)new u8[0x14];
            ((s32 *)waypoint)[4] = 0;
            break;
        }
    }
    kind = to;
    status = -1;
    flags = 0;
    pitch_angle = 0;
    body_angle = 0;
    turret_angle = 0;
    body_yaw = body_yaw_start = body_yaw_target = 0;
    turret_yaw = turret_yaw_start = turret_yaw_target = 0;
    barrel_yaw = barrel_yaw_start = barrel_yaw_target = 0;
    direction = forward;
    ResetMatrices(body);
}

s32 CEntity::Render(GLES *gl)
{
    s32 count = 0;
    if (!drawn)
        return count;
    gl->glDepthMask(true);
    s32 effects = 0;
    if (kind == 103)
        effects = CEntity_Bullet_Render(this, gl);
    gl->glPushMatrix();
    gl->glTranslatex(position.x, position.y, position.z);
    if (scale != FIXED(1)) {
        ScaleMatrix matrix;
        matrix.SetupScale(scale, scale, scale);
        matrix.MultiplyGL(gl);
    }
    count = CMeshKeyFrameAnimation_Render(body, gl) + effects;
    if (turret)
        count += CMeshKeyFrameAnimation_Render(turret, gl);
    if (extra) {
        PVector3 offset = ZERO;
        if (GetFaction() == 0) {
            offset.y += turret->mesh->muzzle_y;
        } else {
            const PAABB3 *box = CMeshKeyFrameAnimation_GetCollisionBox(body);
            offset.y = offset.y + box->max.y - FIXED(0.5) - box->min.y;
        }
        gl->glPushMatrix();
        gl->glTranslatex(offset.x, offset.y, offset.z);
        count += CMeshKeyFrameAnimation_Render(extra, gl);
        gl->glPopMatrix();
    }
    gl->glPopMatrix();
    return count;
}

void CEntity::CalcScreenPos()
{
    CCamera_GetScreenCoordinatesOfWorldPoint(CSceneManager::GetInstance()->camera, &position, pad_14);
}

CEntity::~CEntity()
{
    if (body) {
        delete body;
        body = 0;
    }
    if (turret) {
        delete turret;
        turret = 0;
    }
    if (extra) {
        delete extra;
        extra = 0;
    }
    delete[] (u8 *)waypoint;
    waypoint = 0;
    if (object_110) {
        delete (CMeshKeyFrameAnimation *)object_110;
        object_110 = 0;
    }
}

bool CEntity::SeenInFOW()
{
    if (!(flags & 0x1000) && g_SelectionManager->fog)
        return !(flags & FLAG_FOGGED);
    return true;
}

void CEntity::Load(CStream *stream)
{
    s16 value = 0;
    s32 word = 0;
    Get(stream, &value, 2);
    id = value;
    Get(stream, &value, 2);
    position.x = IntToFix(value);
    Get(stream, &value, 2);
    position.z = IntToFix(value);
    PVector3 at = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, position);
    SetPosition(at);
    {
        switch (kind) {
        case 0: case 2: case 8: case 9: case 10: case 11:
            Get(stream, &word, 4);
            prop_angle = word;
            if (kind == 0 || kind == 2) {
                Get(stream, &word, 4);
                if (word != 0)
                    scale = FixDiv(FIXED(1), word);
            }
            break;
        case CLASS_UNIT:
            Get(stream, &word, 4);
            prop_angle = word;
            break;
        case CLASS_BUILDING:
            break;
        default:
            return;
        }
        Load2(stream);
    }
}

void CEntity::ScriptSetPosition(s32 x, s32 y, s32 z, bool on_ground)
{
    fixed old_x = position.x, old_y = position.y, old_z = position.z;
    PVector3 map(IntToFix(x), IntToFix(y), IntToFix(z));
    PVector3 to = CTerrainSceneNode_ConvertPosition(CSceneManager::GetInstance()->world, map);
    if (on_ground)
        to.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &to, 1);
    if (kind == CLASS_BUILDING)
        ((CBuilding *)this)->SetPositionAll(to);
    else
        SetPosition(to);
    if (kind == CLASS_UNIT) {
        ((CUnit *)this)->SetLeash(position.x, position.z, layer);
        UtilEntity_CheckTriggers((CUnit *)this, old_x, old_y, old_z);
    }
}

void CEntity_EraseCollision(CEntity *entity)
{
    Terrain_UnmarkBuildingFootprint(CSceneManager::GetInstance()->world->terrain, entity);
}

void CEntity_ApplyCollision(CEntity *entity)
{
    Terrain_MarkBuildingFootprint(CSceneManager::GetInstance()->world->terrain, entity);
}

void CEntity::CheckFOW()
{
    if (GetAllegiance() == 0)
        return;
    CTerrainEOS *terrain = (CTerrainEOS *)CSceneManager::GetInstance()->world->terrain;
    if (terrain->IsInFOW(position.x, position.z))
        flags |= FLAG_FOGGED;
    else
        flags &= ~FLAG_FOGGED;
}

void CEntity::ClearFOW(fixed x, fixed z)
{
    fixed radius = GetFOWRange();
    if (radius >= FIXED(1))
        CTerrainEOS_ClearFOW(CSceneManager::GetInstance()->world->terrain, x, z, radius);
}

void CEntity::SetFOW(fixed x, fixed z)
{
    fixed radius = GetFOWRange();
    if (x < FIXED(-100) || radius < FIXED(1))
        return;
    if (z < FIXED(-100))
        return;
    CTerrainEOS_SetFOW(CSceneManager::GetInstance()->world->terrain, x, z, radius);
}

void CEntity::CalcScreenPos2(fixed height)
{
    CCamera *camera = CSceneManager::GetInstance()->camera;
    PVector3 at = position;
    at.y += height;
    CCamera_GetScreenCoordinatesOfWorldPoint(camera, &at, pad_14);
}

CEntity::CEntity(s32 chunk, s32 at_slot)
    : owner(3), slot(at_slot), faction(0), layer(0), terrain_chunk((void *)chunk), stun_ms(0), object_110(0), v114(0), v118(0)
{
    pad_2c = 0;
    status_timer = 0;
    position = ZERO;
    direction = ZERO;
    direction.z = FIXED(1);
    forward = direction;
    aim_axis = direction;
    aim_direction = aim_axis;
    aim_flat = aim_direction;
    id = 0;
    flags = 0;
    kind = 0;
    scale = FIXED(1);
    octant = 0;
    waypoint = 0;
    body_angle = 0;
    prop_angle = 0;
    body_yaw = body_yaw_start = body_yaw_target = 0;
    turret_yaw = turret_yaw_start = turret_yaw_target = 0;
    barrel_yaw = barrel_yaw_start = barrel_yaw_target = 0;
    body = new CMeshKeyFrameAnimation;
    turret = 0;
    extra = 0;
    turret_angle = 0;
    pitch_angle = 0;
    body_turn_updates = 1;
    drawn = true;
    hit = 0;
}

static inline bool IsInFOW(const CEntity *entity) { return (entity->flags & FLAG_FOGGED) != 0; }

bool CEntity::RayHit(const PVector3 &from, const PVector3 &towards, s32 a, u32 mask, PickHit *hit)
{
    if (!(mask & 2))
        return false;
    if (flags & FLAG_INSIDE_CONTAINER)
        return false;
    if (mask & 1 && IsInFOW(this) && g_SelectionManager->fog)
        return false;
    PVector3 at;
    PVector3 local = from - position;
    PAABB3 box;
    if (mask & 0x10) {
        const PAABB3 *bounds = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
        if (!bounds)
            return false;
        box = *bounds;
        fixed x = box.max.x - box.min.x <= FIXED(1) ? FIXED(1) : 0;
        fixed y = box.max.y - box.min.y <= FIXED(1) ? FIXED(1) : 0;
        fixed z = box.max.z - box.min.z <= FIXED(1) ? FIXED(1) : 0;
        box.min.x -= x;
        box.min.y -= y;
        box.min.z -= z;
        box.max.x += x;
        box.max.y += y;
        box.max.z += z;
        if (!RayAABB(local, towards + local, box, &at))
            return false;
    } else {
        const PAABB3 *bounds = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
        if (!bounds)
            return false;
        box = *bounds;
        if (!RayAABB(local, towards + local, box, &at))
            return false;
    }
    hit->at = at + position;
    hit->layer = layer;
    hit->distance = (at - local).LengthSafe();
    hit->entity = this;
    hit->hit = 1;
    return true;
}

void CEntity::LoadFromFile(CStream *stream)
{
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    stream->Read(at, size);
    PMemCopy(&owner, at, 4); at += 4;
    PMemCopy(&kind, at, 1); at += 1;
    PMemCopy(pad_14, at, 8); at += 8;
    PMemCopy(&id, at, 4); at += 4;
    switch (kind) {
    case 103:
        waypoint = (Waypoint *)new u8[0x58];
        PMemCopy(waypoint, at, 0x58); at += 0x58;
        break;
    case 13:
        waypoint = (Waypoint *)new u8[0x14];
        PMemCopy(waypoint, at, 0x14); at += 0x14;
        break;
    case CLASS_UNIT:
        PMemCopy(waypoint, at, sizeof(Waypoint)); at += sizeof(Waypoint);
        break;
    }
    PMemCopy(&flags, at, 4); at += 4;
    PMemCopy(&status, at, 4); at += 4;
    PMemCopy(&pad_2c, at, 4); at += 4;
    PMemCopy(&octant, at, 1); at += 1;
    PMemCopy(&status_timer, at, 8); at += 8;
    PMemCopy(&slot, at, 2); at += 2;
    PMemCopy(&drawn, at, 1); at += 1;
    PMemCopy(&faction, at, 4); at += 4;
    PMemCopy(&move_start, at, 12); at += 12;
    PMemCopy(&direction, at, 12); at += 12;
    PMemCopy(&cells.x0, at, 4); at += 4;
    PMemCopy(&cells.x1, at, 4); at += 4;
    PMemCopy(&cells.z0, at, 4); at += 4;
    PMemCopy(&cells.z1, at, 4); at += 4;
    PMemCopy(&position, at, 12); at += 12;
    PMemCopy(&layer, at, 4); at += 4;
    PMemCopy(&forward, at, 12); at += 12;
    PMemCopy(&aim_flat, at, 0x24); at += 0x24;
    PMemCopy(&body_angle, at, 4); at += 4;
    PMemCopy(&prop_angle, at, 4); at += 4;
    PMemCopy(&body_yaw, at, 12); at += 12;
    PMemCopy(&turret_yaw, at, 12); at += 12;
    PMemCopy(&barrel_yaw, at, 12); at += 12;
    PMemCopy(&turret_angle, at, 4); at += 4;
    PMemCopy(pad_100, at, 4); at += 4;
    PMemCopy(&body_turn_updates, at, 4); at += 4;
    PMemCopy(&turret_turn_updates, at, 4); at += 4;
    PMemCopy(&stun_ms, at, 4); at += 4;
    PMemCopy(&v114, at, 4); at += 4;
    PMemCopy(&v118, at, 4);
    if (kind == CLASS_UNIT)
        ((CUnit *)this)->TurnTowards3D(direction.x, direction.y, direction.z, 0, 0, 0);
}

void CEntity::Update(s32 ms)
{
    if (IsSelected() && !(flags & FLAG_HIDDEN))
        cHUDData_AddSelection(g_SelectionManager, this);
    if (kind == 103)
        Projectile_Update(this, ms);
    if (g_RedAlert3->online == 1)
        ((CUnit *)this)->UpdateOrientationM();
    else
        ((CUnit *)this)->UpdateOrientation();
    CMeshKeyFrameAnimation_Update(body, ms);
    if (turret) {
        if (g_RedAlert3->online == 1)
            ((CUnit *)this)->UpdateTurretOrientationM();
        else
            ((CUnit *)this)->UpdateTurretOrientation();
        CMeshKeyFrameAnimation_Update(turret, ms);
    }
    if (extra && turret_yaw == turret_yaw_target) {
        CEntity_UpdateTurretPitch(this);
        CMeshKeyFrameAnimation_Update(extra, ms);
    }
}
