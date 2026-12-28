// A model in the world: up to six layers of loaded models, each with its own frame.
#include "level.h"
#include "game.h"
#include "gles.h"
#include "mesh.h"

extern MeshSlot *g_UnitMeshSlots[];
extern MeshSlot *g_PropMeshSlots[], *g_BuildingMeshSlots[];
extern const PMatrix3D IDENTITY;
extern s32 g_LevelStoreUnknown103838;             // the zoom level, 0 closest
PVector3 ***CMeshKeyFrame_GetHooksForFrame(CMesh *mesh, u16 frame);
void FixedVec3_ScaleInPlace(PVector3 *vector, fixed by);
void CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(CMeshKeyFrameAnimation *model, fixed degrees, fixed x, fixed y, fixed z);

static inline s32 HasTeamTexture(CMeshKeyFrameAnimation *self, s32 at)
{
    s32 team = 0;
    if (self->models[at]->GetTexture() == 0)
        team = 1;
    else
        for (s32 i = 0; i < 3 && !team; i++)
            for (s32 j = 0; j < 4; j++)
                if (self->models[at]->GetTexture() == g_SmeTeamTextureTableB[i][j]
                    || self->models[at]->GetTexture() == g_SmeTeamTextureTableA[i][j]) {
                    team = 1;
                    break;
                }
    return team;
}

const PAABB3 *CMeshKeyFrameAnimation_GetCollisionBox(CMeshKeyFrameAnimation *model)
{
    if (!model->models[0])
        return 0;
    return (const PAABB3 *)model->models[0]->GetCollisionBox();
}

void CMeshKeyFrameAnimation_UpdateAnimTexData(CMeshKeyFrameAnimation *model, s32 texture, bool all)
{
    for (u8 i = 0; i < model->mesh_count; i++) {
        if (model->models[i]) {
            if (texture == -1)
                model->textures[i] = model->models[i]->GetTexture();
            else {
                s32 team = HasTeamTexture(model, i);
                if (all || team)
                    model->textures[i] = texture;
                else
                    model->textures[i] = model->models[i]->GetTexture();
            }
        }
    }
}

void CMeshKeyFrameAnimation::AddSubMesh(s32 slot)
{
    MeshSlot *model = (MeshSlot *)slot;
    s32 n = mesh_count;
    if ((n > 5) | !model)
        return;
    frames[mesh_count] = 0;
    frame_ms[mesh_count] = 0;
    models[mesh_count] = model;
    matrix_frames[mesh_count] = model->GetTransformationNumber();
    if (matrix_frames[mesh_count]) {
        matrix_ms[mesh_count] = 0;
        matrix_frame[mesh_count] = 0;
    }
    mesh_count++;
}

AttachPoint **CMeshKeyFrameAnimation::GetInstantHooksForCurrentFrame(CEntity *owner)
{
    CMeshKeyFrame *model = (CMeshKeyFrame *)mesh;
    PVector3 ***from = CMeshKeyFrame_GetHooksForFrame(mesh, frames[0]);
    for (s32 i = 0; i < model->point_count; i++) {
        PVector3 at = *from[i][0];
        fixed scale = FixMul(model->GetScale(), owner->scale);
        PVector3 turned;
        base_matrix.TransformVectorRotOnly(&turned, at);
        FixedVec3_ScaleInPlace(&at, scale);
        turned.x = turned.x + owner->position.x;
        turned.y = turned.y + owner->position.y;
        turned.z = turned.z + owner->position.z;
        points[i]->at->x = turned.x;
        points[i]->at->y = turned.y;
        points[i]->at->z = turned.z;
        points[i]->flags = ((AttachPoint *)from[i])->flags;
        model = (CMeshKeyFrame *)mesh;
    }
    return points;
}

s32 CMeshKeyFrameAnimation::GetTexture()
{
    return textures[0];
}

s32 CMeshKeyFrameAnimation_Render(CMeshKeyFrameAnimation *self, GLES *gl)
{
    s32 count = 0;
    gl->glPushMatrix();
    self->world_matrix.MultiplyGL(gl);
    self->matrix.MultiplyGL(gl);
    for (u8 i = 0; i < self->mesh_count; i++) {
        if (self->models[i] && self->textures[i]) {
            PTextureManager *textures = CSceneManager::GetInstance()->textures;
            MeshSlot *model;
            if (!g_LevelStoreUnknown103838) {
                textures->UpdateFlags(self->textures[i], 0xc80);
                model = self->models[i];
            } else {
                textures->UpdateFlags(self->textures[i], 0);
                if (self->far_models[i])
                    model = self->far_models[i];
                else
                    model = self->models[i];
            }
            model->SetTexture(self->textures[i], false);
            count += model->RenderFrame(gl, self->frames[i], 0);
        }
    }
    gl->glPopMatrix();
    return count;
}

void CMeshKeyFrameAnimation_UpdateFreeRotationMatrix(CMeshKeyFrameAnimation *model, fixed degrees, fixed x, fixed y, fixed z)
{
    model->world_matrix.SetupRotate(degrees, x, y, z);
}

void CMeshKeyFrameAnimation_YDefaultRotate(CMeshKeyFrameAnimation *model, fixed angle)
{
    model->base_matrix = IDENTITY;
    model->base_matrix.RotateY(angle);
}

void CMeshKeyFrameAnimation::SetYRotate(fixed yaw)
{
    matrix.SetupRotateY(yaw);
}

struct MeshMode {
    s16 mesh;
    s16 loops;
};

void CMeshKeyFrameAnimation::SetBuildingAnimation(const void *meshes, s32 texture, s32 mode)
{
    const MeshMode *list = (const MeshMode *)meshes;
    MeshSlot **table;
    if (!mode)
        table = g_BuildingMeshSlots;
    else
        table = g_UnitMeshSlots;
    footprint_texture = list[0].mesh;
    mesh_count = 0;
    for (s32 i = 0; i < 6; i++) {
        if (list[i].mesh != -1) {
            if (!mode && !table[list[i].mesh])
                Level_LoadStatic(list[i].mesh);
            if (table[list[i].mesh]) {
                mesh_count++;
                frames[i] = 0;
                frame_ms[i] = 0;
                models[i] = table[list[i].mesh];
                if (list[i].loops == 1)
                    layer_flags[i] = 0x101;
                else
                    layer_flags[i] = 0;
                matrix_frames[i] = models[i]->GetTransformationNumber();
                if (matrix_frames[i]) {
                    matrix_ms[i] = 0;
                    matrix_frame[i] = 0;
                }
            }
        }
    }
    CMeshKeyFrameAnimation_UpdateAnimTexData(this, texture, 0);
}

CMeshKeyFrameAnimation::~CMeshKeyFrameAnimation()
{
    for (s32 i = 0; i < 30; i++) {
        if (points[i]->at) {
            delete points[i]->at;
            points[i]->at = 0;
        }
        if (points[i]) {
            delete points[i];
            points[i] = 0;
        }
    }
}

CMeshKeyFrameAnimation::CMeshKeyFrameAnimation()
{
    mesh_count = 0;
    footprint_texture = -1;
    matrix = IDENTITY;
    base_matrix = IDENTITY;
    world_matrix = IDENTITY;
    s32 i;
    for (i = 0; i < 6; i++)
        models[i] = 0;
    for (s32 i = 0; i < 6; i++)
        far_models[i] = 0;
    for (s32 i = 0; i < 30; i++) {
        points[i] = new AttachPoint;
        points[i]->at = new PVector3;
    }
    ClearLayers();
}

bool CMeshKeyFrameAnimation::EndedAnimation()
{
    bool finished = true;
    for (u8 i = 0; i < mesh_count; i++) {
        if (!(layer_flags[i] & 0x102) && frames[i] < ((CMeshKeyFrame *)models[i])->frames - 1)
            finished = false;
    }
    return finished;
}

void CMeshKeyFrameAnimation_Update(CMeshKeyFrameAnimation *self, s32 ms)
{
    MeshSlot *model;
    for (u8 i = 0; i < self->mesh_count; i++) {
        model = self->models[i];
        if (!model)
            continue;
        if (self->layer_flags[i] & 0x202)
            continue;
        self->frame_ms[i] += ms;
        if (self->matrix_frames[i]) {
            self->matrix_ms[i] += ms;
            if (self->matrix_ms[i] > ((CMeshKeyFrame *)model)->frame_ms) {
                u32 next = self->matrix_frame[i] + 1;
                self->matrix_ms[i] = 0;
                if (next >= self->matrix_frames[i])
                    next = 0;
                self->matrix_frame[i] = next;
            }
        }
        if (self->frame_ms[i] > ((CMeshKeyFrame *)self->models[i])->frame_ms) {
            self->frames[i]++;
            if (self->frames[i] >= ((CMeshKeyFrame *)self->models[i])->frames) {
                if (self->layer_flags[i] & 0x100)
                    self->frames[i] = 0;
                else
                    self->frames[i] = ((CMeshKeyFrame *)self->models[i])->frames - 1;
            }
            self->frame_ms[i] = 0;
        }
    }
}

void Instance_SetMesh(CMeshKeyFrameAnimation *model, s32 mesh, s32 texture, s32 a)
{
    MeshSlot **table;
    if (a) {
        table = g_UnitMeshSlots;
    } else {
        MeshSlot **buildings = g_BuildingMeshSlots;
        table = buildings;
        if (!buildings[mesh])
            Level_LoadStatic(mesh);
    }
    if (!table[mesh])
        return;
    if ((model->layer_flags[0] & 0x100) && model->footprint_texture == mesh)
        return;
    model->footprint_texture = mesh;
    if (!a) {
        model->mesh_count = 1;
    } else {
        switch (mesh) {
        case 224: case 227:
            model->mesh_count = 3;
            break;
        default:
            model->mesh_count = 1;
            break;
        case 45:
            model->mesh_count = 6;
            break;
        case 152: case 155: case 158:
            model->mesh_count = 4;
            break;
        case 1: case 52: case 62: case 65: case 67: case 72: case 77: case 79: case 87: case 89: case 91: case 96:
        case 146: case 169: case 171: case 173: case 175: case 177:
            model->mesh_count = 2;
            break;
        }
    }
    CMeshKeyFrameAnimation *of = model;
    for (u8 i = 0; i < of->mesh_count; i++) {
        model->frames[i] = 0;
        model->frame_ms[i] = 0;
        if (!a && !table[mesh + i])
            Level_LoadStatic(mesh + i);
        model->models[i] = table[mesh + i];
        model->layer_flags[i] = 0;
        model->matrix_frames[i] = model->models[i]->GetTransformationNumber();
        if (model->matrix_frames[i]) {
            model->matrix_ms[i] = 0;
            model->matrix_frame[i] = 0;
        }
    }
    CMeshKeyFrameAnimation_UpdateAnimTexData(model, texture, 0);
}
