// The SDK's pictures: PNG files and the engine's own textures, decoded and handed to OpenGL.
#include "types.h"

extern "C" s32 PMemCmp(const void *a, const void *b, u32 size) __attribute__((pure));
extern "C" void *PMemCopy(void *to, const void *from, u32 size);
extern "C" s32 abs(s32);

// The engine's streams (matching/engine/pstream.h), as far as they are used here.
class PStream {
public:
    virtual ~PStream();
};
class PStreamSeekable : public PStream {
public:
    virtual ~PStreamSeekable() {}
    virtual s32 Skip(s32 count);
};
class PMemStream : public PStreamSeekable {
public:
    PMemStream(void *from, long length);
    virtual ~PMemStream() {}
    virtual s32 Skip(s32 count);
    u8 *data;                           // 0x04
    s32 at;
    u32 size;
};

// A decoded picture: the part of Image that the decoder fills.
struct PngPicture {
    PngPicture() {}
    PngPicture(s32) : width(0), height(0), format(0), draw_mode(0), pixels(0) {}
    ~PngPicture() { if (pixels) delete (u8 *)pixels; }
    u16 width, height;
    s32 format;                         // as color takes it; 0: the file decides
    s32 draw_mode;
    void *pixels;
};

struct Image {                          // sprites.h has the same with the picture's members in place
    Image(void *data, s32 offset, s32 size);
    Image(s32 width, s32 height);
    ~Image() {}
    bool loaded;                        // 0x00
    PngPicture picture;                 // 0x04
    bool keep;                          // 0x14
    u32 texture;                        // 0x18
    s32 tex_height;                     // 0x1c
    s32 v_shift;                        // 0x20
    s32 managed;                        // 0x24
    s32 rows_used;                      // 0x28
    s32 tex_width;                      // 0x2c
    s32 u_shift;                        // 0x30
    u8 pad_34[0x3c - 0x34];
};
#define IMAGE_DEFINED
#define GLES_TEXTURE_UPLOAD
#include "sprites.h"
#include "sdk.h"

struct TextureEntry { u8 pad_0[0x14]; s32 width, height; u8 pad_1c[4]; };
class PTextureManager {
public:
    s32 AddTexture(PStream *from, s32 format, s32 flags, s32 level);
    u8 pad_0[8];
    TextureEntry *entries;              // 0x08: number 1 is the first
};
PTextureManager *g_TextureManager;

extern "C" int uncompress(u8 *to, unsigned long *to_size, const u8 *from, unsigned long size);

void SDKImage_init_short(Image *image, GLES *gl);
void SDKImage_init_int(Image *image, GLES *gl);
void load_png(const u8 *data, const u8 *end, PngPicture *picture);

#define UPLOAD_TEXTURE_OF(image) \
    if ((image)->picture.format == 5) \
        SDKImage_init_int(image, g_MIDlet->canvas->graphics->gl); \
    else \
        SDKImage_init_short(image, g_MIDlet->canvas->graphics->gl)

Image::Image(void *data, s32 offset, s32 size)
{
    picture.width = 0;
    tex_height = -1;
    tex_width = -1;
    rows_used = -1;
    picture.height = 0;
    picture.draw_mode = 0;
    picture.pixels = 0;
    keep = false;
    loaded = false;
    picture.format = 0;
    managed = 1;
    texture = 0;
    u8 *file = (u8 *)data + offset;
    if (file[1] != 'P' || file[2] != 'N' || file[3] != 'G') {
        {
            PMemStream stream(file, size);
            texture = g_TextureManager->AddTexture(&stream, 0x4c80, 0, 0);
        }
        if (texture) {
            loaded = true;
            picture.width = g_TextureManager->entries[texture - 1].width;
            picture.height = g_TextureManager->entries[texture - 1].height;
            UPLOAD_TEXTURE_OF(this);
            picture.draw_mode = 0xe;
            goto done;
        }
    }
    tex_width = -1;
    rows_used = -1;
    loaded = false;
    managed = 0;
    picture.format = 5;
    load_png((u8 *)file, (u8 *)file + size, &picture);
    loaded = true;
    UPLOAD_TEXTURE_OF(this);
    delete (u8 *)picture.pixels;
done:
    picture.pixels = 0;
}

inline u32 MakePow2(u32 v)
{
    if (v & (v - 1)) {
        v <<= 1;
        u32 bit = 1;
        while (v & (v - 1)) {
            v &= ~bit;
            bit <<= 1;
        }
    }
    return v;
}

u32 color(u8 r, u8 g, u8 b, u8 a, s32 format)
{
    switch (format) {
    case 1:
        return a ? b | b << 8 : 0;
    case 2: {
        u16 red = r >> 3, green = g >> 2, blue = b >> 3;
        return red << 11 | green << 5 | blue;
    }
    case 3:
        return (r >> 3) << 11 | (g >> 3) << 6 | (b >> 3) << 1 | a >> 7;
    case 4:
        return ((r >> 4) << 12 | (g >> 4) << 8) | (b >> 4) << 4 | a >> 4;
    case 5:
        return r | g << 8 | b << 16 | a << 24;
    }
    return 0;
}

void expand_img_shortPtr(const u16 *from, const u16 *end, s32 width, u16 *to, s32 stride)
{
    while (from != end) {
        for (s32 n = width; n != 0; n--) *to++ = *from++;
        to += stride - width;
    }
}

void expand_img_intPtr(const u32 *from, const u32 *end, s32 width, u32 *to, s32 stride)
{
    while (from != end) {
        for (s32 n = width; n != 0; n--) *to++ = *from++;
        to += stride - width;
    }
}

// The header of a PNG file, its numbers already turned around.
struct PngHeader {
    s32 width, height;
    u8 depth, colour_type, compression, filter;
    u8 interlace;
};

// The rows of a picture to pixels of one size. Each row of the data begins with the byte of its filter.
#define PNG_EXPAND_ROWS(NAME, PIXEL) \
void NAME(PIXEL *to, const PngHeader *png, const u32 *palette, s32 pitch, const PngPicture *picture, const u8 *data) \
{ \
    switch (png->colour_type) { \
    case 3: \
        switch (png->depth) { \
        case 8: \
            for (s32 y = 0; y != png->height; y++) { \
                for (s32 x = 0; x != png->width; x++) \
                    to[picture->width * y + x] = palette[data[x + 1]]; \
                data += pitch; \
            } \
            break; \
        case 4: \
            for (s32 y = 0; y != png->height; y++) \
                for (s32 x = 0; x < png->width; x += 2) { \
                    u8 bits = data[y * pitch + x / 2 + 1]; \
                    to[picture->width * y + x] = palette[bits >> 4]; \
                    to[picture->width * y + x + 1] = palette[bits & 0xf]; \
                } \
            break; \
        case 2: \
            for (s32 y = 0; y != png->height; y++) \
                for (s32 x = 0; x < png->width; x += 4) { \
                    u8 bits = data[y * pitch + x / 4 + 1]; \
                    to[picture->width * y + x] = palette[bits >> 6]; \
                    to[picture->width * y + x + 1] = palette[(bits & 0x30) >> 4]; \
                    to[picture->width * y + x + 2] = palette[(bits & 0xc) >> 2]; \
                    to[picture->width * y + x + 3] = palette[bits & 3]; \
                } \
            break; \
        case 1: \
            for (s32 y = 0; y != png->height; y++) \
                for (s32 x = 0; x < png->width; x += 8) { \
                    u8 bits = data[y * pitch + x / 8 + 1]; \
                    to[picture->width * y + x] = palette[bits >> 7]; \
                    to[picture->width * y + x + 1] = palette[(bits & 0x40) >> 6]; \
                    to[picture->width * y + x + 2] = palette[(bits & 0x20) >> 5]; \
                    to[picture->width * y + x + 3] = palette[(bits & 0x10) >> 4]; \
                    to[picture->width * y + x + 4] = palette[(bits & 8) >> 3]; \
                    to[picture->width * y + x + 5] = palette[(bits & 4) >> 2]; \
                    to[picture->width * y + x + 6] = palette[(bits & 2) >> 1]; \
                    to[picture->width * y + x + 7] = palette[bits & 1]; \
                } \
            break; \
        default: \
            throw 0; \
        } \
        break; \
    case 6: \
        switch (png->depth) { \
        case 8: \
            for (s32 y = 0; y != png->height; y++) { \
                const u8 *from = data + y * pitch; \
                for (s32 x = 0; x != png->width; x++) { \
                    to[picture->width * y + x] = color(from[x * 4 + 1], from[x * 4 + 2], from[x * 4 + 3], \
                        from[x * 4 + 4], picture->format); \
                } \
            } \
            break; \
        case 16: \
            for (s32 y = 0; y != png->height; y++) { \
                const u8 *from = data + y * pitch; \
                for (s32 x = 0; x != png->width; x++) { \
                    to[picture->width * y + x] = color(from[x * 8 + 1], from[x * 8 + 3], from[x * 8 + 5], \
                        from[(x + 1) * 8 - 1], picture->format); \
                } \
            } \
            break; \
        default: \
            throw 0; \
        } \
        break; \
    default: \
        throw 0; \
    } \
}

PNG_EXPAND_ROWS(decode_png_short, u16)
PNG_EXPAND_ROWS(decode_png_int, u32)


#define SWAP32(v) ((((u32)(v) & 0xff000000) >> 24) + (((v) & 0xff0000) >> 8) + (((v) & 0xff00) << 8) + (((v) & 0xff) << 24))

static inline u32 SDKImpl_bytesToInt(const u8 *&p)
{
    u32 v = *p++ << 24;
    v += *p++ << 16;
    v += *p++ << 8;
    v += *p++;
    return v;
}

struct Rgb { u8 r, g, b; };
#define MAX_DATA_CHUNKS 64

// the bytes a filter looks at
#define CURRENT raw[y * pitch + x + 1]
#define LEFT raw[y * pitch - step + x + 1]
#define UP raw[(y - 1) * pitch + x + 1]
#define CORNER (raw + (y - 1) * pitch)[x - step + 1]

void load_png(const u8 *data, const u8 *end, PngPicture *picture)
{
    if (end - data <= 8 || PMemCmp(data, "\x89PNG\r\n\x1a\n", 8) != 0) throw 0;
    PngHeader header;
    const u8 *palette;
    u32 palette_count = 0;
    palette = 0;
    const u8 *transparency = 0;
    s32 transparency_count = 0;
    const u8 *parts[MAX_DATA_CHUNKS];
    u32 sizes[MAX_DATA_CHUNKS];
    s32 part_count = 0;
    const u8 *p = data + 8;
    while (p != end) {
        u32 size = SDKImpl_bytesToInt(p);
        const u8 *type = p;
        p += 4;
        if (PMemCmp(type, "IHDR", 4) == 0 && size == 13) {
            header = *(const PngHeader *)p;
            header.width = SWAP32(header.width);
            header.height = SWAP32(header.height);
        } else if (PMemCmp(type, "PLTE", 4) == 0 && size % 3 == 0) {
            palette = p;
            palette_count = size / 3;
        } else if (PMemCmp(type, "IDAT", 4) == 0) {
            if (part_count >= MAX_DATA_CHUNKS) throw 0;
            sizes[part_count] = size;
            parts[part_count] = p;
            part_count++;
        } else if (PMemCmp(type, "tRNS", 4) == 0) {
            transparency = p;
            transparency_count = size;
        }
        p += size;
        p += 4;                         // the checksum
    }

    s32 pitch, format;
    switch (header.colour_type) {
    case 3:
        pitch = ((header.width * header.depth + 7) >> 3) + 1;
        picture->draw_mode = 6;
        format = 3;
        break;
    case 6:
        pitch = ((header.width * header.depth) >> 1) + 1;
        picture->draw_mode = 0xe;
        format = 4;
        break;
    default:
        throw 0;
    }
    if (picture->format == 0) picture->format = format;
    if (picture->format == 1) picture->draw_mode = 0x17;
    if (part_count <= 0) throw 0;

    unsigned long raw_size = header.height * pitch;
    u8 *raw = new u8[raw_size];
    s32 y;
    if (part_count != 1) {
        u32 total = 0;
        for (s32 i = 0; i != part_count; i++) total += sizes[i];
        u8 *joined = new u8[total];
        u8 *to = joined;
        for (s32 i = 0; i != part_count; i++) {
            PMemCopy(to, parts[i], sizes[i]);
            to += sizes[i];
        }
        uncompress(raw, &raw_size, joined, total);
        delete[] joined;
    } else {
        uncompress(raw, &raw_size, parts[0], sizes[0]);
    }

    u32 colours[256];
    if (palette) {
        for (s32 i = 0; i != palette_count; i++) {
            const Rgb &rgb = ((const Rgb *)palette)[i];
            colours[i] = color(rgb.r, rgb.g, rgb.b, i < transparency_count ? transparency[i] : 0xff, picture->format);
        }
    }

    // undo the filter of each row
    s32 step = header.depth >> 3;
    if (step == 0) step = 1;
    if (header.colour_type == 6) step *= 4;
    for (y = 0; y != header.height; y++) {
        u8 filter = raw[y * pitch];
        for (s32 x = 0; x != header.width * step; x++) {
            switch (filter) {
            case 1:
                CURRENT = (x >= step ? LEFT : 0) + CURRENT;
                break;
            case 2:
                CURRENT = (y > 0 ? UP : 0) + CURRENT;
                break;
            case 3: {
                u32 left = x >= step ? LEFT : 0;
                u32 up = y > 0 ? UP : 0;
                CURRENT = ((left + up) >> 1) + CURRENT;
                break;
            }
            case 4: {
                u8 left = x >= step ? LEFT : 0;
                u8 best;                        // the neighbour nearest to left + up - corner
                if (y > 0) {
                    u8 up = UP;
                    u8 corner = 0;
                    if (x >= step) corner = CORNER;
                    s32 guess = left + up - corner;
                    s32 a = abs(guess - left);
                    s32 b = abs(guess - up);
                    s32 c = abs(guess - corner);
                    if (a <= b && a <= c) best = left;
                    else if (b <= c) best = up;
                    else best = corner;
                } else {
                    best = left;
                }
                CURRENT = best + CURRENT;
                break;
            }
            }
        }
    }

    if (picture->width == 0) picture->width = header.width;
    if (picture->height == 0) picture->height = header.height;
    if (picture->format == 5) {
        picture->pixels = new u32[picture->width * picture->height];
        decode_png_int((u32 *)picture->pixels, &header, colours, pitch, picture, raw);
    } else {
        picture->pixels = new u16[picture->width * picture->height];
        decode_png_short((u16 *)picture->pixels, &header, colours, pitch, picture, raw);
    }
    delete[] raw;
}


#define MIN(a, b) ((a) < (b) ? (a) : (b))

// How many doublings of 1 reach n.
static inline s32 Log2(s32 n)
{
    s32 bits = 0;
    for (s32 i = 1; i < n; i <<= 1, bits++)
        ;
    return bits;
}

// The same, written the other way round: the 16-bit upload uses it for the width.
static inline s32 Log2OfWidth(s32 n)
{
    s32 i = 1, bits = 0;
    while (i < n) {
        i <<= 1;
        bits++;
    }
    return bits;
}

#define UPLOAD_TEXTURE(NAME, PIXEL, COPY, LOG2_OF_WIDTH) \
void NAME(Image *image, GLES *gl) \
{ \
    if (image->managed) { \
        image->tex_width = MakePow2(image->picture.width); \
        image->u_shift = 16 - LOG2_OF_WIDTH(image->tex_width); \
        image->tex_height = MIN(MakePow2(image->picture.height), 1024u); \
        image->v_shift = 16 - Log2(image->tex_height); \
        image->rows_used = image->tex_height; \
    } else { \
        image->tex_width = MakePow2(image->picture.width); \
        image->u_shift = 16 - LOG2_OF_WIDTH(image->tex_width); \
        if (image->tex_width > 1024) throw 0; \
        image->rows_used = 0; \
        PIXEL *buffer = new PIXEL[1024 * 1024]; \
        const PIXEL *pixels = (const PIXEL *)image->picture.pixels; \
        s32 height = image->picture.height; \
        u32 format; s32 type; \
        switch (image->picture.format) { \
        case 1: format = 0x190a; type = 0x1401; break; \
        case 2: format = 0x1907; type = 0x8363; break; \
        case 3: format = 0x1908; type = 0x8034; break; \
        case 4: format = 0x1908; type = 0x8033; break; \
        case 5: format = 0x1908; type = 0x1401; break; \
        } \
        image->tex_height = MIN(MakePow2(height), 1024u); \
        image->v_shift = 16 - Log2(image->tex_height); \
        COPY(pixels, pixels + image->picture.width * MIN(height, image->tex_height), image->picture.width, buffer, image->tex_width); \
        gl->glGenTextures(1, &image->texture); \
        gl->glBindTexture(0xde1, image->texture); \
        gl->glTexImage2D(0xde1, 0, format, image->tex_width, image->tex_height, 0, format, type, buffer); \
        gl->glEnable(0xde1); \
        gl->glTexParameterx(0xde1, 0x2801, 0x2601); \
        gl->glTexParameterx(0xde1, 0x2800, 0x2601); \
        image->rows_used += image->tex_height; \
        if (buffer) delete[] buffer; \
    } \
}

UPLOAD_TEXTURE(SDKImage_init_short, u16, expand_img_shortPtr, Log2OfWidth)

// Pictures from pixels in memory are not supported.
Image::Image(s32 width, s32 height) : picture(0), texture(-1), tex_height(-1), managed(0)
{
    throw 0;
}

Image *SDKUtils_createRGBImage(u32 *pixels, s32 width, s32 height, u32 flags)
{
    new Image(width, height);
    if (flags & 0x100) throw 0;
    throw 0;
}

// Image::~Image(), which the header holds: here as a function because nothing in this file deletes a picture.
void Image_FreePixels(Image *image)
{
    image->~Image();
}

// Last in the file: its registers depend on what is declared before it.
UPLOAD_TEXTURE(SDKImage_init_int, u32, expand_img_intPtr, Log2)
