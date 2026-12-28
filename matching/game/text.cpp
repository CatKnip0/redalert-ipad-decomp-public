// The engine's text: the pack reader's numbers, fonts, the files a stream reads, and strings.
#include "text.h"
#include "sprites.h"
#include "pfile.h"

extern "C" void *_PMemCopy(void *to, const void *from, s32 size);
extern "C" void *_PMemSet(void *to, s32 value, s32 size);
extern "C" s32 _PStrLen(const char *text) __attribute__((pure));

#define SAFE_FREE(a) do { if (a) { deleteArrFunc(a); a = 0; } } while (0)
struct PVFS { u8 pad_0[0x30]; PFile *Open(const char *name, s32 mode); };
struct TextApp { u8 pad_0[0x0c]; TextSystem *text; u8 pad_10[0x60 - 0x10]; PVFS vfs; };
extern TextApp *g_App;
static const char g_TextEnd[] = "";
struct PackEntry { s32 pack, start, size; };    // where a picture is: file, offset, bytes

TextSystem::TextSystem()
{
    v00 = 0;
    strings_loaded = false;
    pad_4[6] = 0;
    line_capacity = 0;
    lines = 0;
    index_loaded = false;
    pack = 0;
    v184 = 4;
}

u32 SDKImpl_readNum(TextSystem *text, PFile *file, s32 bytes)
{
    u32 value = 0;
    for (s32 shift = 0; shift < bytes * 8; shift += 8) {
        u8 byte;
        file->Read(&byte, 1);
        value |= byte << shift;
    }
    return value;
}

void SDKImpl_advance(TextSystem *text, s32 *pen, s32 by)
{
    s8 direction = text->font->data->header->direction;
    if (direction == 1)
        pen[0] += by;
    else if (direction == 4)
        pen[0] -= by;
    else if (direction == 2)
        pen[1] += by;
    else if (direction == 8)
        pen[1] -= by;
}

s32 SDKImpl_getCharAdvance(TextSystem *text, u16 glyph)
{
    FontData *font = text->font->data;
    FontHeader *header = font->header;
    s32 extra = header->extra_width;
    if (glyph == 0xffff)
        return header->default_width + extra;
    return (font->widths[glyph] & 0xff) + extra;
}

u16 SDKImpl_iso2utf(TextSystem *text, u16 code)
{
    return text->charmap[code - 0x80];
}

u16 SDKImpl_getCodePos(TextSystem *text, const u16 *table, u16 key, s32 low, s32 high, u16 missing)
{
    if (low > high)
        return missing;
    s32 middle = (low + high) >> 1;
    u16 value = table[middle];
    if (key == value)
        return middle;
    if (value > key)
        return SDKImpl_getCodePos(text, table, key, low, middle - 1, missing);
    return SDKImpl_getCodePos(text, table, key, middle + 1, high, missing);
}

u16 SDKImpl_utf2iso(TextSystem *text, u16 code)
{
    return SDKImpl_getCodePos(text, text->charmap, code, 0, 127, 128) + 128;
}

u16 SDKImpl_getCharOffset(TextSystem *text, u16 code, s32 charset)
{
    if (!charset) {
        FontData *font = text->font->data;
        return font->glyphs[SDKImpl_getCodePos(text, font->codes, code, 0, font->count - 1, font->count)];
    }
    if (code < 128 || text->charsets[text->language] == charset) {
        FontData *font = text->font->data;
        return font->glyphs[font->cache[code]];
    }
    return 0xffff;
}

void SDKImpl_refreshISOOffsets(TextSystem *text)
{
    for (s32 code = 128; code < 256; code++) {
        FontData *font = text->font->data;
        font->cache[code] = SDKImpl_getCodePos(text, font->codes, text->charmap[code - 128], 0, font->count - 1, font->count);
    }
    text->font->data->header->charset = text->charsets[text->language];
}

u16 SDKImpl_bytesToShort(TextSystem *text, const u8 *data, s32 at)
{
    return (data[at] << 8) | data[at + 1];
}

u32 SDKImpl_bytesToInt(TextSystem *text, const u8 *data, s32 at)
{
    return (data[at] << 24) | (data[at + 1] << 16) | (data[at + 2] << 8) | data[at + 3];
}

char *SDKImpl_itoa(TextSystem *text, s32 value)
{
    if (!text->v00)
        text->v00 = newArrFunc(1, 11);
    s32 rest = __builtin_abs(value);
    s32 first = 10;
    for (s32 at = 10; at >= 0; at--) {
        ((char *)text->v00)[at] = (rest % 10) | '0';
        rest /= 10;
        if (((char *)text->v00)[at] != '0')
            first = at;
    }
    if (value < 0) {
        char *digits = (char *)text->v00;
        digits[--first] = '-';
    }
    s16 length = 11 - first;
    char *out = (char *)newArrFunc(1, length + 1);
    _PMemCopy(out, (char *)text->v00 + first, length);
    out[length] = 0;
    return out;
}

void SDKImpl_loadCharMap(TextSystem *text, s8 language)
{
    s32 at = 0;
    for (s16 i = 1; i < language; i++)
        if ((text->language_mask >> i) & 1)
            at++;
    PFile *file = g_App->vfs.Open("/charmap", 1);
    if (file) {
        file->Seek(at << 8, 0);
        u8 code[2];
        for (s32 i = 0; i < 128; i++) {
            file->Read(code, 2);
            text->charmap[i] = SDKImpl_bytesToShort(text, code, 0);
        }
        delete file;
        if (text->font)
            SDKImpl_refreshISOOffsets(text);
    }
}

void Pack_LoadIndex(TextSystem *text)
{
    PFile *file = g_App->vfs.Open("/index", 1);
    SDKImpl_readNum(text, file, 1);
    text->pack_count = SDKImpl_readNum(text, file, 2);
    text->offset_size = SDKImpl_readNum(text, file, 1);
    text->per_pack = SDKImpl_readNum(text, file, 1);
    text->pack_ids = (u16 *)newArrFunc(2, text->pack_count);
    text->pack_offsets = (u32 **)newArrFunc(4, text->pack_count);
    for (s32 i = 0; i < text->pack_count; i++) {
        text->pack_offsets[i] = (u32 *)newArrFunc(4, text->per_pack + 1);
        text->pack_ids[i] = SDKImpl_readNum(text, file, 2);
        for (s32 j = 0; j < text->per_pack + 1; j++)
            text->pack_offsets[i][j] = SDKImpl_readNum(text, file, text->offset_size);
        SDKImpl_readNum(text, file, text->offset_size);
    }
    text->resource_count = SDKImpl_readNum(text, file, 2);
    s32 mask_size = text->per_pack / 8;
    if (text->per_pack % 8)
        mask_size++;
    text->present = (u8 **)newArrFunc(4, text->resource_count);
    text->resource_base = (u32 *)newArrFunc(4, text->resource_count);
    text->resource_offsets = (u32 **)newArrFunc(4, text->resource_count);
    for (s32 i = 0; i < text->resource_count; i++) {
        text->present[i] = (u8 *)newArrFunc(1, text->per_pack);
        s32 mask = SDKImpl_readNum(text, file, mask_size);
        s32 count = 0;
        for (s32 j = 0; j < text->per_pack; j++) {
            text->present[i][j] = (mask >> j) & 1;
            if (text->present[i][j])
                count++;
        }
        text->resource_base[i] = SDKImpl_readNum(text, file, text->offset_size);
        text->resource_offsets[i] = (u32 *)newArrFunc(4, count);
        s32 at = 0;
        for (s32 j = 0; j < text->per_pack; j++)
            if (text->present[i][j])
                text->resource_offsets[i][at++] = SDKImpl_readNum(text, file, text->offset_size);
    }
    delete file;
    text->index_loaded = true;
}

PackEntry *SDKImpl_findResource(TextSystem *text, s32 id)
{
    s32 start;
    if (text->pack == 0)
        start = text->resource_base[id];
    else if (text->present[id][text->pack - 1]) {
        s32 n = 0;
        for (s32 i = 0; i < text->pack - 1; i++)
            if (text->present[id][i])
                n++;
        start = text->resource_offsets[id][n];
    } else {
        text->pack = 0;
        start = text->resource_base[id];
    }
    s32 pack = 0;
    for (s32 i = 0; i != text->pack_count; i++)
        if (text->pack_ids[i] >= id && i > 0 && id > text->pack_ids[i - 1]) {
            pack = i;
            break;
        }
    s32 size = 0;
    if (text->pack_ids[pack] == id)
        size = text->pack_offsets[pack][text->pack] - start;
    else
        for (s32 i = id + 1; i < text->resource_count; i++) {
            if (text->pack == 0) {
                size = text->resource_base[i] - start;
                break;
            }
            if (!text->present[i][text->pack - 1]) {
                if (i == text->pack_ids[pack]) {
                    size = text->pack_offsets[pack][text->pack] - start;
                    break;
                }
            } else {
                s32 n = -1;
                for (s32 j = 0; j < text->pack; j++)
                    if (text->present[i][j])
                        n++;
                size = text->resource_offsets[i][n] - start;
                break;
            }
        }
    PackEntry *entry = new PackEntry;
    entry->pack = pack;
    entry->start = start;
    entry->size = size;
    return entry;
}

Font *SDKImpl_loadFontChunk(TextSystem *text, const u8 *data)
{
    s32 at = 12;
    u8 flags = data[0];
    s8 *header = (s8 *)newArrFunc(1, 12);
    for (s32 i = 0; i < 12; i++)
        header[i] = 0;
    _PMemCopy(header, data + 1, 7);
    header[7] = 0;
    header[8] = header[0];
    header[9] = header[1];
    header[10] = 1;
    if (flags & 0x40)
        header[10] |= 0x80;
    u16 count = SDKImpl_bytesToShort(text, data, 8);
    u16 parts = SDKImpl_bytesToShort(text, data, 10);
    u16 *codes = (u16 *)newArrFunc(2, count);
    for (s32 i = 0; i < count; i++) {
        codes[i] = SDKImpl_bytesToShort(text, data, at);
        at += 2;
    }
    u16 *glyphs = (u16 *)newArrFunc(2, count + 1);
    for (s32 i = 0; i < count; i++) {
        glyphs[i] = SDKImpl_bytesToShort(text, data, at);
        at += 2;
    }
    glyphs[(unsigned long)count] = 0xffff;
    s32 size = (parts << 3) + (count << 1);
    u8 *widths = (u8 *)newArrFunc(1, size);
    _PMemCopy(widths, data + at, size);
    u16 *cache = (u16 *)newArrFunc(2, 256);
    for (s32 i = 0; i < 128; i++)
        cache[i] = SDKImpl_getCodePos(text, codes, i, 0, count - 1, count);
    header[11] = 1;
    Font *font = new Font;
    font->data->header = (FontHeader *)header;
    font->data->codes = codes;
    font->data->cache = cache;
    font->data->glyphs = glyphs;
    font->data->widths = (s8 *)widths;
    font->data->count = count;
    font->data->v1c = 0;
    return font;
}

struct StreamRep {
    s32 pack;                           // -1: a file of its own
    s32 start;                          // 4: in the file
    s32 size;
    s32 position;
    PVFS *vfs;
    PFile *file;                        // 0x14
};

void SDKImpl_freeTextUtilsData(TextSystem *text)
{
    for (s32 i = 0; i < text->table_count; i++) {
        SAFE_FREE(text->tables[i]);
        SAFE_FREE(text->table_offsets[i]);
    }
    SAFE_FREE(text->tables);
    SAFE_FREE(text->table_offsets);
    for (s32 i = 0; i < text->chunk_count; i++) {
        SAFE_FREE(text->chunks[i]);
        SAFE_FREE(text->chunk_offsets[i]);
    }
    SAFE_FREE(text->chunks);
    SAFE_FREE(text->chunk_offsets);
    SAFE_FREE(text->charsets);
    SAFE_FREE(text->group_strings);
    SAFE_FREE(text->group_flags);
    SAFE_FREE(text->group_chunk);
    SAFE_FREE(text->chunk_size);
    SAFE_FREE(text->chunk_group);
    SAFE_FREE(text->chunk_strings);
    SAFE_FREE(text->v3c);
    SAFE_FREE(text->lines);
}

void SDKImpl_freeResourceData(TextSystem *text)
{
    for (s32 i = 0; i < text->resource_count; i++) {
        deleteArrFunc(text->present[i]);
        deleteArrFunc(text->resource_offsets[i]);
    }
    deleteArrFunc(text->present);
    deleteArrFunc(text->resource_offsets);
    for (s32 i = 0; i < text->pack_count; i++)
        deleteArrFunc(text->pack_offsets[i]);
    deleteArrFunc(text->pack_offsets);
    deleteArrFunc(text->resource_base);
    deleteArrFunc(text->pack_ids);
}

void SDKImpl_freeSoundManager(TextSystem *text)
{
    delete text->object;
}

TextSystem::~TextSystem()
{
    if (strings_loaded)
        SDKImpl_freeTextUtilsData(this);
    if (index_loaded)
        SDKImpl_freeResourceData(this);
    if (object)
        SDKImpl_freeSoundManager(this);
    if (v00)
        deleteArrFunc(v00);
}

s32 SDKImpl_convertBytes(TextSystem *text, const char *from, s32 from_start, char *to, s32 to_start, u16 count,
                      s32 from_set, s32 to_set)
{
    u32 bytes = !to_set ? count << 1 : count;
    if (from_set == to_set || (from_set == 1 && to_set))
        _PMemCopy(&to[to_start], &from[from_start], bytes);
    else {
        for (s32 i = from_start; i < from_start + count; i++) {
            u16 code = (u8)from[i];
            if (code > 127)
                code = SDKImpl_iso2utf(text, code);
            to[to_start++] = code >> 8;
            to[to_start++] = code;
        }
    }
    return bytes;
}

s32 InStream::available()
{
    return rep->size - rep->position;
}

s32 InStream::read()
{
    if (rep->position < rep->size) {
        rep->position++;
        s8 byte;
        if (rep->file->Read(&byte, 1) > 0)
            return byte;
    }
    return -1;
}

s32 InStream::read(void *to, s32 offset, s32 size)
{
    s32 read = -1;
    if (rep->position < rep->size) {
        s32 wanted = rep->position + size > rep->size ? rep->size - rep->position : size;
        read = rep->file->Read((u8 *)to + offset, wanted);
        rep->position += read;
    }
    return read;
}

s16 SDKInputStream_readShort(InStream *in)
{
    s32 low = in->read();
    u8 high = in->read();
    return (low & 0xff) | (high << 8);
}

s32 SDKInputStream_readInt(InStream *in)
{
    s32 a = in->read();
    s32 b = in->read();
    s32 c = in->read();
    s32 d = in->read();
    return a | (b << 8) | (c << 16) | (d << 24);
}

void SDKInputStream_reset(InStream *in)
{
    StreamRep *rep = in->rep;
    rep->file->Seek(rep->start, 0);
    in->rep->position = 0;
}

s32 SDKInputStream_skip(InStream *in, s32 count)
{
    s32 skipped = 0;
    if (count > 0) {
        StreamRep *rep = in->rep;
        skipped = rep->position + count > rep->size ? rep->size - rep->position : count;
        rep->file->Seek(skipped, 1);
        in->rep->position += skipped;
    }
    return skipped;
}

s32 InStream::getLength()
{
    return rep->size;
}

void InStream::close()
{
    if (rep) {
        delete rep->file;
        delete rep;
        rep = 0;
    }
}

InStream::~InStream()
{
    close();
}

InStream::InStream(const char *path)
{
    if (path) {
        rep = new StreamRep;
        rep->pack = -1;
        rep->start = 0;
        rep->position = 0;
        rep->file = new PFile;
        rep->file->Open(path, 1);
        rep->size = 0;
        if (rep->file)
            rep->size = rep->file->length();
        if (rep->start > 0)
            rep->file->Seek(rep->start, 0);
    }
}

InStream::InStream(s32 id)
{
    rep = new StreamRep;
    TextSystem *text = g_App->text;
    if (!text->index_loaded)
        Pack_LoadIndex(text);
    PackEntry *entry = SDKImpl_findResource(text, id);
    rep->pack = entry->pack;
    rep->start = entry->start;
    rep->size = entry->size;
    rep->position = 0;
    delete entry;
    char *pack = SDKImpl_itoa(text, rep->pack);
    s32 pack_length = _PStrLen(pack);
    char *copy = SDKImpl_itoa(text, text->pack);
    s32 copy_length = _PStrLen(copy);
    char *path = (char *)newArrFunc(1, pack_length + copy_length + 5);
    rep->vfs = &g_App->vfs;
    _PMemCopy(path, "/df", 3);
    _PMemCopy(path + 3, pack, pack_length);
    _PMemCopy(path + 3 + pack_length, "_", 1);
    _PMemCopy(path + 4 + pack_length, copy, copy_length);
        _PMemCopy(&path[4 + pack_length + copy_length], g_TextEnd, 1);
    rep->file = new PFile;
    rep->file->Open(path, 1);
    deleteArrFunc(pack);
    deleteArrFunc(copy);
    deleteArrFunc(path);
    if (rep->start > 0)
        rep->file->Seek(rep->start, 0);
}

Image *SDKUtils_createImage(InStream *in);

Image *SDKInputStream_loadImageObject(const char *path)
{
    InStream in(path);
    Image *image = SDKUtils_createImage(&in);
    in.close();
    return image;
}
