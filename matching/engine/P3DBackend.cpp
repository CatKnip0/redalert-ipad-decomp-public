#include "p3d.h"

P3DBackend::P3DBackend(P3D *gl, PDisplay *, PDrawableSurface *)
{
    display = (DisplaySize *)&gl->properties;
    noTexture = 0;
    v0c = 0;
    v04 = 0;
    PMemSet(&modelview, 0, 0x2c80);
    this->gl = gl;
    direct = 1;
    v_2e98 = 0;
}

s32 P3DBackend::Init(PDisplay *)
{
    v10 = 1;
    arrayFormats = 4;
    v_27a0 = 0x10000;
    PVertexArray *a = &vertices;
    for (s32 i = 0; i < 4; i++) {
        a[i].size = 4;
        a[i].type = GL_FLOAT;
        a[i].stride = 16;
    }
    normals.size = 3;
    normals.stride = 12;
    color = v_e4c = 0xffffffff;
    height = display->height;
    width = display->width;
    scissorX = 0;
    scissorY = 0;
    scissorHeight = display->height;
    scissorWidth = display->width;
    viewX = 0;
    viewY = 0;
    viewHeight = display->height;
    viewWidth = display->width;
    v0c = 0;
    depthMask = -1;
    v_e54 = 0xffff;
    v_e64 = 0xffff;
    v_e60 = 0;
    shadeModel = GL_SMOOTH;
    texture = textures;
    texture->v0c = 1;
    texture->pixels = &noTexture;
    texture->format = 0x1908;
    texture->type = 0x8034;
    blendMode = 0;
    for (s32 i = 0; i < 8; i++) {
        units[i].envMode = GL_MODULATE;
        units[i].texture = texture;
        units[i].v1c = 0x10000;
    }
    stacks.list[0].items = modelview;
    stacks.list[0].limit = 31;
    gl->CreateIdentityMatrix(modelview[0].m);
    stacks.list[1].items = projection;
    stacks.list[1].limit = 1;
    gl->CreateIdentityMatrix(projection[0].m);
    for (s32 i = 0; i < 8; i++) {
        stacks.list[2 + i].items = textureMatrices[i];
        stacks.list[2 + i].limit = 1;
        gl->CreateIdentityMatrix(textureMatrices[i][0].m);
    }
    ambient = v_2984 = 0xff333333;
    diffuse = 0xffcccccc;
    v_298c = 0;
    v_2990 = 0;
    v_29a0 = 0;
    v_29a4 = 0;
    v_29a8 = 0x10000;
    v_29ac = 0;
    v_3140 = 0x400;
    return 1;
}

P3DBackend::~P3DBackend()
{
    for (s32 i = 0; i < 256; i++) {
        if (textures[i].pixels != &noTexture)
            PFree(textures[i].pixels);
    }
    PFree(v0c);
}

void P3DBackend::Pointer(s32 size, u32 type, s32 stride, const void *data, PVertexArray *array)
{
    if (!stride) {
        if (type == GL_FLOAT || type == GL_FIXED)
            stride = 4;
        else if (type == GL_SHORT)
            stride = 2;
        else
            stride = 1;
        stride *= size;
    }
    array->size = size;
    array->type = type;
    array->stride = stride;
    array->data = data;
}

void P3DBackend::glBlendFunc(s32 from, s32 to)
{
    blendMode = 0;
    if (from == GL_SRC_ALPHA) {
        if (to == GL_ONE_MINUS_SRC_ALPHA)
            blendMode = 1;
        else if (to == GL_ONE)
            blendMode = 2;
    } else if (from == GL_ONE_MINUS_SRC_ALPHA) {
        if (to == GL_SRC_ALPHA)
            blendMode = 1;
    } else if (from == GL_ONE) {
        if (to == GL_ONE)
            blendMode = 4;
    } else if (from == GL_ONE_MINUS_DST_COLOR) {
        if (to == 0)
            blendMode = 8;
        else if (to == GL_SRC_COLOR)
            blendMode = 16;
    }
    blendFrom = from;
    blendTo = to;
}

P3DBackend *P3DBackend::Create(P3D *gl, PDisplay *display, PDrawableSurface *surface)
{
    P3DBackend *state = new P3DBackend(gl, display, surface);
    if (!state)
        return 0;
    if (!state->Init(display)) {
        delete state;
        return 0;
    }
    return state;
}
