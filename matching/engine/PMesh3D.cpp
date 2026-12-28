#include "pmesh3d.h"

PMesh3D::PMesh3D(PTextureManager *textures)
    : appearanceCount(0), appearanceBase(0), materialCount(0), shown(0), data(0), appearances(0), materials(0), textures(textures)
{
    flags |= 0x10;
}

PMesh3D::MeshData *PMesh3D::AllocMeshData() const
{
    MeshData *data = new MeshData;
    if (data)
        PMemSet(data, 0, sizeof *data);
    return data;
}

PMesh3D::MeshData *PMesh3D::CloneMeshData(MeshData *from) const
{
    MeshData *copy = AllocMeshData();
    if (copy && !CopyMeshData(copy, from)) {
        ((PMesh3D *)this)->FreeResources(copy);
        copy = 0;
    }
    return copy;
}

s32 PMesh3D::CopyMeshData(MeshData *to, MeshData *from) const
{
    to->count = from->count;
    to->lists = from->lists;
    to->vertices = from->vertices;
    to->coords = from->coords;
    to->normals = from->normals;
    to->colors = from->colors;
    return 1;
}

s32 PMesh3D::CopyData(PMesh3D *from, bool children)
{
    if (data) {
        FreeResources(data);
        data = 0;
    }
    if (!PHierarchyNode::CopyData(from, children))
        return 0;
    MeshData *source = from->shown ? from->shown : from->data;
    if (source) {
        shown = data = from->CloneMeshData(source);
        if (!data)
            return 0;
    }
    appearanceCount = from->appearanceCount;
    appearanceBase = from->appearanceBase;
    materialCount = from->materialCount;
    appearances = from->appearances;
    materials = from->materials;
    textures = from->textures;
    return 1;
}

void PMesh3D::FreeResources(MeshData *data)
{
    if (!data)
        return;
    if (data->owns & MeshData::OWN_TEXTURES) {
        if (textures) {
            for (s32 i = 0; i < appearanceCount; i++) {
                if (appearances[i].texture) {
                    if (!(appearances[i].flags & 0x80000000))
                        textures->FreeTexture(appearances[i].texture);
                    appearances[i].texture = 0;
                }
            }
        } else {
            for (s32 i = 0; i < appearanceCount; i++)
                appearances[i].texture = 0;
        }
    }
    if (data->owns & MeshData::OWN_APPEARANCES) {
        delete[] appearances;
        appearances = 0;
        appearanceCount = 0;
    } else if ((data == this->data && !shown) || (data == shown && !this->data)) {
        appearances = 0;
        appearanceCount = 0;
    }
    if (data->owns & MeshData::OWN_MATERIALS) {
        delete[] materials;
        materials = 0;
        materialCount = 0;
    } else if ((data == this->data && !shown) || (data == shown && !this->data)) {
        materials = 0;
        materialCount = 0;
    }
    if ((data->owns & MeshData::OWN_LISTS) && data->lists) {
        if ((void *)data->lists[0] != (void *)(data->lists + data->count)) {
            for (s32 i = 0; i < data->count; i++)
                delete[] (u8 *)data->lists[i];
        }
        delete[] data->lists;
    }
    if (data->owns & MeshData::OWN_COORDS)
        delete[] (u8 *)data->coords;
    if (data->owns & MeshData::OWN_NORMALS)
        delete[] (u8 *)data->normals;
    if (data->owns & MeshData::OWN_COLORS)
        delete[] (u8 *)data->colors;
    if (data->owns & MeshData::OWN_VERTICES)
        delete[] (u8 *)data->vertices;
    if (data->owns & 0x80000000) {
        appearances = 0;
        appearanceCount = 0;
        materials = 0;
        materialCount = 0;
    }
    delete data;
}

PMesh3D::~PMesh3D()
{
    if (data) {
        FreeResources(data);
        if (shown == data)
            shown = 0;
        data = 0;
    }
    if (shown)
        FreeResources(shown);
}

void PMesh3D::FreeResources()
{
    if (data) {
        FreeResources(data);
        if (shown == data)
            shown = 0;
        data = 0;
    }
    if (shown) {
        FreeResources(shown);
        shown = 0;
    }
}

PMaterial3D *PMesh3D::SetMaterials(PMaterial3D *materials, s32 count)
{
    PMaterial3D *before = this->materials;
    this->materials = materials;
    materialCount = count;
    return before;
}

PAppearance3D *PMesh3D::SetAppearances(PAppearance3D *appearances, s32 count)
{
    PAppearance3D *before = this->appearances;
    this->appearances = appearances;
    appearanceCount = count;
    return before;
}

PHierarchyNode *PMesh3D::Clone(bool children)
{
    PMesh3D *copy = new PMesh3D(textures);
    if (!copy || !copy->CopyData(this, children)) {
        delete copy;
        return 0;
    }
    return copy;
}

s32 PMesh3D::Render(GLES *gl, PRenderState3D &now) const
{
    setup_lists(gl);
    s32 appearance = 0, triangles = 0;
    for (s32 i = 0; i < shown->count; i++) {
        const List *list = shown->lists[i];
        if (list->hidden >= 0) {
            if (list->appearance && appearance != list->appearance) {
                appearance = list->appearance;
                appearances[appearance + appearanceBase - 1].Update(gl, now, textures);
            }
            u32 mode = list->mode;
            s32 count = list->count;
            triangles += mode == 4 ? (u32)count / 3 : count - 2;
            gl->glDrawElements(mode, count, list->type, (const u8 *)(list + 1) + list->offset);
        }
    }
    return triangles;
}

s32 PMesh3D::Render(GLES *gl) const
{
    setup_lists(gl);
    s32 appearance = 0, triangles = 0;
    for (s32 i = 0; i < shown->count; i++) {
        const List *list = shown->lists[i];
        if (list->hidden >= 0) {
            if (list->appearance && appearance != list->appearance) {
                appearance = list->appearance;
                appearances[appearance + appearanceBase - 1].Set(gl, textures);
            }
            u32 mode = list->mode;
            s32 count = list->count;
            triangles += mode == 4 ? (u32)count / 3 : count - 2;
            gl->glDrawElements(mode, count, list->type, (const u8 *)(list + 1) + list->offset);
        }
    }
    return triangles;
}

inline void PMesh3D::setup_lists(GLES *gl) const
{
    const PVertexArray3D *array = shown->vertices;
    gl->glVertexPointer(array->size, array->type, 0, array->Data());
    gl->glEnableClientState(GL_VERTEX_ARRAY);
    array = shown->coords;
    if (array) {
        gl->glTexCoordPointer(array->size, array->type, 0, array->Data());
        gl->glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    } else
        gl->glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    array = shown->colors;
    if (array) {
        gl->glColorPointer(array->size, array->type, 0, array->Data());
        gl->glEnableClientState(GL_COLOR_ARRAY);
    } else
        gl->glDisableClientState(GL_COLOR_ARRAY);
    array = shown->normals;
    if (array) {
        gl->glNormalPointer(array->type, 0, array->Data());
        gl->glEnableClientState(GL_NORMAL_ARRAY);
    } else
        gl->glDisableClientState(GL_NORMAL_ARRAY);
}

s32 PMesh3D::HandleChunk(PIFFReader &reader, u32 id, u32 size, PMeshLoaderOptions &options)
{
    PMesh3DLoader *loader = options.loaders;
    while (1) {
        if (!loader)
            break;
        s32 result = loader->HandleChunk(this, reader, id, size, options);
        if (result >= 0)
            return result;
        loader = loader->next;
    }
    if (id == 'MROF')
        reader.SkipForm();
    return 1;
}
