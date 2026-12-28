// The .sme model: a list of parts, each with its own strip of triangles, frames and matrices.
#include "level.h"
#include "game.h"
#include "gles.h"
#include "mesh.h"
#include "pfile.h"
#include "terrain.h"
#include "vector_inline.h"

u32 CMeshKeyFrame_readUI32(CMeshKeyFrame *model, const u8 *data, s32 *at);
u8 CMeshKeyFrame_readUI8(CMeshKeyFrame *model, const u8 *data, s32 *at);
u16 CMeshKeyFrame_readUI16(CMeshKeyFrame *model, const u8 *data, s32 *at);
u32 CMeshKeyFrame_GetHookType(CMeshKeyFrame *model, const s8 *name);
extern const char *const g_TeamTextureNamesBuildings[3][4], *const g_TeamTextureNamesUnits[3][4];
extern const char *const g_SeasonTexturePairs[4][2];
extern s32 g_EffectsTexture, g_RisingSunEffectsTexture;
extern "C" s32 _PStrCmp(const char *a, const char *b) __attribute__((pure));
extern "C" s32 _PStrLen(const char *text);
s32 g_SmeStripSwapCount;

enum { SME_POSITIONS = 1, SME_TEXCOORDS, SME_COLOURS, SME_INDICES, SME_OBJECT, SME_MATRICES, SME_POINT };

static inline s32 IsSmeTeamTexture(s32 texture)
{
    s32 found = 0;
    for (s32 i = 0; i < 3 && !found; i++)
        for (s32 j = 0; j < 4 && !found; j++)
            if (texture == g_SmeTeamTextureTableB[i][j] || texture == g_SmeTeamTextureTableA[i][j])
                found = 1;
    return found;
}

// Meant to bring a triangle that shares a corner with this one, better two, right behind it. most starts at the
// largest number there is, so nothing is ever moved.
void CMeshKeyFrame_3DS::ReorderTriangleStrips()
{
    s32 count = objects->getLength();
    for (s32 k = 0; k < count; k++) {
        SmeObject *object = (*objects)[k];
        s16 *indices = (s16 *)object->indices;
        for (u32 i = 0; i < object->index_count; i += 3) {
            u32 shared, most = -1, best = -1;
            for (u32 j = i + 6; j < object->index_count; j += 3) {
                shared = 0;
                if (indices[i] == indices[j] || indices[i] == indices[j + 1] || indices[i] == indices[j + 2])
                    shared++;
                if (indices[i + 1] == indices[j] || indices[i + 1] == indices[j + 1] || indices[i + 1] == indices[j + 2])
                    shared++;
                if (indices[i + 2] == indices[j] || indices[i + 2] == indices[j + 1] || indices[i + 2] == indices[j + 2])
                    shared++;
                if (shared > most) {
                    if (shared > 1) {
                        best = j;
                        break;
                    }
                    most = shared;
                    best = j;
                }
            }
            s32 other = best;
            if (other != -1) {
                s16 a = indices[other];
                indices[other] = indices[i + 3];
                indices[i + 3] = a;
                s16 b = indices[other + 1];
                indices[other + 1] = indices[i + 4];
                indices[i + 4] = b;
                s16 c = indices[other + 2];
                indices[other + 2] = indices[i + 5];
                indices[i + 5] = c;
                g_SmeStripSwapCount++;
            }
        }
    }
}

s32 CMeshKeyFrame_3DS::RenderBlendFrame(GLES *gl, u8 frame, s32 alpha)
{
    ghost_alpha = alpha;
    return RenderFrame(gl, frame, 2);
}

s32 CMeshKeyFrame_3DS::FindMeshIndex(s32 id)
{
    for (s32 i = 0; i < objects->getLength(); i++)
        if ((*objects)[i]->id == id)
            return i;
    return -1;
}

struct SmeColor { u8 r, g, b, a; };
struct SmePair { s32 first, second; };

char *CMeshKeyFrame_3DS_GetStringFromSme(CMeshKeyFrame_3DS *model, const u8 *data, s32 *at)
{
    u8 length = CMeshKeyFrame_readUI8(model, data, at);
    char *text = new char[length + 1];
    for (s32 i = 0; i != length; i++) text[i] = CMeshKeyFrame_readUI8(model, data, at);
    text[length] = 0;
    return text;
}

u8 *CMeshKeyFrame_3DS_readColorBuffer(CMeshKeyFrame_3DS *model, const u8 *data, s32 *at, u32 size)
{
    SmeColor *colors = 0;
    s32 count = size / 3;
    if (count > 0) {
        colors = new SmeColor[count];
        u8 *to = (u8 *)colors;
        for (s32 i = 0; i < count; i++) {
            u8 r = CMeshKeyFrame_readUI8(model, data, at);
            u8 g = CMeshKeyFrame_readUI8(model, data, at);
            u8 b = CMeshKeyFrame_readUI8(model, data, at);
            *to++ = r;
            *to++ = g;
            *to++ = b;
            *to++ = 255;
        }
    }
    return (u8 *)colors;
}

PVector3 *CMeshKeyFrame_3DS_readVertexBuffer(CMeshKeyFrame_3DS *model, const u8 *data, s32 *at, u32 size)
{
    PVector3 *points = 0;
    s32 count = size / 12;
    if (count > 0) {
        points = new PVector3[count];
        for (s32 i = 0; i < count; i++) {
            s32 x = CMeshKeyFrame_readUI32(model, data, at);
            s32 y = CMeshKeyFrame_readUI32(model, data, at);
            s32 z = CMeshKeyFrame_readUI32(model, data, at);
            points[i].x = FixDiv(x, FIXED(10));
            points[i].y = FixDiv(y, FIXED(10));
            points[i].z = FixDiv(z, FIXED(10));
        }
    }
    return points;
}

fixed *CMeshKeyFrame_3DS_readTextureBuffer(CMeshKeyFrame_3DS *model, const u8 *data, s32 *at, u32 size)
{
    s32 count = size >> 3;
    SmePair *pairs = 0;
    if (count > 0) {
        pairs = new SmePair[count];
        for (s32 i = 0; i < count; i++) {
            s32 first = CMeshKeyFrame_readUI32(model, data, at);
            s32 second = CMeshKeyFrame_readUI32(model, data, at);
            pairs[i].first = first;
            pairs[i].second = second;
        }
    }
    return (fixed *)pairs;
}

SmePositions *CMeshKeyFrame_3DS::readHookAnim(const u8 *data, s32 *at, s32 size)
{
    SmePositions *point = new SmePositions;
    point->data = (u8 *)CMeshKeyFrame_3DS_GetStringFromSme(this, data, at);
    s32 count = (size - _PStrLen((const char *)point->data) - 1) / 12u;
    for (s32 i = 0; i < count; i++) {
        s32 x = CMeshKeyFrame_readUI32(this, data, at);
        s32 y = CMeshKeyFrame_readUI32(this, data, at);
        s32 z = CMeshKeyFrame_readUI32(this, data, at);
        x = FixDiv(x, FIXED(10));
        y = FixDiv(y, FIXED(10));
        z = FixDiv(z, FIXED(10));
        PVector3 *to = new PVector3(x, y, z);
        point->list->Push(to);
    }
    return point;
}

u16 *CMeshKeyFrame_3DS_readIndexBuffer(CMeshKeyFrame_3DS *model, const u8 *data, s32 *at, u32 size)
{
    s32 count = size >> 1;
    u16 *values = 0;
    if (count > 0) {
        values = new u16[count];
        for (s32 i = 0; i < count; i++) values[i] = CMeshKeyFrame_readUI16(model, data, at);
    }
    return values;
}

CMeshKeyFrame_3DS::~CMeshKeyFrame_3DS()
{
    for (s32 i = 0; i < objects->getLength(); i++) {
        SmeObject *object = objects->items[i];
        if (object) {
            object->Free();
            delete object;
        }
    }
    if (objects) {
        delete objects;
        objects = 0;
    }
}

void CMeshKeyFrame_3DS::SetTexture(s32 texture, bool all)
{
    for (s32 i = 0; i < objects->getLength(); i++) {
        SmeObject *object = (*objects)[i];
        s32 team = object->texture == 0 ? 1 : IsSmeTeamTexture(object->texture);
        if (all || team)
            object->texture = texture;
    }
}

s32 CMeshKeyFrame_3DS::RenderFrame(GLES *gl, u16 frame, s32 mode)
{
    if (frame >= frames)
        frame = frames - 1;
    s32 position_frame = streams & 1 ? frame : 0;
    s32 colour_frame = streams & 4 ? frame : 0;
    s32 texcoord_frame = streams & 2 ? frame : 0;
    s32 matrix_frame = streams & 8 ? frame : 0;
    if (streams & 0x10)
        colour_frame = 0;
    s32 count = objects->getLength();
    for (s32 i = 0; i < count; i++) {
        SmeObject *object = (*objects)[i];
        PVector3 *vertices = (*object->positions)[position_frame];
        u16 *indices = object->indices;
        fixed *texcoords = (*object->texcoords)[texcoord_frame];
        u8 *colours = (*object->colours)[colour_frame];
        gl->glPushMatrix();
        scale_matrix.MultiplyGL(gl);
        if (matrix_count)
            (*object->matrices)[matrix_frame]->MultiplyGL(gl);
        gl->glPushState();
        gl->glShadeModel(0x1d01);
        gl->glFrontFace(0x901);
        gl->glEnableClientState(0x8074);
        gl->glEnable(0xb44);
        gl->glEnable(0xc50);
        gl->glDisable(0xbc0);
        gl->glEnable(0x1d01);
        gl->glEnable(0xbe2);
        if (mode == 1) {
            gl->glDisable(0xb71);
            gl->glBlendFunc(0x306, 0);
        } else {
            gl->glEnable(0xbc0);
            gl->glAlphaFuncx(0x204, 0x3333);
            gl->glBlendFunc(0x302, 0x303);
            gl->glEnable(0xb71);
        }
        if (object->no_depth_test)
            gl->glDisable(0xb71);
        gl->glClientActiveTexture(0x84c0);
        gl->glEnableClientState(0x8078);
        gl->glActiveTexture(0x84c0);
        CSceneManager::GetInstance()->textures->SetTexture(object->texture);
        gl->glEnable(0xde1);
        gl->glTexEnvx(0x2300, 0x2200, 0x2100);
        gl->glTexCoordPointer(2, 0x140c, 0, texcoords);
        gl->glEnableClientState(0x8076);
        gl->glColorPointer(4, 0x1401, 0, colours);
        if (mode == 2) {
            s32 colour[4] = {0, 0, 0, 0};
            gl->glColor4x(0, 0, 0, ghost_alpha);
            colour[3] = ghost_alpha;
            gl->glTexEnvx(0x2300, 0x2200, 0x1e01);
            gl->glTexEnvx(0x2300, 0x2201, (s32)colour);   // the array call was meant: this one takes a number
            gl->glDisable(0xb44);
        }
        gl->glVertexPointer(3, 0x140c, 0, vertices);
        gl->glDrawElements(4, object->index_count, 0x1403, indices);
        gl->glPopState();
        gl->glFrontFace(0x900);
        gl->glPopMatrix();
    }
    return 0;
}

// The file is a row of chunks: a kind, a length and the part it belongs to.
CMeshKeyFrame_3DS::CMeshKeyFrame_3DS(const char *folder, const char *file, float size, s32 frame_time, bool a, bool own_texture)
{
    char path[128], texture_name[128];
    _PStrCpy(path, folder);
    _PStrCat(path, file);
    points = 0;
    SmePositions *hook;
    u8 *data;
    PFile *stream = new PFile;
    stream->Open(path, 1);
    u32 length = stream->length();
    data = new u8[length];
    stream->Read(data, length);
    stream->Close();
    delete stream;

    s32 at = 0;
    streams = 0;
    objects = new CAutoVec<SmeObject *>(16, 16);
    CAutoVec<SmePositions *> hooks(16, 16);
    float by = 1.0f / size;
    scale = FIXED(by);
    scale_matrix.SetupScale(FIXED(by), FIXED(by), FIXED(by));
    CSceneManager::GetInstance();
    while (at < length) {
        u8 kind = CMeshKeyFrame_readUI8(this, data, &at);
        u32 chunk = CMeshKeyFrame_readUI32(this, data, &at);
        s32 id = CMeshKeyFrame_readUI32(this, data, &at);
        chunk -= 4;
        switch (kind) {
        case SME_OBJECT:
            if (FindMeshIndex(id) == -1) {
                SmeObject *object = new SmeObject;
                object->id = id;
                objects->Push(object);
                char *name = CMeshKeyFrame_3DS_GetStringFromSme(this, data, &at);
                _PSprintf(texture_name, "Meshes/%s.pvr", name);
                s32 team = 0, load = 1;
                for (s32 k = 0; load && k < 3; k++) {
                    for (s32 j = 0; j < 4; j++) {
                        if (!_PStrCmp(g_TeamTextureNamesBuildings[k][j], texture_name)) {
                            load = 0;
                            team = 1;
                            j = 4;
                            k = 3;
                        } else if (!_PStrCmp(g_TeamTextureNamesUnits[k][j], texture_name)) {
                            load = 0;
                            team = 1;
                            j = 4;
                            k = 3;
                        }
                    }
                }
                s32 texture;
                if (!own_texture) {
                    s32 i;
                    if (team) {
                        object->texture = 0;            // the team's texture is put on by the instance
                        if (load)
                            goto season;
                    } else {
                    season:
                        for (i = 0; i < 4; i++)
                            for (s32 l = 0; l < 2; l++)
                                if (!_PStrCmp(g_SeasonTexturePairs[i][l], texture_name)) {
                                    texture = 0;
                                    Level_LoadTexture(g_SeasonTexturePairs[i][g_CurrentLevelInfo->winter != 0], &texture);
                                    goto searched;
                                }
                    searched:
                        if (i != 4) {
                            object->texture = texture;
                        } else {
                            texture = 0;
                            Level_LoadTexture(texture_name, &texture);
                            object->texture = texture;
                        }
                    }
                } else {
                    texture = 0;
                    Level_LoadTexture(texture_name, &texture);
                    object->texture = texture;
                }
                if (a && (object->texture == g_EffectsTexture || object->texture == g_RisingSunEffectsTexture))
                    object->no_depth_test = 1;
                delete[] name;
            }
            break;
        case SME_POSITIONS: {
            s32 i = FindMeshIndex(id);
            if (i == -1)
                at += chunk;
            else {
                SmeObject *object = (*objects)[i];
                object->positions->Push(CMeshKeyFrame_3DS_readVertexBuffer(this, data, &at, chunk));
                object->vertex_count = chunk / 12;
            }
            break;
        }
        case SME_INDICES: {
            s32 i = FindMeshIndex(id);
            if (i == -1)
                at += chunk;
            else {
                SmeObject *object = (*objects)[i];
                object->indices = CMeshKeyFrame_3DS_readIndexBuffer(this, data, &at, chunk);
                object->index_count = chunk / 2;
            }
            break;
        }
        case SME_COLOURS: {
            s32 i = FindMeshIndex(id);
            if (i == -1)
                at += chunk;
            else {
                (*objects)[i]->colours->Push(CMeshKeyFrame_3DS_readColorBuffer(this, data, &at, chunk));
            }
            break;
        }
        case SME_TEXCOORDS: {
            s32 i = FindMeshIndex(id);
            if (i == -1)
                at += chunk;
            else {
                (*objects)[i]->texcoords->Push(CMeshKeyFrame_3DS_readTextureBuffer(this, data, &at, chunk));
            }
            break;
        }
        case SME_MATRICES: {
            s32 i = FindMeshIndex(id);
            if (i == -1) {
                at += chunk;
            } else {
                matrix_count = chunk / 48;
                if (matrix_count > 0) {
                    SmeObject *object = (*objects)[i];
                    for (s32 k = 0; k < matrix_count; k++) {
                        PMatrix3D *matrix = new PMatrix3D;
                        for (s32 column = 0; column < 4; column++)
                            for (s32 row = 0; row < 3; row++) {
                                matrix->m[row][column] = CMeshKeyFrame_readUI32(this, data, &at);
                                if (column == 3)
                                    matrix->m[row][3] = FixDiv(matrix->m[row][3], FIXED(10));
                            }
                        object->matrices->Push(matrix);
                    }
                }
            }
            break;
        }
        case SME_POINT:
            hooks.Push(readHookAnim(data, &at, chunk));
            break;
        default:
            at += chunk;
        }
    }

    // The last part that has more than one frame decides how many the model has.
    for (s32 i = 0; i < objects->getLength(); i++) {
        SmeObject *object = (*objects)[i];
        frames = 1;
        if (object->positions->getLength() > 1) {
            streams |= 1;
            frames = object->positions->getLength();
        }
        if (object->colours->getLength() > 1) {
            streams |= 4;
            frames = object->colours->getLength();
        } else if (object->colours->getLength() == 0) {
            streams |= 0x10;
            if (object->vertex_count) {
                u8 *white = new u8[object->vertex_count * 4];
                PMemSet(white, 0xff, object->vertex_count * 4);
                object->colours->Push(white);
            }
        }
        if (object->texcoords->getLength() > 1) {
            streams |= 2;
            frames = object->texcoords->getLength();
        }
    }
    if (matrix_count > 0) {
        streams |= 8;
        frames = matrix_count;
    }
    box = new PAABB3;
    box->Zero();
    for (s32 i = 0; i < objects->getLength(); i++) {
        PMatrix3D *matrix = 0;
        if (streams & 8)
            matrix = (*(*objects)[i]->matrices)[0];
        PVector3 *vertices = (*(*objects)[i]->positions)[0];
        s32 count = (*objects)[i]->vertex_count;
        for (s32 j = 0; j < count; j++) {
            PVector3 v = vertices[j];
            if (streams & 8) {
                PVector3 moved;
                PMatrix3D_TransformPointAffine(matrix, &moved, &v);
                v = moved;
            }
            PAABB3_Add(box, v.x, v.y, v.z);
        }
    }
    PAABB3_Scale(box, FIXED(by));
    v40 = 1;
    frame_ms = frame_time / frames;
    delete[] data;
    point_count = hooks.getLength();
    points = new AttachPoint **[frames];
    for (s32 i = 0; i < frames; i++) {
        points[i] = new AttachPoint *[point_count];
        for (s32 j = 0; j < point_count; j++) {
            points[i][j] = new AttachPoint;
            points[i][j]->at = (*hooks[j]->list)[i];
            points[i][j]->at->x = FixMul(points[i][j]->at->x, FIXED(by));
            points[i][j]->at->y = FixMul(points[i][j]->at->y, FIXED(by));
            points[i][j]->at->z = FixMul(points[i][j]->at->z, FIXED(by));
            points[i][j]->flags = CMeshKeyFrame_GetHookType(this, (const s8 *)hooks[j]->data);
        }
    }
    for (s32 i = 0; i < point_count; i++) {
        hook = hooks[i];
        if (hook) {
            hook->Free();
            delete hook;
            hooks[i] = 0;
        }
    }
    ReorderTriangleStrips();
}

void PAABB3_Scale(PAABB3 *box, fixed scale)
{
    box->min.x = FixMul(box->min.x, scale);
    box->min.y = FixMul(box->min.y, scale);
    box->min.z = FixMul(box->min.z, scale);
    box->max.x = FixMul(box->max.x, scale);
    box->max.y = FixMul(box->max.y, scale);
    box->max.z = FixMul(box->max.z, scale);
}

fixed CMeshKeyFrame_3DS::GetScale()
{
    return scale;
}

struct SHookAnim;
struct SMesh;
template void CAutoVec<SHookAnim *>::Clear();
template void CAutoVec<SMesh *>::Clear();
template void CAutoVec<PMatrix3D *>::Clear();
template void CAutoVec<u8 *>::Clear();
template void CAutoVec<s32 *>::Clear();
template void CAutoVec<PVector3 *>::Clear();

s32 CMeshKeyFrame_3DS::GetTexture()
{
    return (*objects)[0]->texture;
}
