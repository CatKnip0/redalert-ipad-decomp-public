// Matching pilot: small reconstructed game functions, compared byte for byte with the original
// (tools/matching). The functions were drawn at random (seed 7) from src/index.tsv, 44 to 140 bytes long.
// Only the class members these functions touch are declared; the rest is padding.
typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef __SIZE_TYPE__ size_t;

extern "C" void PMemCopy(void *dst, const void *src, int n);

struct PVector3 { s32 x, y, z; };

// ---- game/move -------------------------------------------------------------------------------------------------
class CPriorityQueue_CPathfinderNodeFieldsPtr {
public:
    virtual ~CPriorityQueue_CPathfinderNodeFieldsPtr();
    void **items;
    s32 pad_8[3];
    s32 capacity, count, last;
};

CPriorityQueue_CPathfinderNodeFieldsPtr::~CPriorityQueue_CPathfinderNodeFieldsPtr()
{
    if (items)
        delete[] items;
    items = 0;
    capacity = 0;
    count = 0;
    last = 0;
}

// ---- game/entity -----------------------------------------------------------------------------------------------
class CUnit;
class CTerrainEOS { public: void RemUnit(CUnit *unit); };

class CUnit {
public:
    void ResetFOW();
    s32 pad_0[9];
    u32 flags;                      // 0x24
    u8 pad_28[0xba4 - 0x28];
    PVector3 reveal;                // 0xba4
    s32 fog_ms;                     // 0xbb0
    u8 pad_bb4[0xbec - 0xbb4];
    CTerrainEOS *fog_chunk;         // 0xbec
};

void CUnit::ResetFOW()
{
    if (fog_chunk)
        fog_chunk->RemUnit(this);
    fog_chunk = 0;
    reveal.x = -1000 << 16;
    reveal.y = 0;
    reveal.z = -1000 << 16;
    fog_ms = -2000;
    flags &= ~0x10000;
}

class CMeshKeyFrameAnimation { public: bool EndedAnimation(); };

class CBuilding {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c(); virtual void v10();
    virtual void v14(); virtual void v18(); virtual void v1c(); virtual void v20(); virtual void v24();
    virtual void v28(); virtual void v2c(); virtual void v30(); virtual void v34(); virtual void v38();
    virtual void v3c(); virtual void v40(); virtual void v44(); virtual void v48(); virtual void v4c();
    virtual void SetState(s32 status);     // vt+0x50
    void DoActivate();
    u8 pad_4[0xc4 - 4];
    CMeshKeyFrameAnimation *instance_main;  // 0xc4
};

void CBuilding::DoActivate()
{
    if (instance_main->EndedAnimation())
        SetState(1);
}

class CStream {
public:
    virtual void v00(); virtual void v04(); virtual void v08();
    virtual void Read(void *dst, s32 n);    // vt+0x0c
};

class CEntity {
public:
    void LoadFromFile(CStream *stream);
    u8 pad_0[0x174];
};

class CDecorator : public CEntity {
public:
    void LoadFromFile(CStream *stream);
    s16 mesh;                       // 0x174
    s32 fuse_ms;                    // 0x178
};

// Not matched yet: right length, but the arguments of three calls are set up in another order.
void CDecorator::LoadFromFile(CStream *stream)
{
    u8 buffer[4096];
    s32 size;
    CEntity::LoadFromFile(stream);
    size = 0;
    stream->Read(&size, 4);
    stream->Read(buffer, size);
    PMemCopy(&mesh, buffer, 2);
    PMemCopy(&fuse_ms, buffer + 2, 4);
}

// ---- game/script -----------------------------------------------------------------------------------------------
extern s16 *g_ScriptTable[];
s32 Script_GetRegistryValue(void *context, s32 operand);
CEntity *Level_GetEntityById(s32 player, s32 id);
void SetEntityMaxSpeed(CEntity *entity, s32 speed);

s32 ScriptInstructions_ExecSetUnitSpeed(void *context, s32 script, s32 pc)
{
    s16 *code = g_ScriptTable[script];
    pc++;
    s32 id = Script_GetRegistryValue(context, code[pc++]);
    s32 speed = Script_GetRegistryValue(context, code[pc++]);
    SetEntityMaxSpeed(Level_GetEntityById(-1, id), speed);
    return pc;
}

// ---- hud -------------------------------------------------------------------------------------------------------
struct FontHeader { u8 pad_0[2]; s8 line_gap; u8 ascent, descent; };
struct Font { s32 pad_0; FontHeader *header; };
struct FontSet { Font *current; };
struct AppData { u8 pad_0[0x154]; FontSet *fonts; };
struct App { u8 pad_0[0xc]; AppData *data; };
extern App *g_App;

s32 SDKUtils_getLineSize()
{
    FontHeader *h = g_App->data->fonts->current->header;
    return h->descent + h->ascent + h->line_gap;
}

class cHUDButton {
public:
    void MoveTo(s32 new_x, s32 new_y);
    s32 pad_0[2];
    s32 x, y;                       // 0x08
    s32 pad_10[5];
    s32 touch_x0, touch_x1, touch_y0, touch_y1;     // 0x24
};

void cHUDButton::MoveTo(s32 new_x, s32 new_y)
{
    s32 dx = new_x - x;
    s32 dy = new_y - y;
    x = new_x;
    y = new_y;
    touch_x0 += dx;
    touch_x1 += dx;
    touch_y0 += dy;
    touch_y1 += dy;
}

// ---- render ----------------------------------------------------------------------------------------------------
s32 *p_triagle(s32 *v, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2)
{
    v[0] = x0;
    v[1] = y0;
    v[2] = 0x10000;
    v[3] = x1;
    v[4] = y1;
    v[5] = 0x10000;
    v[6] = x2;
    v[7] = y2;
    v[8] = 0x10000;
    return v + 9;
}

class CParticle {
public:
    void CopyFromParticle(CParticle *other);
    PVector3 GetPosition() { return position; }
    PVector3 GetVelocity() { return velocity; }
    PVector3 GetAcceleration() { return acceleration; }
    s32 pad_0;
    PVector3 position, velocity, acceleration;      // 0x04
    s32 life, age, size, colour;                    // 0x28
};

void CParticle::CopyFromParticle(CParticle *other)
{
    position = other->GetPosition();
    velocity = other->GetVelocity();
    acceleration = other->GetAcceleration();
    life = other->life;
    age = other->age;
    size = other->size;
    colour = other->colour;
}

// ---- menu ------------------------------------------------------------------------------------------------------
s16 SDKInputStream_readShort(CStream *stream);

class ComboBox {
public:
    void SetupLayout(CStream *stream);
    s32 pad_0[3];
    s16 w, h;                       // 0x0c
};

void ComboBox::SetupLayout(CStream *stream)
{
    w = SDKInputStream_readShort(stream);
    h = SDKInputStream_readShort(stream);
}

class CBaseMenu {
public:
    CBaseMenu *FindFirstChild(s32 type, s32 id);
    s32 pad_0;
    u8 template_id;                 // 0x04
    u8 pad_5[0x10 - 5];
    u16 item_id;                    // 0x10
    u8 pad_12[0x2c - 0x12];
    CBaseMenu *next;                // 0x2c
    s32 pad_30;
    CBaseMenu *first_child;         // 0x34
};

CBaseMenu *CBaseMenu::FindFirstChild(s32 type, s32 id)
{
    for (CBaseMenu *child = first_child; child; child = child->next)
        if (child->template_id == type && child->item_id == id)
            return child;
    return 0;
}

// ---- app/sdk ---------------------------------------------------------------------------------------------------
u16 CMeshKeyFrame_readUI16(void *a, void *b, void *c);

u16 *CMeshKeyFrame_3DS_readIndexBuffer(void *a, void *b, void *c, u32 size)
{
    s32 n = size >> 1;
    u16 *out = 0;
    if (n > 0) {
        out = new u16[n];
        for (s32 i = 0; i < n; i++)
            out[i] = CMeshKeyFrame_readUI16(a, b, c);
    }
    return out;
}

// ---- audio -----------------------------------------------------------------------------------------------------
struct AudioStreamBasicDescription {
    double mSampleRate;
    u32 mFormatID, mFormatFlags, mBytesPerPacket, mFramesPerPacket, mBytesPerFrame, mChannelsPerFrame, mBitsPerChannel, mReserved;
};
extern "C" s32 AudioQueueAllocateBuffer(void *queue, u32 bytes, void **buffer);

class PCMPlayer {
public:
    void create();
    void NewOutput();
    s32 pad_0;
    AudioStreamBasicDescription format;     // 0x04
    void *queue;                            // 0x2c
    void *buffers[2];                       // 0x30
};

void PCMPlayer::create()
{
    format.mSampleRate = 11025.0;
    format.mFormatID = 'lpcm';
    format.mFormatFlags = 8;
    format.mBytesPerPacket = 1;
    format.mFramesPerPacket = 1;
    format.mBytesPerFrame = 1;
    format.mChannelsPerFrame = 1;
    format.mBitsPerChannel = 8;
    format.mReserved = 0;
    NewOutput();
    AudioQueueAllocateBuffer(queue, 0x800, &buffers[0]);
    AudioQueueAllocateBuffer(queue, 0x800, &buffers[1]);
}

// ---- net -------------------------------------------------------------------------------------------------------
struct NetMessage { u8 type; s32 size; s32 value; };

class CNetSession {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void Send(NetMessage *message, s32 reliable);       // vt+0x10
};

class OnlinePlayer {
public:
    void WriteBuildingSpawn(s32 building);
    u8 pad_0[0x834];
    CNetSession *session;           // 0x834
};

void OnlinePlayer::WriteBuildingSpawn(s32 building)
{
    NetMessage message;
    message.type = 3;
    message.size = 0x1c;
    message.value = building;
    session->Send(&message, 1);
}