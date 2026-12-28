#include "ptexturemanager.h"

#define CHECK(what, line) if (!(what)) PAssert(#what, "/Developer/Private/projects/fuse/3d/texman.cpp", line)

static const u16 _TextureFilters[] = { 0x2600, 0x2601, 0x2700, 0x2701, 0x2702, 0x2703, 0x2601, 0x2601 };
static const u16 _EnvModes[] = { 0x1e01, 0x2101, 0x2100, 0xbe2, 0x104, 0x1e01, 0x1e01 };
static const u16 _Wraps[] = { 0x2901, 0x812f, 0x812f, 0x2901 };
static const u8 _AtcMagic[] = { 2, 0, 0xc4, 0xcc };
static const u8 _PngMagic[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ENV_MODE(flags) ((flags) & 7)
#define WRAP_S(flags) _Wraps[((flags) & 0x18) >> 3]
#define WRAP_T(flags) _Wraps[((flags) & 0x60) >> 5]
#define MIN_FILTER(flags) _TextureFilters[((flags) & 0x380) >> 7]
#define MAG_FILTER(flags) _TextureFilters[((flags) & 0x400) >> 10]

static inline u32 Hash(const char *name)
{
    u32 hash = 0;
    const u8 *p = (const u8 *)name;
    u8 c;
    while ((c = *p++) != 0)
        hash = hash * 67 + c - 113;
    return hash;
}

static inline s32 Begins(const u8 *what, const u8 *with, s32 size)
{
    s32 i;
    for (i = 0; i < size; i++)
        if (what[i] != *with++)
            return 0;
    return i;
}

struct PvrHeader {                      // 0x34
    u32 size;
    u32 height, width;
    s32 levels;
    u32 format;
    s32 dataSize;
    u32 bits;
    u32 red, green, blue, alpha;
    u32 tag;
    u32 surfaces;
};

enum { PVR_4444 = 0x10, PVR_5551, PVR_8888, PVR_565, PVR_555, PVR_888, PVR_I8, PVR_AI88, PVR_PVRTC2, PVR_PVRTC4, PVR_TAG = 0x21525650 };

PTextureManager::PTextureManager(PDisplay *display, GLES *gl)
    : display(display), m_texlist(0), gl(gl), m_count(0), alphaRef(0xc000), defaults(0x4c80)
{
}

PTextureManager::~PTextureManager()
{
    for (s32 i = 0; i < m_count; i++) {
        if (m_texlist[i].users) {
            delete m_texlist[i].surface;
            gl->glDeleteTextures(1, &m_texlist[i].name);
        }
    }
    PFree(m_texlist);
}

s32 PTextureManager::DetectFormat(PStream *from)
{
    union { u8 bytes[8]; u32 size; } head;
    if (from->Read(&head, 8) != 8)
        goto fail;
    from->Seek(-8, 1);
    if (Begins(head.bytes, _PngMagic, sizeof _PngMagic))
        return TEXTURE_PNG;
    s32 same = Begins(head.bytes, _AtcMagic, sizeof _AtcMagic);
    if (same)
        return same;                    // 4, which is TEXTURE_ATC as well
    if (head.size == sizeof(PvrHeader)) {
        PvrHeader pvr;
        if (from->Read(&pvr, sizeof pvr) != sizeof pvr)
            goto fail;
        from->Seek(-(s32)sizeof pvr, 1);
        if (pvr.tag == PVR_TAG)
            goto pvr;
        goto other;
    }
    if (head.size == sizeof(PvrHeader) - 8)
        goto older;
    goto other;
fail:
    return -1;
pvr:
    return TEXTURE_PVR;
older:                                  // the header without its last two fields; two returns, not one label for both
    return TEXTURE_PVR;
other:
    return TEXTURE_OTHER;
}

PSurface *PTextureManager::LoadTexture(const char *name, s32 flags)
{
    s32 how = flags & KEYED ? 0x2080 : 0x80;
    if (!(flags & ALPHA))
        how |= 0x200;
    return PSurface::CreateFromFile(name, how, IMAGE_UNKNOWN);
}

s32 PTextureManager::AppendList()
{
    s32 i;
    for (i = 0; i < m_count; i++)
        if (!m_texlist[i].users)
            break;
    if (i == m_count) {
        if (!(i & 15)) {
            Texture *more = (Texture *)PAllocZ((i + 16) * sizeof(Texture));
            if (!more) {
                _PDebug("ERROR: AppendList failed to allocate memory!\n");
                return -1;
            }
            PMemCopy(more, m_texlist, m_count * sizeof(Texture));
            PFree(m_texlist);
            m_texlist = more;
        }
        i = m_count++;
    }
    return i;
}

s32 PTextureManager::CheckTexList(u32 hash, u32 flags)
{
    for (s32 i = 0; i < m_count; i++) {
        if (m_texlist[i].hash == hash && m_texlist[i].users) {
            if ((flags & 0x9800) == (m_texlist[i].flags & 0x9800)) {
                m_texlist[i].users++;
                return i + 1;
            }
            _PDebug("WARNING: The same texture name hash(%x) has been uploaded with different loading flags. A new texture will be uploaded. New flag(%x) Old flag(%x)\n",
                    hash, flags & 0x9800, m_texlist[i].flags & 0x9800);
        }
    }
    return 0;
}

// The environment is taken without the - 1 of SetTexture and SetActiveTexture.
void PTextureManager::UpdateFlags(s32 id, u32 flags)
{
    CHECK(id >= 1 && id <= m_count, 0x28f);
    id--;
    gl->glBindTexture(GL_TEXTURE_2D, m_texlist[id].name);
    gl->glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, _EnvModes[ENV_MODE(flags)]);
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, WRAP_S(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, WRAP_T(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MIN_FILTER(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MAG_FILTER(flags));
    m_texlist[id].flags = flags;
}

s32 PTextureManager::AddTextureATC(PStream *from, u32 flags, u32 hash)
{
    u32 magic;
    s32 width = 0, height = 0;
    u32 format;
    from->Read(&magic, 4);
    from->Read(&width, 4);
    from->Read(&height, 4);
    from->Seek(16, 1);
    from->Read(&format, 4);
    if (width <= 0 || height <= 0) {
        _PDebug("WARNING:: texture %s has invalid size: %dx%d\n", "ATC?", width, height);
        return 0;
    }
    if (format == 0x8c93)
        flags |= ALPHA;
    else
        flags &= ~ALPHA;
    if (hash) {
        s32 id = CheckTexList(hash, flags);
        if (id)
            return id;
    }
    s32 at = AppendList();
    if (at < 0)
        return 0;
    u32 error = gl->glGetError();
    u32 name = 0;
    gl->glGenTextures(1, &name);
    if (!name || (error = gl->glGetError()) != 0) {
        _PDebug("glGenTextures: id=%u err=%u\n", name, error);
        if (name)
            gl->glDeleteTextures(1, &name);
        return 0;
    }
    gl->glBindTexture(GL_TEXTURE_2D, name);
#define ATC_SIZE(w, h) (((w) + 3 >> 2) * ((h) + 3 >> 2) * (flags & ALPHA ? 16 : 8))
    void *data = PAlloc(ATC_SIZE(width, height));
    if (!data)
        return 0;
    m_texlist[at].width = width;
    m_texlist[at].height = height;
    s32 level = 0;
    while (true) {
        s32 size = ATC_SIZE(width, height);
        if (!size)
            break;
        if (size != from->Read(data, size)) {
            _PDebug("AddTextureATC read error, name(%x), size(%d), miplevel(%d)\n", hash, size, level);
            break;
        }
        gl->glGetError();
        gl->glCompressedTexImage2D(GL_TEXTURE_2D, level, format, width, height, 0, size, data);
        error = gl->glGetError();
        if (error) {
            _PDebug("WARNING: AddTextureATC gl(Compressed)TexImage2D name(%x) level(%d) err(%x)\n", hash, level, error);
            gl->glDeleteTextures(1, &name);
            PFree(data);
            return 0;
        }
        level++;
        width /= 2;
        height /= 2;
    }
    if (flags & SMOOTH) {
        flags &= ~FILTERS;
        if (level)
            flags |= 0x680;
        else
            flags |= 0x480;
    }
    PFree(data);
    m_texlist[at].surface = 0;
    m_texlist[at].name = name;
    m_texlist[at].hash = hash;
    m_texlist[at].flags = flags;
    m_texlist[at].levels = level - 1;
    m_texlist[at].users = 1;
    UpdateFlags(at + 1, flags);
    return at + 1;
}

void PTextureManager::FreeTexture(s32 id)
{
    if (id) {
        CHECK(id >= 1 && id <= m_count, 0x2af);
        id--;
        CHECK(m_texlist[id].users > 0, 0x2b1);
        if (--m_texlist[id].users == 0) {
            delete m_texlist[id].surface;
            m_texlist[id].surface = 0;
            gl->glDeleteTextures(1, &m_texlist[id].name);
            m_texlist[id].name = 0;
            m_texlist[id].hash = 0;
        }
    }
}

void PTextureManager::SetTexture(s32 id)
{
    CHECK(id >= 1 && id <= m_count, 0x2c5);
    CHECK(m_texlist[id-1].users > 0, 0x2c6);
    id--;
    u32 flags = m_texlist[id].flags;
    if (ENV_MODE(flags))
        gl->glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, _EnvModes[ENV_MODE(flags) - 1]);
    gl->glBindTexture(GL_TEXTURE_2D, m_texlist[id].name);
    if ((flags & (SMOOTH | ALPHA)) == (SMOOTH | ALPHA)) {
        if (gl->state->flags & 2) {
            gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        } else {
            gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MIN_FILTER(flags));
            gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MAG_FILTER(flags));
            if (gl->state->flags & 1)
                gl->glAlphaFuncx(GL_ALWAYS_GREATER, alphaRef);
        }
    }
}

static inline bool HasPvrtc(const char *extensions)
{
    return extensions && PStrStr(extensions, "GL_IMG_texture_compression_pvrtc");
}

static inline bool IsPvr(const PvrHeader &head)
{
    if (head.size == sizeof head && head.tag != PVR_TAG)
        return false;
    if (head.size != sizeof head && head.size != sizeof head - 8)
        return false;
    return true;
}

s32 PTextureManager::AddTexturePVR(PStream *from, u32 flags, u32 hash)
{
    const char *extensions = (const char *)gl->glGetString(GL_EXTENSIONS);
    if (!HasPvrtc(extensions))
        return 0;
    PvrHeader head;
    if (from->Read(&head.size, 4) != 4 || head.size > sizeof head)
        return 0;
    if (from->Read(&head.height, head.size - 4) != (s32)(head.size - 4))
        return 0;
    if (!IsPvr(head))
        return 0;
    flags |= ALPHA;
    s32 id;
    s32 levels;
    s32 kind = head.format & 0xff;
    u32 type, format;
    s32 packed;
    switch (kind) {
    case PVR_4444:
        format = GL_RGBA;
        packed = 0;
        type = GL_UNSIGNED_SHORT_4_4_4_4;
        break;
    case PVR_5551:
        format = GL_RGBA;
        packed = 0;
        type = GL_UNSIGNED_SHORT_5_5_5_1;
        break;
    case PVR_8888:
        format = GL_RGBA;
        packed = 0;
        type = GL_UNSIGNED_BYTE;
        break;
    case PVR_AI88:
        format = GL_LUMINANCE_ALPHA;
        packed = 0;
        type = GL_UNSIGNED_BYTE;
        break;
    case PVR_565:
        flags &= ~ALPHA;
        format = GL_RGB;
        packed = 0;
        type = GL_UNSIGNED_SHORT_5_6_5;
        break;
    case PVR_I8:
        flags &= ~ALPHA;
        format = GL_LUMINANCE;
        packed = 0;
        type = GL_UNSIGNED_BYTE;
        break;
    case PVR_PVRTC2:
        if (head.alpha) {
            format = GL_RGBA;
            packed = 1;
            type = 0x8c03;
        } else {
            flags &= ~ALPHA;
            format = GL_RGBA;
            packed = 1;
            type = 0x8c01;
        }
        break;
    case PVR_PVRTC4:
        if (head.alpha) {
            format = GL_RGBA;
            packed = 1;
            type = 0x8c02;
        } else {
            flags &= ~ALPHA;
            format = GL_RGBA;
            packed = 1;
            type = 0x8c00;
        }
        break;
    default:
        return 0;
    }
    if (hash) {
        id = CheckTexList(hash, flags);
        if (id)
            return id;
    }
    u8 *data = (u8 *)PAlloc(head.dataSize);
    if (!data)
        return 0;
    if (from->Read(data, head.dataSize) != head.dataSize) {
        PFree(data);
        return 0;
    }
    id = AppendList();
    if (id < 0) {
        PFree(data);
        return 0;
    }
    u32 error = gl->glGetError();
    u32 name = 0;
    gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl->glGenTextures(1, &name);
    if (!name || (error = gl->glGetError()) != 0) {
        _PDebug("glGenTextures: id=%u err=%u\n", name, error);
        if (name)
            gl->glDeleteTextures(1, &name);
        PFree(data);
        return 0;
    }
    levels = head.levels;
    u32 width = head.width, height = head.height;
    gl->glBindTexture(GL_TEXTURE_2D, name);
    const u8 *pixels = data;
    for (s32 level = 0; level <= levels; level++) {
        s32 size;
        if (packed) {
            size = MAX((s32)width, (kind == PVR_PVRTC2 ? 16 : 8)) * MAX(height, 8) * head.bits + 7 >> 3;
            gl->glCompressedTexImage2D(GL_TEXTURE_2D, level, type, width, height, 0, size, pixels);
        } else {
            size = width * ((head.bits >> 3) + (head.bits & 7)) * height;
            gl->glTexImage2D(GL_TEXTURE_2D, level, format, width, height, 0, format, type, pixels);
        }
        pixels += size;
        error = gl->glGetError();
        if (error) {
            _PDebug("AddTexturePVR gl(Compressed)TexImage2D name(%x) level(%d) err(%x)\n", hash, level, error);
            gl->glDeleteTextures(1, &name);
            PFree(data);
            return 0;
        }
        width = width > 3 ? width >> 1 : 1;
        height = height > 3 ? height >> 1 : 1;
    }
    if (flags & SMOOTH) {
        flags &= ~FILTERS;
        if (levels)
            flags |= 0x680;
        else
            flags |= 0x480;
    }
    PFree(data);
    m_texlist[id].surface = 0;
    m_texlist[id].name = name;
    m_texlist[id].hash = hash;
    m_texlist[id].flags = flags;
    m_texlist[id].width = head.width;
    m_texlist[id].height = head.height;
    m_texlist[id].levels = levels;
    m_texlist[id].users = 1;
    UpdateFlags(id + 1, flags);
    return id + 1;
}

// 16 colours are enough when the picture uses no others.
static inline bool UsesFewColours(const PSurface *from, u32 width, u32 height)
{
    bool few = true;
    if ((s32)from->palette->count > 16) {
        u32 most = 0;
        const u8 *row = from->bits;
        for (u32 y = 0; y < height; y++) {
            for (u32 x = 0; x < width; x++) {
                if (row[x] > most) {
                    most = row[x];
                    if (most > 15)
                        break;
                }
            }
            if (most > 15)
                break;
            row += from->pitch;
        }
        if (most > 15)
            few = false;
    }
    return few;
}

s32 PTextureManager::SetActiveTexture(GLES *gl, const PSurface *from, u32 flags, u32 how)
{
    if (flags & SMOOTH)
        flags = (flags & ~0x380) | 0x480;
    if (ENV_MODE(flags))
        gl->glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, _EnvModes[ENV_MODE(flags) - 1]);
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, WRAP_S(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, WRAP_T(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, MIN_FILTER(flags));
    gl->glTexParameterx(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, MAG_FILTER(flags));
    u32 width = from->width, height = from->height;
    u32 alpha = flags >> 11 & 1;
    u32 format = alpha ? GL_RGBA : GL_RGB;
    s32 bytes = 1;                      // of a colour, halved
    u32 type;
    u32 size = width * height;
    void *data;
    if (from->format == SURFACE_PAL8) {
        if (!from->palette) {
            format = GL_UNSIGNED_BYTE;
            type = GL_LUMINANCE;
        } else {
            bool few = UsesFewColours(from, width, height);
            if (alpha) {
                if (from->palette->alphas) {
                    type = few ? GL_PALETTE4_RGBA8 : GL_PALETTE8_RGBA8;
                    bytes = 2;
                } else {
                    type = few ? GL_PALETTE4_RGB5_A1 : GL_PALETTE8_RGB5_A1;
                }
            } else
                type = few ? GL_PALETTE4_R5_G6_B5 : GL_PALETTE8_R5_G6_B5;
            if (few)
                size = (size >> 1) + bytes * 32;
            else
                size += bytes * 512;
        }
    } else if (from->format == SURFACE_565) {
        size *= 2;
        bool blended = from->alpha && alpha;
        if (blended)
            type = GL_UNSIGNED_SHORT_4_4_4_4;
        else if (alpha)
            type = GL_UNSIGNED_SHORT_5_5_5_1;
        else {
            type = GL_UNSIGNED_SHORT_5_6_5;
            if (width * 2 == (u32)from->pitch && (from->flags & 0x80) && !(from->flags & 1))
                size = 0;
        }
    } else if (from->format == SURFACE_8888) {
        size *= 4;
        type = GL_UNSIGNED_BYTE;
    } else if (from->format == SURFACE_888) {
        size *= 3;
        type = GL_UNSIGNED_BYTE;
    }
    bool copy = size != 0;
    if (copy) {
        data = PAlloc(size);
        if (!data) {
            _PDebug("SetActiveTexture Alloc failed!, size=%d\n", size);
            return -1;
        }
        P3D::CopyTexData(data, 0, 0, width, type, from, 0, from->flags & 0x80 ? 0 : 1, format);
    } else
        data = 0;
    gl->glGetError();
    if (from->format == SURFACE_PAL8 && type != GL_LUMINANCE)
        gl->glCompressedTexImage2D(GL_TEXTURE_2D, 0, type, width, height, 0, size, data);
    else {
        const void *pixels;
        if (!data)
            pixels = from->bits;
        else
            pixels = data;
        gl->glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, type, pixels);
    }
    PFree(data);
    u32 error = gl->glGetError();
    if (error)
        _PDebug("SetActiveTexture Error=%x\n", error);
    return 0;
}

s32 PTextureManager::AddTexture(const char *name, u32 hash, PSurface *surface, u32 flags, u32 how, bool owner)
{
    if ((surface->width & surface->width - 1) || (surface->height & surface->height - 1)) {
        _PDebug("WARNING: texture %s has invalid size: %dx%d\n", name ? name : "?", surface->width, surface->height);
        if (owner)
            delete surface;
        return 0;
    }
    s32 at = AppendList();
    if (at < 0) {
        if (owner)
            delete surface;
        return 0;
    }
    u32 error = gl->glGetError();
    u32 texture = 0;
    gl->glGenTextures(1, &texture);
    if (!texture || (error = gl->glGetError()) != 0) {
        _PDebug("ERROR: glGenTextures: id=%u err=%u\n", texture, error);
        if (texture)
            gl->glDeleteTextures(1, &texture);
        if (owner)
            delete surface;
        return 0;
    }
    gl->glBindTexture(GL_TEXTURE_2D, texture);
    s32 levels = SetActiveTexture(gl, surface, flags, how);
    if (levels) {
        _PDebug("ERROR: SetActiveTexture failed!\n");
        if (owner)
            delete surface;
        gl->glDeleteTextures(1, &texture);
        return 0;
    }
    m_texlist[at].width = surface->width;
    m_texlist[at].height = surface->height;
    if (!(flags & KEEP_SURFACE)) {
        delete surface;
        surface = 0;
    }
    m_texlist[at].surface = surface;
    m_texlist[at].name = texture;
    m_texlist[at].hash = hash;
    m_texlist[at].flags = flags;
    m_texlist[at].levels = levels;
    m_texlist[at].users = 1;
    return at + 1;
}

s32 PTextureManager::AddTextureATC(const char *name, u32 flags)
{
    if (gl->state->direct) {
        const char *extensions = (const char *)gl->glGetString(GL_EXTENSIONS);
        if (extensions && PStrStr(extensions, "GL_ATI_texture_compression_atitc")) {
            u32 hash = Hash(name);
            PFile file;
            file.Open(name, 1);
            if (file.IsOpen()) {
                s32 id = AddTextureATC(&file, flags, hash);
                return id;
            }
            return 0;
        }
    }
    return 0;
}

s32 PTextureManager::AddTexturePVR(const char *name, u32 flags)
{
    if (gl->state->direct) {
        const char *extensions = (const char *)gl->glGetString(GL_EXTENSIONS);
        if (extensions && PStrStr(extensions, "GL_IMG_texture_compression_pvrtc")) {
            u32 hash = Hash(name);
            PFile file;
            file.Open(name, 1);
            if (file.IsOpen()) {
                s32 id = AddTexturePVR(&file, flags, hash);
                return id;
            }
            return 0;
        }
    }
    return 0;
}

s32 PTextureManager::AddTexture(const char *name, PStream *from, u32 flags, u32 how)
{
    PSurface *surface;
    u32 hash;
    if (!from) {
        hash = Hash(name);
        s32 length = PStrLen(name);
        if (PStrCaseCmp(name + length - 4, ".pvr") == 0)
            return AddTexturePVR(name, flags);
        if (PStrCaseCmp(name + length - 5, ".ctes") == 0)
            return AddTextureATC(name, flags);
        s32 id = CheckTexList(hash, flags);
        if (id)
            return id;
        surface = LoadTexture(name, flags);
        if (!surface) {
            char other[256];
            PStrCpy(other, name);
                        length -= 4;
            char *end = other + length;
            PStrCpy(end, ".pvr");
            id = AddTexturePVR(other, flags);
            if (id) {
                _PDebug("WARNING: AddTexture Failed to load texture %s, found and loaded %s instead\n", name, other);
                return id;
            }
            PStrCpy(end, ".CTES");
            id = AddTextureATC(other, flags);
            if (id)
                _PDebug("WARNING: AddTexture Failed to load texture %s, found and loaded %s instead\n", name, other);
            else
                _PDebug("WARNING: AddTexture Failed to load texture %s\n", name, other);
            return id;
        }
    } else {
        if (how) {
            s32 id = CheckTexList(how, flags);
            if (id)
                return id;
            hash = how;
        } else
            hash = 0;
        surface = PSurface::CreateFromImage(*from, 0x80, IMAGE_UNKNOWN);
        if (!surface) {
            _PDebug("WARNING: AddTexture Failed to create texture from image\n");
            return 0;
        }
    }
    return AddTexture(name, hash, surface, flags, how, true);
}

s32 PTextureManager::AddTexture(const char *name, u32 flags, u32 how)
{
    if (flags == BY_DEFAULT || (defaults & ALWAYS_DEFAULT))
        flags = defaults;
    return AddTexture(name, 0, flags, how);
}

s32 PTextureManager::AddTexture(PStream *from, u32 flags, PTextureFormat format, u32 hash)
{
    if (!format)
        format = (PTextureFormat)DetectFormat(from);
    switch (format) {
    default:
        return 0;
    case TEXTURE_PVR:
        return AddTexturePVR(from, flags, hash);
    case TEXTURE_ATC:
        return AddTextureATC(from, flags, hash);
    case TEXTURE_PNG:
    case TEXTURE_OTHER:
        return AddTexture(0, from, flags, hash);
    }
}
