// The animated models: the two kinds of model file and the instance that plays them.
#ifndef MATCHING_MESH_H
#define MATCHING_MESH_H
#include "types.h"
#include "pmath.h"
#include "entity.h"
#include "autovec.h"

struct GLES;
class PMesh3D;
// A sprite animation being played (menu buttons and markers).
struct AnimPlayer {
    AnimPlayer();
    ~AnimPlayer();
    bool HasEnded();
    void Update();
    void Restart();
    void AI_Init(s32 animation);
    void AI_Init(s32 sprite, s32 animation);
    s8 GetTotalFrames();
    void Draw(GLES *gl, s32 x, s32 y);
    s8 sprite, animation, step;
    u8 pad_3;
    s16 time;       // frames left on this step, 0 = not playing
    u16 flags;      // low bits draw flags, 0x20 ended, 0x800 stop on the last step
};

struct AttachPoint {                    // where effects and shots start on a model
    PVector3 *at;
    u32 flags;
};

class PString {                         // the engine's string
public:
    class StringRef { public: void unref(); };
    void Clear();
    ~PString() { ref->unref(); }
    StringRef *ref;
    u16 v04, v06;
    PString() : ref(0), v04(0), v06(0) {}
};

class MeshSlot {                        // a loaded model
public:
    virtual void v00(); virtual void Delete();
    virtual fixed GetScale();                                                       // vt+0x08
    virtual s32 RenderFrame(GLES *gl, u16 frame, s32 mode);                                // vt+0x0c
    virtual s32 RenderBlendFrame(GLES *gl, u8 frame, s32 alpha);                           // vt+0x10
    virtual s32 GetCollisionBox();                                                           // vt+0x14
    virtual void SetTexture(s32 texture, bool all);                                 // vt+0x18
    virtual s32 GetTexture();                                                       // vt+0x1c
    virtual s32 GetTransformationNumber();                                                   // vt+0x20
};

struct PVertexArray3D;
struct PIndexArray3D;
class CMeshKeyFrame : public MeshSlot {     // .mesh
public:
    CMeshKeyFrame();
    CMeshKeyFrame(const char *folder, const char *file, float scale, s32 frame_time, CMeshKeyFrame *shared,
        bool a, s32 b, bool c);                                     // shared: the body a turret hangs on
    virtual ~CMeshKeyFrame();
    virtual fixed GetScale();
    virtual s32 RenderFrame(GLES *gl, u16 frame, s32 mode);
    virtual s32 RenderBlendFrame(GLES *gl, u8 frame, s32 alpha);
    virtual s32 GetCollisionBox();
    virtual void SetTexture(s32 texture, bool all);
    virtual s32 GetTexture();
    virtual s32 GetTransformationNumber();

    PVertexArray3D *readVertexArray(const u8 *data, s32 *at);
    PIndexArray3D *readIndexBuffer(const u8 *data, s32 *at);

    void **positions;                   // 0x04, a vertex array a frame
    void **texcoords;                   // 0x08
    void **colours;                     // 0x0c
    PMesh3D *mesh;                      // 0x10
    PAABB3 *box;                        // 0x14
    fixed centre_x, centre_z, min_y;    // 0x18
    PString name;                       // 0x24
    u16 frames;                         // 0x2c
    u8 point_count;                     // 0x2e, attach points
    u8 pad_2f;
    u32 streams;                        // 0x30: which arrays differ from frame to frame
    s32 frame_ms;                       // 0x34
    AttachPoint ***points;              // 0x38, per frame
    s32 matrix_count;                   // 0x3c
    s32 v40;                            // 0x40
    fixed scale;                        // 0x44
    s32 v48;                            // 0x48
};

class PTextureManager;
struct PIndexArray3D {
    static PIndexArray3D *Create(u32 mode, s32 count, u32 type);
    u32 v00, v04;
    s32 offset;                         // 0x08
    u32 v0c;
    u16 v10;
    u16 pad_12;
    u8 data[1];                         // 0x14
};
struct PVertexArray3D {
    static PVertexArray3D *Create(u32 type, s32 count, s32 components, s32 usage);
    u16 type, components;
    s32 count;                          // 0x04
    s32 v08;
    s32 offset;                         // 0x0c
    u8 data[1];                         // 0x10
};
struct PVertices3D {                    // what the engine mesh draws from
    PIndexArray3D **indices;
    PVertexArray3D *positions, *texcoords, *colours, *normals;
    s32 v14, v18, v1c;
};
struct PAppearance3D {
    s32 texture;
    s32 flags;
    void *material;
    s32 v0c;
};
class PMesh3D {                         // the engine's mesh
public:
    PMesh3D(PTextureManager *textures);
    virtual ~PMesh3D();
    virtual void v08(); virtual void v0c(); virtual void v10(); virtual void v14();
    virtual s32 Draw(GLES *gl);                                                     // vt+0x18
    void FreeResources();
    void SetAppearances(PAppearance3D *appearances, s32 count);
    void SetMaterials(void *materials, s32 count);
    u8 pad_4[0x16 - 4];
    u16 v16;
    u8 pad_18[0x1c - 0x18];
    PVertices3D *vertices;              // 0x1c
    s32 v20;
    PAppearance3D *appearance;          // 0x24
    u8 pad_28[0x34 - 0x28];
};

#define FREE_ARRAYS(list)                                   \
    for (s32 i = 0; i < list->getLength(); i++) {             \
        if (list->items[i]) delete[] list->items[i];        \
        list->items[i] = 0;                                 \
    }                                                       \
    if (list) {                                             \
        delete list;                                        \
        list = 0;                                           \
    }

struct SmeObject {                      // one part of an .sme model
    SmeObject()
    {
        positions = new CAutoVec<PVector3 *>(16, 16);
        texcoords = new CAutoVec<fixed *>(16, 16);
        colours = new CAutoVec<u8 *>(16, 16);
        matrices = new CAutoVec<PMatrix3D *>(16, 16);
        id = -1;
        texture = 0;
        no_depth_test = false;
    }
    void Free()
    {
        FREE_ARRAYS(positions)
        FREE_ARRAYS(texcoords)
        FREE_ARRAYS(colours)
        delete[] indices;
        indices = 0;
        for (s32 i = 0; i < matrices->getLength(); i++)
            if (matrices->items[i]) {
                delete matrices->items[i];
                matrices->items[i] = 0;
            }
        if (matrices) {
            delete matrices;
            matrices = 0;
        }
    }
    u16 *indices;                       // 0x00
    CAutoVec<PVector3 *> *positions;    // 0x04, a list a frame
    CAutoVec<fixed *> *texcoords;       // 0x08
    CAutoVec<u8 *> *colours;            // 0x0c
    CAutoVec<PMatrix3D *> *matrices;    // 0x10
    s32 vertex_count;                   // 0x14
    s32 index_count;                    // 0x18
    s32 id;                             // 0x1c
    s32 texture;                        // 0x20
    bool no_depth_test;                 // 0x24
};

struct SmePositions {                   // where a named point of the model is, frame by frame
    SmePositions() { list = new CAutoVec<PVector3 *>(16, 16); }
    void Free()
    {
        if (list) {
            delete list;
            list = 0;
        }
        delete[] data;
        data = 0;
    }
    CAutoVec<PVector3 *> *list;
    u8 *data;                           // its name
};
void PAABB3_Scale(struct PAABB3 *box, fixed scale);

class CMeshKeyFrame_3DS : public CMeshKeyFrame {    // .sme
public:
    CMeshKeyFrame_3DS(const char *folder, const char *file, float scale, s32 frame_time, bool a, bool b);
    virtual ~CMeshKeyFrame_3DS();
    virtual fixed GetScale();
    virtual s32 RenderFrame(GLES *gl, u16 frame, s32 mode);
    virtual s32 RenderBlendFrame(GLES *gl, u8 frame, s32 alpha);
    virtual void SetTexture(s32 texture, bool all);
    virtual s32 GetTexture();

    void ReorderTriangleStrips();
    s32 FindMeshIndex(s32 id);
    struct SmePositions *readHookAnim(const u8 *data, s32 *at, s32 size);

    CAutoVec<SmeObject *> *objects;     // 0x4c
    PMatrix3D scale_matrix;             // 0x50
    s32 ghost_alpha;                    // 0x80
};

extern s32 g_SmeTeamTextureTableA[3][4], g_SmeTeamTextureTableB[3][4];
const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model);
void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all);
void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a);
void Level_LoadStatic(s32 type);
#endif
