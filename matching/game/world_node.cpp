// The scene node that loads the ground and draws it.
#include "terrain.h"

void CTerrainSceneNode_LoadTileMap(World *world, const char *path);
void CTerrainSceneNode_LoadTiles(World *world, const char *path);
PVector3 CTerrainEOS_GetFaceNormal(Terrain *terrain, const PVector3 *position);
fixed CTerrainEOS_GetHeight(Terrain *terrain, const PVector3 *position, s32 layer);

// the debug switches and what they start as
u8 g_DbgTerrainTextureEnabled = 1;
u8 g_DbgTerrainModulate = 1;
u8 g_DbgTerrainShadeMode = 0;
u8 g_DbgMeshColourModulate = 1;
u8 g_DbgDrawMeshBoxes = 0;

PVector3 CTerrainSceneNode_ConvertPosition(World *world, const PVector3 &at)
{
    PVector3 out;
    out.x = FixDiv(at.x, FIXED(7.5));
    out.z = FixDiv(at.z, FIXED(7.5));
    out.y = at.y;
    return out;
}

void CTerrainSceneNode_ConvertPosition(World *world, s32 *x, s32 *z)
{
    PVector3 at;
    at.x = *x;
    at.y = 0;
    at.z = *z;
    at = CTerrainSceneNode_ConvertPosition(world, at);
    *x = at.x;
    *z = at.z;
}

u8 World::RayHit(const PVector3 &from, const PVector3 &direction, s32 a, u32 mask, PickHit *hit)
{
    return terrain->RayHit(from, direction, a, mask, hit);
}

PVector3 CTerrainSceneNode_GetFaceNormal(World *world, const PVector3 *position)
{
    return CTerrainEOS_GetFaceNormal(world->terrain, position);
}

CTerrainEOS *CTerrainSceneNode_GetSectorPointer(World *world, const PVector3 *position)
{
    return (CTerrainEOS *)world->terrain->GetSectorPointer(position);
}

fixed CTerrainSceneNode_GetHeight(World *world, const PVector3 *position, s32 layer)
{
    return CTerrainEOS_GetHeight(world->terrain, position, layer);
}

void CTerrainSceneNode_LoadTileMap(World *world, const char *path)
{
    if (world->map)
        delete[] world->map;
    world->map = 0;
    if (world->turns)
        delete[] world->turns;
    world->turns = 0;
    PFile *file = new PFile(path, 1);
    if (file) {
        u8 value;
        file->Seek(4, 0);
        file->Read(&value, 1);
        world->tiles_x = value;
        file->Read(&value, 1);
        world->tiles_z = value;
        world->map = new s16[world->tiles_x * world->tiles_z];
        world->turns = new u8[world->tiles_x * world->tiles_z];
        file->Read(world->map, world->tiles_x * world->tiles_z * sizeof(s16));
        file->Read(world->turns, world->tiles_x * world->tiles_z);
        file->Close();
        delete file;
    }
}

void CTerrainSceneNode_LoadTiles(World *world, const char *path)
{
    if (world->atlas) {
        delete[] world->atlas;
        world->atlas = 0;
        world->atlas_count = 0;
    }
    PFile *file = new PFile(path, 1);
    if (file) {
        u16 count;
        file->Read(&count, 2);
        world->atlas_count = count;
        world->atlas = new PAtlasTile[count];
        file->Read(world->atlas, world->atlas_count * 10);
        file->Close();
        delete file;
    }
}

void World::Load(const CLevelInfo *level)
{
    CTerrainSceneNode_LoadTiles(this, level->tileset_path);
    CTerrainSceneNode_LoadTileMap(this, level->tilemap_path);
    terrain->InitializeTerrain(level->height_path, level->collision_path);
    terrain->Load(tiles_x, tiles_z, 1, 4, atlas, map, turns, level->atlas_size);
    if (map)
        delete[] map;
    map = 0;
    if (turns)
        delete[] turns;
    turns = 0;
    if (atlas)
        delete[] atlas;
    atlas = 0;
}

s32 World::Render(GLES *gl)
{
    return terrain->Render(gl);
}

void World::Initialize(const CLevelInfo *level)
{
    texture = CSceneManager::GetInstance()->textures->AddTexturePVR(level->texture_path, 0x8480);
}

World::~World()
{
    CSceneManager::GetInstance()->textures->FreeTexture(texture);
    texture = -1;
    if (terrain) {
        delete terrain;
        terrain = 0;
    }
    if (map)
        delete[] map;
    map = 0;
    if (turns)
        delete[] turns;
    turns = 0;
    if (atlas)
        delete[] atlas;
    atlas = 0;
}

World::World(s32 width, s32 chunk, Terrain *terrain, const CLevelInfo *level)
    : tiles_x(0), tiles_z(0), atlas(0), map(0), turns(0)
{
    this->width = width;
    this->chunk = chunk;
    texture = -1;
    this->terrain = terrain;
    Initialize(level);
}

// holds the debug keys as well as the frame's update
void World::Update(s32 ms)
{
    Terrain *ground = CSceneManager::GetInstance()->world->terrain;
    PTouchState *keys = CKeyController_GetInstance();
    if (keys->held & 0x10 && !(keys->before & 0x10))
        g_DbgTerrainTextureEnabled = 1 - g_DbgTerrainTextureEnabled;
    if (keys->held & 0x20 && !(keys->before & 0x20))
        g_DbgTerrainModulate = 1 - g_DbgTerrainModulate;
    if (keys->held & 0x80 && !(keys->before & 0x80))
        if (++g_DbgTerrainShadeMode == 4)
            g_DbgTerrainShadeMode = 0;
    if (keys->held & 0x2000 && !(keys->before & 0x2000))
        g_DbgMeshColourModulate = 1 - g_DbgMeshColourModulate;
    if (keys->held & 0x8000 && !(keys->before & 0x8000))
        g_DbgDrawMeshBoxes = 1 - g_DbgDrawMeshBoxes;
    u8 &footprints = *(u8 *)&ground->show_footprints;
    if (keys->held & 0x1000 && !(keys->before & 0x1000))
        footprints = 1 - footprints;
    if (keys->held & 0x20000 && !(keys->before & 0x20000)) {
        Load(g_CurrentLevelInfo);
        for (s32 i = 128; i != 256; i++)
            if (g_EntitySlotInUse[i] == 1)
                Level_GetEntity(i)->ReAdd2Scene();
        for (s32 i = 480; i != 1580; i++)
            if (g_EntitySlotInUse[i] == 1)
                Level_GetEntity(i)->ReAdd2Scene();
    }
    terrain->Update(ms);
}

void World::AddChild()
{
}

s32 World::GetID()
{
    return id;
}

s32 World::GetParent()
{
    return width;
}
