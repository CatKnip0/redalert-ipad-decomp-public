// The .mesh models: loading, drawing and freeing.
#include "level.h"
#include "game.h"
#include "gles.h"
#include "mesh.h"

extern const char *const g_TeamTextureNamesBuildings[3][4];
extern const char *const g_TeamTextureNamesUnits[3][4];
extern const char *const g_SeasonTexturePairs[4][2];    // without snow, with snow
extern u8 g_DbgMeshColourModulate, g_DbgDrawMeshBoxes;
extern "C" s32 _PStrLen(const char *string);
extern "C" s32 _PStrCmp(const char *a, const char *b) __attribute__((pure));
extern "C" void *memcpy(void *to, const void *from, u32 size);
extern "C" void *PMemCopy(void *to, const void *from, u32 size);
void PAABB3_Add(PAABB3 *box, fixed x, fixed y, fixed z);

u8 g_MeshMaterial[0x48];

CMeshKeyFrame::CMeshKeyFrame()
    : positions(0), texcoords(0), colours(0), mesh(0), box(0), centre_x(0), centre_z(0), min_y(0), frames(0),
      point_count(0), streams(0), frame_ms(0), points(0), matrix_count(0), v40(0), scale(0), v48(0)
{
}

void CMeshKeyFrame_ComputePivot(CMeshKeyFrame *model)
{
    PVertexArray3D *array = (PVertexArray3D *)model->positions[0];
    if (array->type == 0x140c) {
        s32 components = array->components;
        u32 total = array->count * components;
        fixed *data = (fixed *)(array->data + array->offset);
        fixed high_x = data[0], low_x = data[0], high_z = data[2], low_z = data[2];
        for (u32 i = components; i < total; i += components) {
            fixed x = data[i];
            fixed z = data[i + 2];
            if (x <= low_x)
                low_x = x;
            if (high_x < x)
                high_x = x;
            if (z <= low_z)
                low_z = z;
            if (high_z < z)
                high_z = z;
        }
        model->centre_x = (low_x + high_x) / 2;
        model->centre_z = (low_z + high_z) / 2;
    }
}

u32 CMeshKeyFrame_readUI32(CMeshKeyFrame *model, const u8 *data, s32 *at)
{
    s32 value = (((const s8 *)data)[*at] << 24) + (data[*at + 1] << 16) + (data[*at + 2] << 8) + data[*at + 3];
    *at += 4;
    return value;
}

u16 CMeshKeyFrame_readUI16(CMeshKeyFrame *model, const u8 *data, s32 *at)
{
    s32 value = data[*at] << 8;
    value += data[*at + 1];
    *at += 2;
    return value;
}

u8 CMeshKeyFrame_readUI8(CMeshKeyFrame *model, const u8 *data, s32 *at)
{
    u8 value = data[*at];
    *at += 1;
    return value;
}

// the attach points of an .sme model say in their names what they are for
u32 CMeshKeyFrame_GetHookType(CMeshKeyFrame *model, const s8 *name)
{
    s32 length = _PStrLen((const char *)name);
    s32 i = 0;
    u32 flags = 1;
    for (; i < length; i++) {
        if (name[i] == 'd' && i + 5 < length && name[i + 5] == 'e')
            flags |= 2;
        if (name[i] == 'f' && i + 3 < length && name[i + 3] == 'e')
            flags |= 4;
        if (name[i] == 'f' && i + 3 < length && name[i + 3] == 'g')
            flags |= 0x20;
        if (name[i] == 'e' && i + 5 < length && name[i + 5] == 't')
            flags |= 0x40;
    }
    return flags;
}

PVertexArray3D *CMeshKeyFrame::readVertexArray(const u8 *data, s32 *at)
{
    u32 components = CMeshKeyFrame_readUI16(this, data, at);
    u32 count = CMeshKeyFrame_readUI32(this, data, at);
    u32 v08 = CMeshKeyFrame_readUI32(this, data, at);
    u32 offset = CMeshKeyFrame_readUI32(this, data, at);
    u32 type = CMeshKeyFrame_readUI16(this, data, at);
    u32 size = count * components;
    if (type == 0x1402)
        size *= 2;
    else if (type == 0x140c)
        size *= 4;
    PVertexArray3D *array = PVertexArray3D::Create(type, count, components, 0);
    array->v08 = v08;
    array->offset = offset;
    PMemCopy(array->data + offset, data + *at, size);
    *at += size;
    return array;
}

PIndexArray3D *CMeshKeyFrame::readIndexBuffer(const u8 *data, s32 *at)
{
    s32 count = CMeshKeyFrame_readUI32(this, data, at);
    u32 v04 = CMeshKeyFrame_readUI32(this, data, at);
    u32 offset = CMeshKeyFrame_readUI32(this, data, at);
    u32 mode = CMeshKeyFrame_readUI16(this, data, at);
    u32 type = CMeshKeyFrame_readUI16(this, data, at);
    u16 v10 = CMeshKeyFrame_readUI16(this, data, at);
    PIndexArray3D *array = PIndexArray3D::Create(mode, count, type);
    array->v04 = v04;
    array->offset = offset;
    array->v10 = v10;
    s32 size;
    if (type == 0x1403)
        size = count * 2;
    else if (type == 0x140c)
        size = count * 4;
    else
        size = count;
    PMemCopy(array->data + array->offset, data + *at, size);
    *at += size;
    return array;
}

// Vertices are divided by the model's scale; a turret keeps the centre and ground height of the body it hangs on.
void CMeshKeyFrame_ScaleVertexBuffer(CMeshKeyFrame *model, float scale, s32 frame, bool points, CMeshKeyFrame *shared, bool centre,
    s32 angle)
{
    if (((model->streams & 1) == 0) & (frame != 0))
        return;
    if (scale != 1.0f)
        model->scale = (fixed)(scale * 65536.0f);
    PVertexArray3D *array = (PVertexArray3D *)model->positions[frame];
    if (array->type != 0x140c)
        return;
    u32 total;
    fixed by;
    s32 n;
    u8 *raw;
    s32 components = array->components;
    u32 count = array->count;
    total = count * components;
    raw = array->data + array->offset;
#define data ((fixed *)raw)
    if (shared) {
        model->min_y = shared->min_y;
    } else {
        model->min_y = data[1];
        for (u32 i = components; i < total; i += components) {
            model->min_y = model->min_y > data[i + 1] ? data[i + 1] : model->min_y;
        }
    }
    if (points) {
        for (n = 0; n < model->point_count; n++) {
            PVector3 *at = model->points[frame][n]->at;
            if (centre) {
                at->x -= model->centre_x;
                at->y -= model->min_y;
                at->z -= model->centre_z;
            }
            fixed by = model->scale;
            at->x = FixDiv(at->x, by);
            at->y = FixDiv(at->y, by);
            at->z = FixDiv(at->z, by);
        }
    }
    by = model->scale;
    for (u32 i = 0; i < total; i += components) {
        if (centre) {
            if (scale != 1.0f) {
                data[i] -= model->centre_x;
                data[i + 1] -= model->min_y;
                data[i + 2] -= model->centre_z;
            }
        }
        if (scale != 1.0f) {
            data[i] = FixDiv(data[i], by);
            data[i + 1] = FixDiv(data[i + 1], by);
            data[i + 2] = FixDiv(data[i + 2], by);
        }
        if (angle) {
            PVector3 turned(data[i], data[i + 1], data[i + 2]);
            turned.RotateY(IntToFix(angle));
            data[i] = turned.x;
            data[i + 1] = turned.y;
            data[i + 2] = turned.z;
        }
        if (!frame)
            PAABB3_Add(model->box, data[i], data[i + 1], data[i + 2]);
    }
}
#undef data

CMeshKeyFrame::~CMeshKeyFrame()
{
    for (u16 i = 0; i < frames; i++) {
        if ((streams & 1) || i == 0) {
            if (positions) {
                delete[] (u8 *)positions[i];
                positions[i] = 0;
            }
        }
        if ((streams & 2) || i == 0) {
            if (texcoords) {
                delete[] (u8 *)texcoords[i];
                texcoords[i] = 0;
            }
        }
        if ((streams & 4) || i == 0) {
            if (colours) {
                delete[] (u8 *)colours[i];
                colours[i] = 0;
            }
        }
        if (points) {
            for (s32 j = 0; j < point_count; j++) {
                if (points[i][j]->at) {
                    delete points[i][j]->at;
                    points[i][j]->at = 0;
                }
                if (points[i][j]) {
                    delete points[i][j];
                    points[i][j] = 0;
                }
            }
            delete[] points[i];
            points[i] = 0;
        }
    }
    if (box) {
        delete box;
        box = 0;
    }
    delete[] positions;
    positions = 0;
    delete[] texcoords;
    texcoords = 0;
    delete[] colours;
    colours = 0;
    delete[] points;
    points = 0;
    if (mesh) {
        mesh->FreeResources();
        if (mesh) {
            delete mesh;
            mesh = 0;
        }
    }
    name.Clear();
}

// The body of a .mesh file. frame_time is the length of the whole animation.
CMeshKeyFrame::CMeshKeyFrame(const char *folder, const char *file, float scale_by, s32 frame_time,
    CMeshKeyFrame *shared, bool centre, s32 angle, bool own_texture)
    : positions(0), texcoords(0), colours(0), mesh(0), box(0), centre_x(0), centre_z(0), min_y(0), frames(0),
      point_count(0), streams(0), frame_ms(0), points(0), matrix_count(0), v40(0), scale(0), v48(0)
{
    char path[128];
    _PStrCpy(path, folder);
    _PStrCat(path, file);
    points = 0;
    u8 *data;
    PFile *source = new PFile;
    source->Open(path, 1);
    s32 size = source->length();
    data = new u8[size];
    source->Read(data, size);
    source->Close();
    delete source;

    s32 at = 0;
    PTextureManager *textures = CSceneManager::GetInstance()->textures;
    streams = CMeshKeyFrame_readUI8(this, data, &at);
    frames = CMeshKeyFrame_readUI16(this, data, &at);
    point_count = CMeshKeyFrame_readUI8(this, data, &at);
    v40 = CMeshKeyFrame_readUI8(this, data, &at);
    scale = CMeshKeyFrame_readUI32(this, data, &at);
    s32 name_length = CMeshKeyFrame_readUI32(this, data, &at);
    s32 folder_length = _PStrLen(folder);
    PAppearance3D *appearance;
    u8 *material;
    s32 c;
    u16 f;
    s32 i;
    u16 frame;
    u8 j;
    PVertices3D *vertices;
    char texture_name[128];
    _PStrCpy(texture_name, folder);
    for (c = 0; c < name_length; c++)
        texture_name[folder_length + c] = CMeshKeyFrame_readUI8(this, data, &at);
    texture_name[folder_length + name_length] = 0;
    _PStrCat(texture_name, ".pvr");

    if (point_count) {
        points = new AttachPoint **[frames];
        for (f = 0; f < frames; f++)
            points[f] = new AttachPoint *[point_count];
    }
    frame_ms = (u32)frame_time / frames;
    if (streams & 1)
        positions = new void *[frames];
    else
        positions = new void *[1];
    if (streams & 2)
        texcoords = new void *[frames];
    else
        texcoords = new void *[1];
    if (streams & 4)
        colours = new void *[frames];
    else
        colours = new void *[1];
    mesh = new PMesh3D(textures);
    box = new PAABB3;
    box->Zero();

    appearance = (PAppearance3D *)new u8[sizeof(PAppearance3D)];
    material = new u8[0x48];
    appearance->material = material;
    appearance->flags = 0xbf000;
    if (!own_texture) {
        s32 kind = 0;                           // 1 a building's team texture, 2 a unit's
        for (s32 k = 0; k < 3; k++)
            for (s32 l = 0; l < 4; l++) {
                if (!_PStrCmp(g_TeamTextureNamesBuildings[k][l], texture_name))
                    kind = 1;
                else if (!_PStrCmp(g_TeamTextureNamesUnits[k][l], texture_name))
                    kind = 2;
                else
                    continue;
                k = 3;
                break;
            }
        if (kind == 0) {
            s32 texture;
            for (i = 0; i < 4; i++)
                for (s32 l = 0; l < 2; l++)
                    if (!_PStrCmp(g_SeasonTexturePairs[i][l], texture_name)) {
                        texture = 0;
                        Level_LoadTexture(g_SeasonTexturePairs[i][g_CurrentLevelInfo->winter != 0], &texture);
                        goto searched;
                    }
        searched:
            if (i != 4) {
                appearance->texture = texture;
            } else {
                texture = 0;
                Level_LoadTexture(texture_name, &texture);
                appearance->texture = texture;
            }
        } else if (kind == 1) {
            appearance->texture = 0;            // the team's texture is put on by the instance
        } else {
            appearance->texture = 0;
        }
    } else {
        s32 texture = 0;
        Level_LoadTexture(texture_name, &texture);
        appearance->texture = texture;
    }
    mesh->SetAppearances(appearance, 1);
    mesh->v16 = 0;
    mesh->SetMaterials(material, 1);

    vertices = new PVertices3D;
    vertices->colours = 0;
    vertices->normals = 0;
    vertices->texcoords = 0;
    vertices->v18 = 1;
    vertices->v14 = 0x3a;
    vertices->indices = new PIndexArray3D *[1];
    vertices->indices[0] = readIndexBuffer(data, &at);
    if (CMeshKeyFrame_readUI8(this, data, &at))
        vertices->normals = readVertexArray(data, &at);

    for (frame = 0; frame < frames; frame++) {
        if ((streams & 4) || frame == 0) {
            if (CMeshKeyFrame_readUI8(this, data, &at))
                colours[frame] = readVertexArray(data, &at);
            else
                colours[frame] = 0;
        }
        if ((streams & 1) || frame == 0) {
            positions[frame] = readVertexArray(data, &at);
            if (frame == 0) {
                if (shared) {
                    centre_x = shared->centre_x;
                    centre_z = shared->centre_z;
                } else {
                    CMeshKeyFrame_ComputePivot(this);
                }
            }
        }
        if ((streams & 2) || frame == 0) {
            if (CMeshKeyFrame_readUI8(this, data, &at))
                texcoords[frame] = readVertexArray(data, &at);
            else
                texcoords[frame] = 0;
        }
        if (point_count) {
            for (j = 0; j < point_count; j++) {
                s32 x = CMeshKeyFrame_readUI32(this, data, &at);
                s32 y = CMeshKeyFrame_readUI32(this, data, &at);
                s32 z = CMeshKeyFrame_readUI32(this, data, &at);
                points[frame][j] = new AttachPoint;
                points[frame][j]->at = new PVector3;
                PVector3 *to = points[frame][j]->at;
                to->x = x;
                to->y = y;
                to->z = z;
                points[frame][j]->flags = 1;
            }
        }
        if ((streams & 1) || frame == 0)
            CMeshKeyFrame_ScaleVertexBuffer(this, scale_by, frame, point_count != 0, shared, centre, angle);
    }
    mesh->vertices = vertices;
    matrix_count = 0;
    if (data)
        delete[] data;
}


s32 CMeshKeyFrame::RenderBlendFrame(GLES *gl, u8 frame, s32 alpha)
{
    fixed env[4] = { 0, 0, 0, 0 };
    memcpy(mesh->appearance->material, g_MeshMaterial, sizeof(g_MeshMaterial));
    if (streams & 1)
        mesh->vertices->positions = (PVertexArray3D *)positions[frame];
    else
        mesh->vertices->positions = (PVertexArray3D *)positions[0];
    if (streams & 2)
        mesh->vertices->texcoords = (PVertexArray3D *)texcoords[frame];
    else
        mesh->vertices->texcoords = (PVertexArray3D *)texcoords[0];
    if (streams & 4)
        mesh->vertices->colours = (PVertexArray3D *)colours[frame];
    else
        mesh->vertices->colours = (PVertexArray3D *)colours[0];
    PVertexArray3D *saved = mesh->vertices->colours;
    if (saved)
        mesh->vertices->colours = 0;
    gl->glColor4x(0, 0, 0, alpha);
    env[3] = alpha;
    gl->glTexEnvx(0x2300, 0x2200, 0xbe2);
    gl->glTexEnvx(0x2300, 0x2201, (s32)env);
    gl->glBlendFunc(0x302, 0x303);
    gl->glDisable(0xb44);
    if (GetTexture()) {
        for (s32 i = 0; i < 4; i++) {
            if (GetTexture() == g_SmeTeamTextureTableB[0][i]) {
                SetTexture(g_SmeTeamTextureTableB[0][0], false);
                break;
            }
        }
    }
    s32 count = mesh->Draw(gl);
    if (saved)
        mesh->vertices->colours = saved;
    gl->glEnable(0xb44);
    return count;
}

s32 CMeshKeyFrame::RenderFrame(GLES *gl, u16 frame, s32 mode)
{
    if (frame >= frames)
        frame = frames - 1;
    memcpy(mesh->appearance->material, g_MeshMaterial, sizeof(g_MeshMaterial));
    if (streams & 1)
        mesh->vertices->positions = (PVertexArray3D *)positions[frame];
    else
        mesh->vertices->positions = (PVertexArray3D *)positions[0];
    if (streams & 2)
        mesh->vertices->texcoords = (PVertexArray3D *)texcoords[frame];
    else
        mesh->vertices->texcoords = (PVertexArray3D *)texcoords[0];
    if (streams & 4)
        mesh->vertices->colours = (PVertexArray3D *)colours[frame];
    else
        mesh->vertices->colours = (PVertexArray3D *)colours[0];
    if (!mesh->vertices->colours)
        gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
    else
        gl->glTexEnvx(0x2300, 0x2200, g_DbgMeshColourModulate ? 0x2100 : 0x104);
    if (g_DbgDrawMeshBoxes) {
        if (box)
            box->Render(gl);
        return 0;
    }
    return mesh->Draw(gl);
}

fixed CMeshKeyFrame::GetScale()
{
    return FIXED(1);
}

s32 CMeshKeyFrame::GetCollisionBox()
{
    return (s32)box;
}

s32 CMeshKeyFrame::GetTransformationNumber()
{
    return matrix_count;
}

s32 CMeshKeyFrame::GetTexture()
{
    return mesh->appearance->texture;
}

void CMeshKeyFrame::SetTexture(s32 texture, bool all)
{
    mesh->appearance->texture = texture;
}
