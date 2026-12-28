#include "expansion.h"

u16 Crc16_Update(const void *data, s32 size, u16 crc);
static inline void Get(CStream *stream, void *to, s32 size) { stream->Read(to, size); }
class CTextureManager {
public:
    virtual void v00(); virtual void v04();
    virtual s32 GetTexture(const char *name, s32 flags, s32 a);                     // vt+0x08
};
extern const char *g_DecalTextureNames[];
extern const PMatrix3D IDENTITY;
void Instance_SetMesh(CMeshKeyFrameAnimation *instance, s32 mesh, s32 a, s32 b);
void CMeshKeyFrameAnimation_YDefaultRotate(CMeshKeyFrameAnimation *instance, fixed angle);

struct ModelMatrices { u8 pad_0[0xdc]; PMatrix3D matrix, turned, rest; };

void CExpansionPoint::LoadFromFile(CStream *stream)
{
    CDecorator::LoadFromFile(stream);
    s32 size = 0;
    u8 buffer[4096];
    Get(stream, &size, 4);
    u8 *at = buffer;
    Get(stream, at, size);
    PMemCopy(&value, at, sizeof value); at += sizeof value;
    PMemCopy(&selected, at, 1); at += 1;
    PMemCopy(&taken, at, 1);
}

u16 CExpansionPoint::SaveToFile(CStream *stream, u16 crc)
{
    crc = CDecorator::SaveToFile(stream, crc);
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &value, sizeof value);
    at = (u8 *)PMemCopy(at, &selected, 1);
    at = (u8 *)PMemCopy(at, &taken, 1);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

bool CExpansionPoint::Render()
{
    if (taken)
        return false;
    return CDecorator::Render();
}

void CExpansionPoint::Update(s32 ms)
{
    CEntity::Update(ms);
}

void CExpansionPoint::Load2(CStream *stream)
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
    Get(stream, &value, 4);
    destructible = breakable != 0;
    if (mesh != -1) {
        Instance_SetMesh(body, mesh, -1, 0);
        if (prop_angle != 0) {
            CMeshKeyFrameAnimation_YDefaultRotate(body, prop_angle);
            ModelMatrices *model = (ModelMatrices *)body;
            model->matrix = model->turned;
            model->rest = IDENTITY;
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

CExpansionPoint::~CExpansionPoint()
{
}

CExpansionPoint::CExpansionPoint()
{
    value = 0;
    selected = 0;
    taken = 0;
    kind = 10;
}
