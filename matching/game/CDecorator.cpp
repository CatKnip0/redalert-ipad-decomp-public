// The decorators: scenery and barrels (CDecorator), garrisons and outposts (CGarrison), bridges (CBridge), bridge huts
// (CControlBridge) and animated scenery (CAnimDecorator). The original was one file: their functions are interleaved and
// call each other with plain branches. In the order of the original addresses.
#include "entities.h"

class GLES {
public:
    void glEnable(u32 what);
    void glDisable(u32 what);
    void glEnableClientState(u32 what);
    void glDisableClientState(u32 what);
    void glAlphaFuncx(u32 func, fixed ref);
    void glTexCoordPointer(s32 size, u32 type, s32 stride, const void *at);
    void glVertexPointer(s32 size, u32 type, s32 stride, const void *at);
    void glDrawArrays(u32 mode, s32 first, s32 count);
    void glPushMatrix();
    void glPopMatrix();
    void glTranslatex(fixed x, fixed y, fixed z);
};
class PTextureManager { public: void SetTexture(s32 texture); };
class CTextureManager {
public:
    virtual void v00(); virtual void v04();
    virtual s32 GetTexture(const char *name, s32 flags, s32 a);                     // vt+0x08
};
extern const char *g_DecalTextureNames[];
extern s32 g_SmeTeamTextureTableB[][4];
void Event_play_reseted_sound(s32 a, s32 b, s32 c, CEntity *entity);
CEntity *CEntity_FireBullet(CDecorator *from, s32 owner, s32 bullet, s32 damage, s32 target, PVector3 at, s32 barrel);
void *NetPacker_EncapsulatePacketTakeDamage(s32 slot, s32 damage, s32 bullet, s32 attacker);
void *NetPacker_EncapsulatePacketGarrisonBuildingEvacuate(s32 slot);
void CUnit_ReceiveExperience(CUnit *unit, s32 victim_hp, s32 damage, s32 victim_faction, s32 victim_kind, s32 victim_type, s32 victim_rank);
void Level_DecEntityNo(s32 kind, s32 type, s32 owner, s8 group);
void Terrain_MarkBridge(Terrain *terrain, CBridge *bridge);
void Terrain_UnmarkBridge(Terrain *terrain, CBridge *bridge);
void CTerrainEOS_ColorateCollisionMap(Terrain *terrain, u8 *mask, const PVector3 *corners, s32 a, s32 b);
void StartScript(s32 script, s32 a, s32 b, s32 c, s32 d);
CEntity *Level_GetEntityById(s32 kind, s32 id);
void Voice_BridgeRepaired();

// The list of what a tap can hit, filled again every frame.
static inline void AddPickable(CSelectionManager *selection, CEntity *entity)
{
    if (selection->fog && entity->flags & (FLAG_HIDDEN | FLAG_FOGGED | FLAG_INSIDE_CONTAINER))
        return;
    selection->pickable[selection->pickable_count].entity = entity;
    selection->pickable_count++;
}

s32 CDecorator::GetColorScheme()
{
    s32 colour = g_TeamColourTable[g_PlayerFaction][g_AiFaction][owner];
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        s32 side = 1;
        if (owner != 0)
            side = owner == 1 ? 0 : 2;
        colour = g_TeamColourTable[g_AiFaction][g_PlayerFaction][side];
    }
    return g_SmeTeamTextureTableB[faction][colour];
}

void CGarrison::ReCount()
{
    occupant_count = 0;
    for (s32 i = 0; i < 5; i++)
        if (occupants[i] != -1)
            occupant_count++;
}

void CGarrison::GarrisonBld_RemoveUnitByLevelId(s32 unit_slot)
{
    for (s32 i = 0; i < 5; i++)
        if (occupants[i] == unit_slot) {
            GarrisonBld_RemoveUnitByGarrsionId(i);
            return;
        }
}

void CDecorator::LoadFromFile(CStream *stream)
{
    CEntity::LoadFromFile(stream);
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    Get(stream, at, size);
    PMemCopy(&mesh, at, 2); at += 2;
    PMemCopy(&fuse_ms, at, 4);
}

void CGarrison::LoadFromFile(CStream *stream)
{
    CDecorator::LoadFromFile(stream);
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    Get(stream, at, size);
    PMemCopy(&capacity, at, 2); at += 2;
    PMemCopy(&selected, at, 1); at += 1;
    PMemCopy(&keep_owner, at, 1); at += 1;
    PMemCopy(&destructible_building, at, 1); at += 1;
    PMemCopy(occupants, at, sizeof occupants); at += sizeof occupants;
    PMemCopy(&reserve, at, 4); at += 4;
    PMemCopy(&occupant_count, at, 4); at += 4;
    PMemCopy(&damage_pool, at, 4); at += 4;
    PMemCopy(&reveal_radius, at, 4); at += 4;
    PMemCopy(&bracket_stamp, at, 4);
}

void CControlBridge::LoadFromFile(CStream *stream)
{
    CDecorator::LoadFromFile(stream);
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    Get(stream, at, size);
    PMemCopy(&selected, at, 1);
}

void CBridge::LoadFromFile(CStream *stream)
{
    CDecorator::LoadFromFile(stream);
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    Get(stream, at, size);
    PMemCopy(&status, at, 4);
}

u16 CDecorator::SaveToFile(CStream *stream, u16 crc)
{
    crc = CEntity::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &mesh, 2);
    at = (u8 *)PMemCopy(at, &fuse_ms, 4);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

// hp and max_hp are not saved.
u16 CGarrison::SaveToFile(CStream *stream, u16 crc)
{
    crc = CDecorator::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &capacity, 2);
    at = (u8 *)PMemCopy(at, &selected, 1);
    at = (u8 *)PMemCopy(at, &keep_owner, 1);
    at = (u8 *)PMemCopy(at, &destructible_building, 1);
    at = (u8 *)PMemCopy(at, occupants, sizeof occupants);
    at = (u8 *)PMemCopy(at, &reserve, 4);
    at = (u8 *)PMemCopy(at, &occupant_count, 4);
    at = (u8 *)PMemCopy(at, &damage_pool, 4);
    at = (u8 *)PMemCopy(at, &reveal_radius, 4);
    at = (u8 *)PMemCopy(at, &bracket_stamp, 4);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

u16 CControlBridge::SaveToFile(CStream *stream, u16 crc)
{
    crc = CDecorator::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &selected, 1);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

u16 CBridge::SaveToFile(CStream *stream, u16 crc)
{
    crc = CDecorator::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &status, 4);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

void CControlBridge::Update(s32 ms)
{
    CEntity::Update(ms);
}

CEntity *CGarrison::GarrisonBld_RemoveUnitByGarrsionId(s32 place)
{
    if ((u32)place >= 5)
        return 0;
    CEntity *unit = Level_GetEntity(occupants[place]);
    if (unit)
        unit->ExitGarrison();
    occupants[place] = -1;
    ReCount();
    if (occupant_count == 0 && !keep_owner)
        owner = 3;
    return unit;
}

CDecorator::~CDecorator()
{
}

CAnimDecorator::~CAnimDecorator()
{
}

// Everyone leaves; the owner gets 65 % of the price back.
void CGarrison::SellBuilding()
{
    GarrisonBld_Evacuate(false);
    s32 money = GetBuildingStat(GetFaction(), GetSubType(), 16) * 65 / 100;
    if (GetAllegiance() == 0)
        g_PlayerMoney += money;
    else if (GetAllegiance() == 1)
        g_AiMoney += money;
    CSceneManager::GetInstance()->RemoveSceneNode(this);
    Level_DeleteEntity(slot);
}

CBridge::~CBridge()
{
    if (CSceneManager::GetInstance() && CSceneManager::GetInstance()->world)
        Terrain_UnmarkBridge(CSceneManager::GetInstance()->world->terrain, this);
    delete[] deck;
    deck = 0;
}

// The second half of the test is the address of the model's second word, as the game has it: it is never null.
void CDecorator::Init2(bool a)
{
    if (texture > 0 || (u8 *)body + 4) {
        terrain_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        CSceneManager::GetInstance()->RegisterSceneNode(this);
    }
}

void CDecorator::ReInit()
{
    if (mesh == -1)
        return;
    Instance_SetMesh(body, mesh, -1, 11);
    if (prop_angle != 0) {
        CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
        ResetMatrices(body);
    }
    CMeshKeyFrameAnimation_UpdateAnimTexData(body, GetColorScheme(), 0);
}

void CGarrison::Init2(bool deployed)
{
    CDecorator::Init2(deployed);
    if (deployed && destructible_building)
        CDecorator::ReInit();
    CEntity_ApplyCollision(this);
    if (GetAllegiance() == 0) {
        SetFOW(position.x, position.z);
    } else {
        flags |= FLAG_FOGGED;
        CheckFOW();
    }
}

s32 CDecorator::Render(GLES *gl)
{
    if (!IsExplozible())
        SetVisible(true);
    if (flags & FLAG_HIDDEN)
        return 0;
    if (texture <= 0)
        return CEntity::Render(gl);
    (*(PTextureManager **)((u8 *)CSceneManager::GetInstance() + 8))->SetTexture(texture);
    gl->glEnableClientState(0x8074);
    gl->glDisableClientState(0x8076);
    gl->glEnableClientState(0x8078);
    gl->glDisable(0xb71);
    gl->glEnable(0xbc0);
    gl->glAlphaFuncx(0x204, FIXED(0.5));
    gl->glTexCoordPointer(2, 0x140c, 0, uv);
    gl->glVertexPointer(3, 0x140c, 0, corners);
    gl->glDrawArrays(6, 0, 4);
    gl->glEnable(0xb71);
    return 2;
}

s32 CBridge::Render(GLES *gl)
{
    if (mesh <= 0 && status != 0)
        return 0;
    return CDecorator::Render(gl);
}

// A hit only lights the fuse of what can be destroyed; the time is bullet 18's.
void CDecorator::TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote)
{
    if (g_RedAlert3->online == 1) {
        if (g_MultiplayerFlag == 1)
            g_RedAlert3->GetOpponent()->WriteTakeDamage(NetPacker_EncapsulatePacketTakeDamage(slot, damage, bullet, attacker));
        else if (!remote)
            return;
    }
    if (IsExplozible() && fuse_ms < 0)
        fuse_ms = GetBulletStat(18, 2);
}

CDecorator::CDecorator(s32 at_slot) : CEntity(0, at_slot)
{
    texture = -1;
    fuse_ms = -1;
    mesh = -1;
    destructible = false;
    kind = 0;
}

CGarrison::CGarrison(s32 at_slot) : CDecorator(at_slot)
{
    reserve = -1;
    capacity = 1;
    selected = false;
    hp = 1;
    keep_owner = false;
    destructible_building = false;
    max_hp = 1;
    occupant_count = 0;
    damage_pool = 0;
    bracket_stamp = 0;
    occupants[0] = -1;
    occupants[1] = -1;
    occupants[2] = -1;
    occupants[3] = -1;
    occupants[4] = -1;
    flag = new CMeshKeyFrameAnimation;
    colours = new CMeshKeyFrameAnimation;
    reveal_radius = IntToFix(GetBuildingStat(faction, 14, 36));
}

CBridge::CBridge(s32 at_slot) : CDecorator(at_slot)
{
    deck = 0;
    script_repaired = -1;
    script_destroyed = -1;
    kind = 8;
}

CAnimDecorator::CAnimDecorator(s32 at_slot) : CDecorator(at_slot)
{
    kind = 2;
}

void CDecorator::ReAdd2Scene()
{
    if (texture > 0 || (u8 *)body + 4) {
        position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
        terrain_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        CSceneManager::GetInstance()->RegisterSceneNode(this);
    }
}

void CGarrison::ReInit()
{
    CDecorator::ReInit();
    hp = max_hp = GetBuildingStat(0, 14, 10);
    reveal_radius = IntToFix(GetBuildingStat(GetFaction(), GetSubType(), 36));
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    SetPosition(position);
}

// Hidden only when all four corners of its box are in fog. 0x1000: it has been seen and stays drawn.
void CGarrison::CheckFOW()
{
    if (GetAllegiance() == 0)
        return;
    const PAABB3 *box = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
    if (((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->min.x, position.z + box->min.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->max.x, position.z + box->min.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->max.x, position.z + box->max.z) &&
        ((CTerrainEOS *)CSceneManager::GetInstance()->world->terrain)->IsInFOW(position.x + box->min.x, position.z + box->max.z)) {
        if (!(flags & FLAG_FOGGED))
            flags |= 0x1000;
        flags |= FLAG_FOGGED;
    } else {
        flags &= ~FLAG_FOGGED;
    }
}

void CBridge::ReAdd2Scene()
{
    if ((u8 *)body + 4) {
        terrain_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        CSceneManager::GetInstance()->RegisterSceneNode(this);
    }
}

void CAnimDecorator::ReAdd2Scene()
{
    if (texture > 0 || (u8 *)body + 4) {
        terrain_chunk = CTerrainSceneNode_GetSectorPointer(CSceneManager::GetInstance()->world, &position);
        CSceneManager::GetInstance()->RegisterSceneNode(this);
    }
}

static inline bool IsInFOW(const CEntity *e) { return (e->flags & FLAG_FOGGED) != 0; }
s32 CGarrison::Render(GLES *gl)
{
    if (destructible_building && g_SelectionManager->fog && IsInFOW(this)) {
        SetVisible(false);
        return 0;
    }
    s32 count = CDecorator::Render(gl);
    if (GarrisonBld_IsOccupied()) {
        gl->glPushMatrix();
        gl->glTranslatex(flag_pos.x, flag_pos.y, flag_pos.z);
        count += CMeshKeyFrameAnimation_Render(flag, gl);
        gl->glPopMatrix();
        gl->glPushMatrix();
        gl->glTranslatex(position.x, position.y, position.z);
        count += CMeshKeyFrameAnimation_Render(colours, gl);
        gl->glPopMatrix();
    }
    return count;
}

void CGarrison::GarrisonBld_Evacuate(bool silent)
{
    for (s32 i = 0; i < 5; i++)
        GarrisonBld_RemoveUnitByGarrsionId(i);
    occupant_count = 0;
    if (g_RedAlert3->online == 1 && !silent)
        g_RedAlert3->GetOpponent()->WriteGarrisonBuildingEvacuate(NetPacker_EncapsulatePacketGarrisonBuildingEvacuate(slot));
}

void CGarrison::Destructor()
{
    CEntity_EraseCollision(this);
    // the outposts are counted as buildings of type 14
    if (mesh != 169) if (mesh != 280) if (mesh != 431)
        return;
    Level_DecEntityNo(CLASS_BUILDING, 14, GetAllegiance(), 0);
}

// Damage is one more than asked, halved while units are inside; bullet 2 counts in per cent of the full hit points.
// The units inside share it: what does not divide is kept for the next hit. Without hit points of its own the
// building takes nothing; when an outpost is destroyed its units take 3000.
void CGarrison::TakeDamage(s32 damage, s32 bullet, s32 attacker, u8 remote)
{
    if (g_RedAlert3->online == 1) {
        if (g_MultiplayerFlag == 1)
            g_RedAlert3->GetOpponent()->WriteTakeDamage(NetPacker_EncapsulatePacketTakeDamage(slot, damage, bullet, attacker));
        else if (!remote)
            return;
    }
    damage += 1;
    if (GarrisonBld_IsOccupied())
        damage /= 2;
    s32 taken = damage;
    if (bullet == 2) {
        s32 share = max_hp * damage;
        taken = share / 100;
        if (share % 100)
            taken++;
    }
    if (destructible_building && hp > 0) {
        if (GetAllegiance() != 0 || !(g_CheatBits & 2))
            hp -= taken;
        CEntity *by = Level_GetEntity(attacker);
        if (by && by->kind == CLASS_UNIT)
            CUnit_ReceiveExperience((CUnit *)by, hp, taken, 0, 11, 0, 0);
        if (hp <= 0) {
            hp = 0;
            for (s32 i = 0; i < 5; i++)
                if (occupants[i] != -1)
                    Level_GetEntity(occupants[i])->TakeDamage(3000, bullet, attacker, 0);
            CSceneManager::GetInstance()->RemoveSceneNode(this);
            Level_DeleteEntity(slot);
            g_ParticleEngine->AddParticleEffect(position, 0);
        }
    }
    if (GarrisonBld_IsOccupied()) {
        damage_pool += taken;
        s32 each = damage_pool / occupant_count;
        damage_pool %= occupant_count;
        if (each > 0)
            for (s32 i = 0; i < 5; i++)
                if (occupants[i] != -1) {
                    CEntity *unit = Level_GetEntity(occupants[i]);
                    if (unit)
                        unit->TakeDamage(each, bullet, attacker, 0);
                }
    }
}

// The flag and the coloured parts of the building take the side of the first unit inside.
void CGarrison::SetFlagColour()
{
    if (occupant_count <= 0)
        return;
    CEntity *unit = Level_GetEntity(occupants[0]);
    s32 colour = g_TeamColourTable[g_PlayerFaction][g_AiFaction][owner];
    if (g_RedAlert3->online == 1 && g_MultiplayerFlag == 2) {
        s32 side = 1;
        if (unit->GetAllegiance() != 0)
            side = unit->GetAllegiance() == 1 ? 0 : 2;
        colour = g_TeamColourTable[g_AiFaction][g_PlayerFaction][side];
    }
    s32 of = unit->GetFaction();
    flag->ClearLayers();
    Instance_SetMesh(flag, of * 14 + 133, g_SmeTeamTextureTableB[unit->GetFaction()][colour], 0);
    flag->Loop();
    s32 base = body->footprint_texture;
    if (base != 6) {
        if (base >= 128)
            base -= 128;
        else if (base > 57) {
            s32 frame = base - 58;
            if (frame > 8)
                base -= 64;
            else
                base = frame / 3;
        }
        Instance_SetMesh(colours, colour * 14 + 134 + base, -1, 0);
    }
}

// Who may enter: the building is neutral or already the unit's side's, there is room, and the unit is not inside.
bool CGarrison::GarrisonBld_AddUnit(s32 unit_slot)
{
    CEntity *unit = Level_GetEntity(unit_slot);
    if (!unit)
        return false;
    if (!GarrisonBld_IsFriendly(unit->GetAllegiance()) || occupant_count >= capacity)
        return false;
    for (s32 i = 0; i < 5; i++)
        if (occupants[i] == unit_slot)
            return false;
    for (s32 i = 0; i < 5; i++)
        if (occupants[i] == -1) {
            occupants[i] = unit_slot;
            unit->EnterGarrison(this);
            if (!keep_owner)
                owner = unit->GetAllegiance();
            ReCount();
            if (!destructible_building)
                SetFlagColour();
            return true;
        }
    return false;
}

// The fuse runs out: the barrel goes, and its blast is bullet 18, owned by neither side.
void CDecorator::Update(s32 ms)
{
    if (!IsExplozible())
        SetVisible(false);
    if (fuse_ms > 0) {
        fuse_ms -= ms;
        if (fuse_ms <= 0) {
            Event_play_reseted_sound(71, 72, 73, this);
            g_ParticleEngine->AddParticleEffect(position, 6);
            Level_DeleteEntity(slot);
            CEntity_FireBullet(this, 2, 18, 0, -1, position, 0);
        }
    }
}

void CBridge::Update(s32 ms)
{
    CDecorator::Update(ms);
    if (mesh != -1 && status != 0)
        CMeshKeyFrameAnimation_Update(body, ms);
}

void CAnimDecorator::Update(s32 ms)
{
    CDecorator::Update(ms);
    if (mesh != -1)
        CMeshKeyFrameAnimation_Update(body, ms);
}

// Each linked bridge changes to the other state: a standing one collapses, a destroyed one is repaired.
void CControlBridge::Use()
{
    for (s32 i = 0; i < 2; i++) {
        CBridge *bridge = (CBridge *)Level_GetEntityById(-1, bridges[i]);
        if (bridge) {
            bridge->SetUsable(!bridge->IsUsable());
            if (bridge->IsUsable())
                Voice_BridgeRepaired();
        }
    }
}

void CGarrison::Update(s32 ms)
{
    CEntity::Update(ms);
    if (GarrisonBld_IsOccupied())
        CMeshKeyFrameAnimation_Update(flag, ms);
    if (destructible_building) {
        AddPickable(g_SelectionManager, this);
        CMeshKeyFrameAnimation_Update(body, ms);
        if (body->EndedAnimation()) {
            switch (GetFaction()) {
            case 0:
                mesh = 169;
                break;
            case 1:
                mesh = 280;
                break;
            case 2:
                mesh = 431;
                break;
            }
            CDecorator::ReInit();
        }
    } else if (occupant_count > 0) {
        AddPickable(g_SelectionManager, this);
    }
}

// Everything on the ground layer's deck cells dies: a unit takes 5000, anything else is put in state 3 (destroyed).
// Aircraft are spared.
// the sum goes through 64 bits here: only its order of index and address remains, how it was written is unknown
static inline u8 ByteAt(s64 at, s64 bytes) { return *(u8 *)(s32)(at + bytes); }

void CBridge::DestroyEntitiesOnAndBelowTheBridge()
{
    s32 width = CSceneManager::GetInstance()->world->terrain->width;
    for (s32 i = 0; i < 256; i++) {
        if (g_EntitySlotInUse[i] != 1)
            continue;
        CEntity *entity = Level_GetEntity(i);
        if (entity->IsAirUnit())
            continue;
        const PAABB3 *box = entity->body ? CMeshKeyFrameAnimation_GetCollisionBox(entity->body) : 0;
        s32 x0 = entity->position.x + box->min.x, z0 = entity->position.z + box->min.z;
        s32 x1 = entity->position.x + box->max.x, z1 = entity->position.z + box->max.z;
        x0 = FixToInt(x0), z0 = FixToInt(z0), x1 = FixToInt(x1), z1 = FixToInt(z1);
        s32 z;
        for (; x0 <= x1; x0++) {
            for (z = z0; z <= z1; z++)
                if (ByteAt(z * width + x0, (s32)deck) == 1) {
                    if (entity->kind == CLASS_UNIT)
                        entity->TakeDamage(5000, 3, -1, 0);
                    else
                        entity->SetState(3);
                    break;
                }
            if (z <= z1)
                break;
        }
}
}

// status: 0 standing, 1 destroyed. A change runs the level's script for it, if the bridge has one.
void CBridge::SetUsable(bool standing)
{
    u32 stands = standing;
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    if ((status == 0) & (stands == 0)) {
        Terrain_UnmarkBridge(terrain, this);
        DestroyEntitiesOnAndBelowTheBridge();
        if (script_destroyed != -1)
            StartScript(script_destroyed, 0, 0, 0, 0);
    } else if ((status == 1) & (stands == 1)) {
        Terrain_MarkBridge(terrain, this);
        if (script_repaired != -1)
            StartScript(script_repaired, 0, 0, 0, 0);
        if (mesh != -1)
            Instance_SetMesh(body, mesh, -1, 0);
    }
    if (stands)
        status = 0;
    else
        status = 1;
}

// The cells the deck covers: its box turned by the bridge's angle.
void CBridge::CalculateBridgeBluePrint()
{
    const PAABB3 *box = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
    PVector3 corners[4];
    corners[0].x = box->min.x;
    corners[0].y = 0;
    corners[0].z = box->min.z;
    corners[1].x = box->min.x;
    corners[1].y = 0;
    corners[1].z = box->max.z;
    corners[2].x = box->max.x;
    corners[2].y = 0;
    corners[2].z = box->max.z;
    corners[3].x = box->max.x;
    corners[3].y = 0;
    corners[3].z = box->min.z;
    for (s32 i = 0; i < 4; i++) {
        corners[i].RotateY(prop_angle);
        corners[i].x += position.x;
        corners[i].y += position.y;
        corners[i].z += position.z;
        corners[i].x = FixToInt(corners[i].x);
        corners[i].y = FixToInt(corners[i].y);
        corners[i].z = FixToInt(corners[i].z);
    }
    Terrain *terrain = CSceneManager::GetInstance()->world->terrain;
    s32 width = terrain->width, depth = terrain->cells_z;
    delete[] deck;
    deck = 0;
    deck = new u8[width * depth];
    PMemSet(deck, 0, width * depth);
    CTerrainEOS_ColorateCollisionMap(terrain, deck, corners, 1, 1);
}

void CBridge::Init2(bool a)
{
    CalculateBridgeBluePrint();
    CDecorator::Init2(a);
    Terrain_MarkBridge(CSceneManager::GetInstance()->world->terrain, this);
    status = 0;
}


bool CBridge::RayHit(const PVector3 &from, const PVector3 &towards, s32 a, u32 mask, PickHit *hit)
{
    if (!(mask & 2) || mask & 0x20)
        return false;
    if (mask & 1 && flags & FLAG_HIDDEN)
        return false;
    PVector3 at;
    PVector3 start = from - position;
    PVector3 way;
    PMatrix3D turned = body->matrix;
    turned.Transpose3x3();
    turned.TransformPoint(&start);
    turned.TransformPointAffine(&way, towards);
    PAABB3 box = *(body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0);
    if (!RayAABB(start, way + start, box, &at))
        return false;
    PVector3 reach = at - start;
    PMatrix3D back = body->matrix;
    PVector3 world;
    back.TransformPointAffine(&world, at);
    hit->at = world + position;
    hit->layer = 1;
    hit->distance = reach.LengthSafe();
    hit->entity = this;
    hit->hit = 1;
    return true;
}

bool CDecorator::RayHit(const PVector3 &from, const PVector3 &towards, s32 a, u32 mask, PickHit *hit)
{
    if (!(mask & 2) || mask & 0x20)
        return false;
    if (mask & 1 && IsInFOW(this) && g_SelectionManager->fog)
        return false;
    if (!NeedHit())
        return false;
    PVector3 at;
    PVector3 local = from - position;
    PAABB3 box;
    if (mask & 0x10 && IsExplozible()) {
        const PAABB3 *bounds = body ? CMeshKeyFrameAnimation_GetCollisionBox(body) : 0;
        if (!bounds)
            return false;
        box = *bounds;
        fixed x = box.max.x - box.min.x <= FIXED(2.5) ? FIXED(2.5) : 0;
        fixed y = box.max.y - box.min.y <= FIXED(2.5) ? FIXED(2.5) : 0;
        fixed z = box.max.z - box.min.z <= FIXED(2.5) ? FIXED(2.5) : 0;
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

void CDecorator::Load2(CStream *stream)
{
    s8 picture = 0, unused_1 = 0, unused_2 = 0, unused_3 = 0, half_width = 0, half_depth = 0;
    s8 u0 = 0, v0 = 0, u1 = 0, v1 = 0, breakable = 0;
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    Get(stream, &picture, 1);
    Get(stream, &unused_1, 1);
    Get(stream, &unused_2, 1);
    Get(stream, &unused_3, 1);
    Get(stream, &half_width, 1);
    Get(stream, &half_depth, 1);
    Get(stream, &u0, 1);
    Get(stream, &v0, 1);
    Get(stream, &u1, 1);
    Get(stream, &v1, 1);
    Get(stream, &mesh, 2);
    Get(stream, &breakable, 1);
    destructible = breakable != 0;
    if (mesh != -1) {
        Instance_SetMesh(body, mesh, -1, 0);
        if (prop_angle != 0) {
            CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
            ResetMatrices(body);
        }
    } else {
        CTextureManager *textures = *(CTextureManager **)((u8 *)CSceneManager::GetInstance() + 8);
        texture = textures->GetTexture(g_DecalTextureNames[picture], 0x480, 0);
        fixed w = IntToFix(half_width * 2), d = IntToFix(half_depth * 2);
        uv[0][0] = (fixed)(u0 * (1.0f / 256) * 65536);
        uv[0][1] = (fixed)((v0 * (-1.0f / 256) + 1.0f) * 65536);
        corners[0].x = position.x - w;
        corners[0].y = position.y;
        corners[0].z = position.z - d;
        uv[1][0] = (fixed)(u1 * (1.0f / 256) * 65536);
        uv[1][1] = (fixed)((v0 * (-1.0f / 256) + 1.0f) * 65536);
        corners[1].x = position.x + w;
        corners[1].y = position.y;
        corners[1].z = position.z - d;
        uv[2][0] = (fixed)(u1 * (1.0f / 256) * 65536);
        uv[2][1] = (fixed)((v1 * (-1.0f / 256) + 1.0f) * 65536);
        corners[2].x = position.x + w;
        corners[2].y = position.y;
        corners[2].z = position.z + d;
        uv[3][0] = (fixed)(u0 * (1.0f / 256) * 65536);
        uv[3][1] = (fixed)((v1 * (-1.0f / 256) + 1.0f) * 65536);
        corners[3].x = position.x - w;
        corners[3].y = position.y;
        corners[3].z = position.z + d;
    }
}

void CAnimDecorator::Load2(CStream *stream)
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    s16 height = 0;
    s8 absolute = 0;
    CDecorator::Load2(stream);
    Get(stream, &height, 2);
    Get(stream, &absolute, 1);
    if (absolute)
        position.y = (fixed)(height * 0.001 * 65536);
    else
        position.y += (fixed)(height * 0.001 * 65536);
    SetPosition(position);
    if (mesh != -1) {
        Instance_SetMesh(body, mesh, -1, 0);
        body->Loop();
    }
}

void CGarrison::Load2(CStream *stream)
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    s8 unused = 0;
    Get(stream, &unused, 1);
    Get(stream, &mesh, 2);
    Get(stream, &capacity, 2);
    if (capacity <= 0)
        capacity = 1;
    else if (capacity >= 5)
        capacity = 5;
    if (mesh == -1)
        return;
    Instance_SetMesh(body, mesh, -1, 0);
    if (prop_angle != 0) {
        CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
        ResetMatrices(body);
        CMeshKeyFrameAnimation_YDefaultRotate(flag, prop_angle);
        ResetMatrices(flag);
        CMeshKeyFrameAnimation_YDefaultRotate(colours, prop_angle);
        ResetMatrices(colours);
    }
    s32 count = body->mesh->muzzles;
    AttachPoint **points = body->GetInstantHooksForCurrentFrame(this);
    window_count = 0;
    flag_pos.x = 0;
    flag_pos.y = 0;
    flag_pos.z = 0;
    for (s32 i = 0; i != count; i++) {
        AttachPoint *point = points[i];
        if (point->flags & 4 && window_count < 20) {
            windows[window_count] = *point->at;
            window_count++;
        } else if (point->flags & 0x20) {
            flag_pos = *point->at;
        }
    }
}

void CControlBridge::Load2(CStream *stream)
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    s8 unused = 0;
    Get(stream, &unused, 1);
    Get(stream, &mesh, 2);
    Get(stream, &bridges[0], 2);
    Get(stream, &bridges[1], 2);
    if (mesh != -1) {
        Instance_SetMesh(body, mesh, -1, 0);
        if (prop_angle != 0) {
            CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
            ResetMatrices(body);
        }
    }
}

void CBridge::Load2(CStream *stream)
{
    position.y = CTerrainSceneNode_GetHeight(CSceneManager::GetInstance()->world, &position, 0);
    s8 unused_1 = 0, unused_2 = 0;
    s16 height = 0;
    s8 absolute = 0;
    Get(stream, &unused_1, 1);
    Get(stream, &unused_2, 1);
    Get(stream, &mesh, 2);
    Get(stream, &height, 2);
    Get(stream, &absolute, 1);
    Get(stream, &script_repaired, 2);
    Get(stream, &script_destroyed, 2);
    if (absolute)
        position.y = (fixed)(height * 0.001 * 65536);
    else
        position.y += (fixed)(height * 0.001 * 65536);
    SetPosition(position);
    if (mesh != -1) {
        Instance_SetMesh(body, mesh, -1, 0);
        if (prop_angle != 0) {
            CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
            ResetMatrices(body);
        }
    }
}

inline CGarrison::~CGarrison()
{
    if (flag) {
        delete flag;
        flag = 0;
    }
    if (colours) {
        delete colours;
        colours = 0;
    }
}

CControlBridge::~CControlBridge()
{
}

bool CGarrison::Garrison(s32 unit_slot)
{
    if (kind != 11)
        return false;
    return GarrisonBld_AddUnit(unit_slot);
}

