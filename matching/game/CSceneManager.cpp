// The scene: the texture manager, the terrain, the camera, and the list of what gets drawn.
#include "level.h"
#include "game.h"
#include "gles.h"
#include "terrain.h"
#include "vector_inline.h"

class ISceneNode {                      // the slots the scene calls; CEntity and World share them
public:
    virtual ~ISceneNode();
    virtual void Update(s32 ms);
    virtual s32 Render(GLES *gl);                                                     // vt+0x0c
    virtual void AddChild(CEntity *entity);                                        // vt+0x10
    virtual s32 GetID();
    virtual ISceneNode *GetParent();                                                 // vt+0x18
    virtual bool RayHit(const PVector3 &from, const PVector3 &direction, s32 reach, u32 mask, PickHit *hit);
};

struct PDisplayProperties { s32 width, height; s32 rest[10]; };
class PDisplay {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10();
    virtual void GetProperties(PDisplayProperties *to);                             // vt+0x14
};
class PTextureSet : public PTextureManager {    // the engine's class with its size and constructor
public:
    PTextureSet(PDisplay *display, GLES *gl);
    u8 pad_4[0x1c - 4];
};
struct ScreenSize;
void CCamera_SetupFrustrum(CCamera *camera, const ScreenSize *size, fixed near, fixed far, fixed half_angle, GLES *gl);
extern PTextureManager *g_TextureManager;

CSceneManager *g_SceneManager;
s32 g_SceneDrawCount;

void CSceneManager::ClearNodes()
{
    if (nodes)
        nodes->Clear();
    if (world) {
        delete world;
        world = 0;
    }
    if (camera) {
        delete (ISceneNode *)camera;
        camera = 0;
    }
}

CSceneManager::~CSceneManager()
{
    ClearNodes();
    if (nodes) {
        delete nodes;
        nodes = 0;
    }
    if (textures) {
        delete textures;
        textures = 0;
    }
    if (world) {
        delete world;
        world = 0;
    }
    if (camera) {
        delete (ISceneNode *)camera;
        camera = 0;
    }
}

// A node that sits on a patch of terrain is kept by that patch, any other by the scene itself.
void CSceneManager::RegisterSceneNode(CEntity *entity)
{
    ISceneNode *node = (ISceneNode *)entity;
    if (node->GetParent()) {
        node->GetParent()->AddChild(entity);
        return;
    }
    CList<ISceneNode *> *at = nodes;
    while (at->next)
        at = at->next;
    at->next = new CList<ISceneNode *>;
    at->next->value = node;
}

CSceneManager::CSceneManager()
    : textures(0), world(0), camera(0), gl(0), display(0)
{
    nodes = new CList<ISceneNode *>;
}

CSceneManager *CSceneManager::GetInstance()
{
    if (!g_SceneManager)
        g_SceneManager = new CSceneManager;
    return g_SceneManager;
}

void CSceneManager::Load(GLES *on, PDisplay *screen)
{
    textures = new PTextureSet(screen, on);
    g_TextureManager = textures;
    gl = on;
    display = screen;
}

void CSceneManager::RemoveSceneNode(CEntity *entity)
{
    if (nodes) {
        s32 i = 0;
        ISceneNode *node;
        for (CListIterator<ISceneNode *> it(*nodes); it.Read(&node); it.Advance(), i++)
            if (node == (ISceneNode *)entity) {
                nodes->RemoveAt(i);
                return;
            }
    }
    if (world)
        world->terrain->RemoveSceneNode(entity);
}

void CSceneManager::LoadLevel()
{
    if (camera) {
        GetInstance()->RemoveSceneNode((CEntity *)camera);
        if (camera) {
            delete (ISceneNode *)camera;
            camera = 0;
        }
    }
    if (world) {
        GetInstance()->RemoveSceneNode((CEntity *)world);
        if (world) {
            delete world;
            world = 0;
        }
    }
    camera = new CCamera(gl);
    camera->Init();
    PDisplayProperties properties;
    display->GetProperties(&properties);
    CCamera_SetupFrustrum(camera, (ScreenSize *)&properties, FIXED(1), FIXED(500), FIXED(25), gl);
    RegisterSceneNode((CEntity *)camera);
    Terrain *ground = new Terrain;
    world = new World(0, 0, ground, g_CurrentLevelInfo);
    world->Load(g_CurrentLevelInfo);
    RegisterSceneNode((CEntity *)world);
}

// Casts a ray `reach` long at everything in the scene's own list; true when anything was hit.
s32 CSceneManager_RayHit(CSceneManager *scene, const PVector3 *from, const PVector3 *direction, fixed reach, u32 mask,
                  PickHit *hit)
{
    *(fixed *)((u8 *)hit + 0x10) = reach;
    PVector3 ray = *direction * reach;
    s32 found = 0;
    if (scene->nodes) {
        ISceneNode *node;
        for (CListIterator<ISceneNode *> it(*scene->nodes); it.Read(&node); it.Advance())
            if (node->RayHit(*from, ray, reach, mask, hit))
                found = 1;
    }
    return found;
}

// One frame of everything in the scene's own list.
void CSceneManager_Update(CSceneManager *scene, u32 ms)
{
    ISceneNode *node;
    for (CListIterator<ISceneNode *> it(*scene->nodes); it.Take(&node);)
        node->Update(ms);
}

s32 CSceneManager::Render(GLES *gl)
{
    g_SceneDrawCount = 0;
    s32 total = 0;
    ISceneNode *node;
    for (CListIterator<ISceneNode *> it(*nodes); it.Read(&node); it.Advance())
        total += node->Render(gl);
    return total;
}
