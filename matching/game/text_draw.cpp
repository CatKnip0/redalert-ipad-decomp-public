// The text system as the rest of the game uses it: line heights, the groups of strings, the language, widths,
// wrapping and drawing.
#include "text.h"
#include "pfile.h"

struct TextGraphics {                   // what the text needs of SDKGraphics
    virtual void drawRegion(Image *image, s32 x, s32 y, s32 w, s32 h, s32 transform, s32 to_x, s32 to_y, s32 anchor);
    virtual void v04();
    virtual s32 getColor();
    virtual void setColor(s32 colour);
};
struct PVFS { u8 pad_0[0x30]; PFile *Open(const char *name, s32 mode); };
struct TextApp { u8 pad_0[0x0c]; TextSystem *text; u8 pad_10[0x60 - 0x10]; PVFS vfs; };
class CTextManager { public: static TextStr *getString(s32 id, TextStr *to); };
extern TextApp *g_App;
extern const char **g_TextFolders;
static const char g_GeneratedFolder[] = "texts/generated/t_";
static const char g_FolderRoot[] = "texts/";
static const char g_FolderFile[] = "/t_";

extern "C" void *_PMemCopy(void *to, const void *from, s32 size);
extern "C" void *_PMemSet(void *to, s32 value, s32 size);
extern "C" __SIZE_TYPE__ strlen(const char *text);
void *operator new(__SIZE_TYPE__);
void *newArrFunc(u32 size, u32 count);
void operator delete(void *) throw();
u16 SDKImpl_getCharOffset(TextSystem *text, u16 code, s32 charset);
void SDKImpl_refreshISOOffsets(TextSystem *text);
u16 SDKImpl_bytesToShort(TextSystem *text, const u8 *data, s32 at);
u32 SDKImpl_bytesToInt(TextSystem *text, const u8 *data, s32 at);
void SDKImpl_freeTextUtilsData(TextSystem *text);
void SDKImpl_loadCharMap(TextSystem *text, s8 language);

void SDKUtils_setLeadingSpacing(s32 spacing)
{
    FontHeader *header = g_App->text->font->data->header;
    s32 descent = header->descent;
    if ((s32)((descent & 0xff) + (u8)header->ascent + spacing) < 0)
        spacing = -(header->ascent & 0xff + descent & 0xff);    // + goes before &: not the height that was meant
    header->spacing = spacing;
}

s32 SDKUtils_getLeadingSpacing()
{
    return g_App->text->font->data->header->spacing;
}

s32 SDKUtils_getLineSize()
{
    FontHeader *header = g_App->text->font->data->header;
    return (header->ascent & 0xff) + (header->descent & 0xff) + header->spacing;
}

bool SDKUtils_isLoadedStringsChunk(s32 group)
{
    TextSystem *text = g_App->text;
    s8 chunk = text->group_chunk[group];
    return text->chunks[chunk] && text->chunk_group[chunk] == group;
}

s32 SDKUtils_getCurrentLanguage()
{
    return g_App->text->language;
}

void SDKUtils_setGraphics(SDKGraphics *graphics)
{
    g_App->text->graphics = graphics;
}

s32 SDKUtils_getSubStringSize(TextStr *str, s32 start, s32 count)
{
    TextSystem *text = g_App->text;
    s32 width = 0;
    s32 charset = str->getEncoding();
    for (s32 i = start; i < start + count; i++) {
        u16 glyph = SDKImpl_getCharOffset(text, str->charCodeAt(i), charset);
        width += SDKImpl_getCharAdvance(text, glyph);
    }
    return width;
}

s32 SDKUtils_getStringSize(TextStr *str)
{
    return SDKUtils_getSubStringSize(str, 0, str->length());
}

TextStr *CTextManager::getString(s32 id, TextStr *to)
{
    if (id < 0)
        return 0;
    s8 chunk;
    TextSystem *text = g_App->text;
    s32 end = 0;
    s32 group = -1;
    for (s32 i = 0; i < text->group_count; i++) {
        end += text->group_strings[i];
        if (id < end) {
            group = i;
            break;
        }
    }
    s32 count = text->group_strings[group];
    chunk = text->group_chunk[group];
    if (!to || !to->rep->data)
        to = new TextStr;
    else if (to->rep->flags & 0x40)
        deleteArrFunc(to->rep->data);
    to->rep->data = text->chunks[chunk];
    s32 index = id - (end - count);
    to->rep->start = text->chunk_offsets[chunk][index];
    to->rep->length = text->chunk_offsets[chunk][index + 1] - text->chunk_offsets[chunk][index];
    s8 charset = text->charsets[text->language];
    if (text->group_flags[group] & 0xc0)
        charset = 0;
    if (charset == 0)
        to->rep->length /= 2;
    to->rep->flags = charset;
    to->rep->capacity = to->rep->length;
    return to;
}

s32 SDKUtils_loadTextHeader(const s8 *data)
{
    TextSystem *text = g_App->text;
    if (text->strings_loaded)
        SDKImpl_freeTextUtilsData(text);
    text->layout = data[1];
    s32 mask = (data[4] & 0xff);
    mask |= (u32)(u8)data[2] << 16;
    mask |= (u32)(u8)data[3] << 8;
    text->language_mask = mask;
    s32 strings = SDKImpl_bytesToShort(text, (const u8 *)data, 5);
    text->table_count = data[7];
    s8 chunks = data[8], groups = data[9];
    text->chunk_count = chunks + 1;
    text->group_count = groups + 1;
    text->charsets = (s8 *)newArrFunc(1, text->table_count);
    text->tables = (char **)newArrFunc(4, text->table_count);
    text->v3c = (s8 *)newArrFunc(1, text->table_count);
    text->group_strings = (u16 *)newArrFunc(2, text->group_count);
    text->group_flags = (s8 *)newArrFunc(1, text->group_count);
    text->group_chunk = (s8 *)newArrFunc(1, text->group_count);
    text->table_offsets = (u32 **)newArrFunc(4, text->table_count);
    text->chunk_size = (u32 *)newArrFunc(4, text->group_count);
    _PMemSet(text->chunk_size, 0, text->group_count * 2);
    text->chunk_strings = (u16 *)newArrFunc(2, text->group_count);
    _PMemSet(text->chunk_strings, 0, text->group_count * 2);
    text->chunk_group = (s8 *)newArrFunc(1, text->group_count);
    text->chunks = (char **)newArrFunc(4, text->chunk_count);
    text->chunk_offsets = (u32 **)newArrFunc(4, text->chunk_count);
    for (s32 i = 0; i < text->chunk_count; i++)
        text->chunk_offsets[i] = 0;
    text->group_strings[0] = strings;
    text->group_flags[0] = -128;
    text->group_chunk[0] = 0;
    for (s32 i = 0; i < text->table_count; i++)
        text->table_offsets[i] = (u32 *)newArrFunc(4, text->group_count);
    for (s32 i = 0; i < text->chunk_count; i++)
        text->chunks[i] = 0;
    u16 stride = strings + 1;
    s16 at = 10;
    for (s32 i = 0; i < text->table_count; i++) {
        text->tables[i] = (char *)newArrFunc(1, 5);
        for (s32 j = 0; j < 5; j++)
            text->tables[i][j] = data[at + j];
        at += 5;
        text->charsets[i] = data[at++];
        text->v3c[i] = data[at++];
        if (strings) {
            if (!text->chunk_offsets[0])
                text->chunk_offsets[0] = (u32 *)newArrFunc(4, text->table_count * stride);
            for (s32 j = 0; j < stride; j++) {
                text->chunk_offsets[0][i * stride + j] = SDKImpl_bytesToInt(text, (const u8 *)data, at);
                at += 4;
            }
        }
    }
    if (strings) {
        s32 size = text->chunk_offsets[0][stride * text->table_count - 1];
        text->chunks[0] = (char *)newArrFunc(1, size);
        _PMemCopy(text->chunks[0], data + at, size);
        at += size;
    }
    for (s32 i = 1; i < text->group_count; i++) {
        text->group_flags[i] = data[at] & ~0x3f;
        text->group_chunk[i] = data[at] & 0x3f;
        at++;
        text->group_strings[i] = SDKImpl_bytesToShort(text, (const u8 *)data, at);
        at += 2;
        if (text->group_strings[i] + 1 > text->chunk_strings[text->group_chunk[i]])
            text->chunk_strings[text->group_chunk[i]] = text->group_strings[i] + 1;
        for (s32 j = 0; j < text->table_count; j++) {
            text->table_offsets[j][i] = SDKImpl_bytesToInt(text, (const u8 *)data, at);
            if (text->table_offsets[j][i] > text->chunk_size[text->group_chunk[i]])
                text->chunk_size[text->group_chunk[i]] = text->table_offsets[j][i];
            at += 4;
        }
    }
    if (text->charsets[text->language] > 1)
        SDKImpl_loadCharMap(text, text->charsets[text->language]);
    text->strings_loaded = true;
    return text->table_count;
}

u16 SDKUtils_loadStringsChunk(s32 group)
{
    TextApp *app = g_App;
    TextSystem *text = app->text;
    if (SDKUtils_isLoadedStringsChunk(group) && !text->switching)
        return text->group_strings[group];
    s32 language = text->group_flags[group] & 0x40 ? 0 : text->language;
    PFile *file;
    PVFS *vfs = &app->vfs;
    switch (text->layout) {
    case 0: {
        char name[30];
        _PMemCopy(name, g_GeneratedFolder, 18);
        s32 i;
        for (i = 0; i < 5 && text->tables[language][i] != ' '; i++)
            name[18 + i] = text->tables[language][i];
        name[18 + i] = 0;
        char *path = (char *)newArrFunc(1, i + 19);
        _PMemCopy(path, name, i + 19);
        file = vfs->Open(path, 1);
        deleteArrFunc(path);
        for (s32 j = 1; j < group; j++)
            if (!(text->group_flags[j] & 0x40) || language == 0)
                file->Seek((text->group_strings[j] + 1) * 2 + text->table_offsets[language][j], 1);
        break;
    }
    case 1: {
        char name[30];
        _PMemCopy(name, g_GeneratedFolder, 18);
        s32 i;
        for (i = 0; i < 5 && text->tables[language][i] != ' '; i++)
            name[18 + i] = text->tables[language][i];
        s32 end = 18 + i;
        name[end] = group + '0';
        name[end + 1] = 0;
        char *path = (char *)newArrFunc(1, end + 2);
        _PMemCopy(path, name, end + 2);
        file = vfs->Open(path, 1);
        deleteArrFunc(path);
        break;
    }
    }
    s32 chunk = text->group_chunk[group];
    if (!text->chunk_offsets[chunk])
        text->chunk_offsets[chunk] = (u32 *)newArrFunc(4, text->chunk_strings[chunk]);
    u8 bytes[4];
    for (s32 i = 0; i < text->group_strings[group] + 1; i++) {
        file->Read(bytes, 4);
        text->chunk_offsets[chunk][i] = SDKImpl_bytesToInt(text, bytes, 0);
    }
    if (!text->chunks[chunk])
        text->chunks[chunk] = (char *)newArrFunc(1, text->chunk_size[chunk]);
    file->Read(text->chunks[chunk], text->table_offsets[language][group]);
    text->chunk_group[chunk] = group;
    delete file;
    return text->group_strings[group];
}

bool SDKUtils_setCurrentLanguage(s32 language)
{
    TextSystem *text = g_App->text;
    s8 old = text->language;
    if (text->tables != 0 && language >= 0 && language < text->table_count) {
        text->language = language;
        if (old != (s8)language) {
            text->switching = true;
            for (s32 i = 1; i < text->group_count; i++)
                if (SDKUtils_isLoadedStringsChunk(i) && !(text->group_flags[i] & 0x40))
                    SDKUtils_loadStringsChunk(i);
            text->switching = false;
            if (text->charsets[old] != text->charsets[text->language] && text->charsets[text->language] > 1)
                SDKImpl_loadCharMap(text, text->charsets[text->language]);
        }
    }
    switch (text->language == language) {
    case false:
        return false;
    default:
        return true;
    }
}

u16 Text_LoadChunkFile(s32 group, s32 folder)
{
    TextSystem *text = g_App->text;
    PFile *file = new PFile;
    if (SDKUtils_isLoadedStringsChunk(group) && !text->switching)
        return text->group_strings[group];
    s32 language = text->group_flags[group] & 0x40 ? 0 : text->language;
    char name[256] = { 0 };
    const char *folder_name = g_TextFolders[folder];
    _PMemCopy(name, g_FolderRoot, 6);
    _PMemCopy(name + 6, folder_name, strlen(folder_name));
    s32 length = strlen(folder_name);
    _PMemCopy(&name[6 + length], g_FolderFile, 3);
    length = length + 6 + 3;
    switch (text->layout) {
    case 0: {
        s32 i;
        for (i = 0; i < 5 && text->tables[language][i] != ' '; i++)
            name[length + i] = text->tables[language][i];
        length += i;
        name[length] = 0;
        char *path = (char *)newArrFunc(1, length + 1);
        _PMemCopy(path, name, length + 1);
        file->Open(path, 1);
        deleteArrFunc(path);
        for (s32 j = 1; j < group; j++)
            if (!(text->group_flags[j] & 0x40) || language == 0)
                file->Seek((text->group_strings[j] + 1) * 2 + text->table_offsets[language][j], 1);
        break;
    }
    case 1: {
        s32 i;
        for (i = 0; i < 5 && text->tables[language][i] != ' '; i++)
            name[length + i] = text->tables[language][i];
        length += i;
        name[length] = group + '0';
        name[length + 1] = 0;
        char *path = (char *)newArrFunc(1, length + 2);
        _PMemCopy(path, name, length + 2);
        file->Open(path, 1);
        deleteArrFunc(path);
        break;
    }
    }
    s32 chunk = text->group_chunk[group];
    if (!text->chunk_offsets[chunk])
        text->chunk_offsets[chunk] = (u32 *)newArrFunc(4, text->chunk_strings[chunk]);
    u8 bytes[4];
    for (s32 i = 0; i < text->group_strings[group] + 1; i++) {
        file->Read(bytes, 4);
        text->chunk_offsets[chunk][i] = SDKImpl_bytesToInt(text, bytes, 0);
    }
    if (!text->chunks[chunk])
        text->chunks[chunk] = (char *)newArrFunc(1, text->chunk_size[chunk]);
    file->Read(text->chunks[chunk], text->table_offsets[language][group]);
    text->chunk_group[chunk] = group;
    delete file;
    return text->group_strings[group];
}

s16 *SDKUtils_wrapSubString(TextStr *str, s32 start, s32 count, s16 *out, s32 width, u16 newline)
{
    TextSystem *text = g_App->text;
    s32 own = 0;
    if (!out) {
        if (!text->lines) {
            text->lines = (s16 *)newArrFunc(2, 50);
            text->line_capacity = 50;
        }
        out = text->lines;
        own = 1;
    }
    s32 charset = str->getEncoding();
    s32 used = 2;
    s32 word = 0;
    s32 x = 0;
    s32 space = -1;
    out[1] = start;
    for (s32 i = start; i < start + count; i++) {
        u16 code = str->charCodeAt(i);
        if (own && used + 3 >= text->line_capacity) {
            text->lines = (s16 *)newArrFunc(2, text->line_capacity + 50);
            _PMemCopy(text->lines, out, text->line_capacity * 4);
            deleteArrFunc(out);
            out = text->lines;
            text->line_capacity += 50;
        }
        if (code == newline) {
            out[used++] = i + 1;
            word = 0;
            x = 0;
            space = -1;
        } else {
            s32 advance = SDKImpl_getCharAdvance(text, SDKImpl_getCharOffset(text, code, charset));
            x += advance;
            word += advance;
            if (x > width) {
                if (space == -1) {
                    out[used++] = i;
                    x = advance;
                    word = 0;
                } else {
                    out[used++] = space + 1;
                    x = word;
                    space = -1;
                    word = 0;
                }
            } else if (code == ' ' || code == 0xad) {
                space = i;
                word = 0;
            }
        }
    }
    out[0] = used - 1;
    out[used] = start + count;
    out[used + 1] = newline;
    if (own) {
        s16 *copy = (s16 *)newArrFunc(2, used + 2);
        _PMemCopy(copy, out, used * 2 + 4);
        out = copy;
    }
    return out;
}

s16 *SDKUtils_wrapString(TextStr *str, s16 *out, s32 width, u16 newline)
{
    return SDKUtils_wrapSubString(str, 0, str->length(), out, width, newline);
}

enum { ANCHOR_CENTRE = 2, ANCHOR_RIGHT = 4, ANCHOR_MIDDLE = 16, ANCHOR_BOTTOM = 32, ANCHOR_BASELINE = 64 };

#define GRAPHICS ((TextGraphics *)text->graphics)

void SDKUtils_drawSubString(TextStr *str, s32 start, s32 count, s32 x, s32 y, s32 anchor)
{
    if (!str || !str->rep->data)
        return;
    TextSystem *text = g_App->text;
    FontHeader *header = text->font->data->header;
    s32 ascent = header->ascent & 0xff;
    s32 height = SDKUtils_getLineSize();
    s8 direction = header->direction, down = header->down;
    s32 dx = 0;
    if (anchor & ANCHOR_RIGHT)
        dx = -SDKUtils_getSubStringSize(str, start, count);
    else if (anchor & ANCHOR_CENTRE)
        dx = -(SDKUtils_getSubStringSize(str, start, count) >> 1);
    s32 dy = 0;
    if (anchor & ANCHOR_BASELINE)
        dy = -ascent;
    else if (anchor & ANCHOR_BOTTOM)
        dy = -height;
    if (direction == 1) {
        x += dx;
        y += dy;
    } else if (direction == 4) {
        x -= dx;
        y -= dy;
    } else if (direction == 2) {
        x -= dy;
        y += dx;
    } else if (direction == 8) {
        x -= dy;
        y -= dx;
    }
    s32 pen[2] = { x, y };
    s32 charset = str->getEncoding();
    s32 across, along;
    if (charset != 0 && charset != 1 && charset != text->charsets[text->language])
        operator delete(str->toString());
    across = !(direction & 5) ? ((down & 1) << 1) + ((~down & 2) >> 1) : ((direction & 4) >> 2) << 1;
    along = !(direction & 10) ? (down & 2) + (~down & 1) : ((direction & 8) >> 3) << 1;
    s32 colour = GRAPHICS->getColor();
    for (s32 i = start; i < start + count; i++) {
        u16 code = str->charCodeAt(i);
        if (code == 0xad && i != start + count - 1)
            continue;
        u16 glyph = SDKImpl_getCharOffset(text, code, charset);
        s32 advance = SDKImpl_getCharAdvance(text, glyph);
        if (glyph == 0xffff) {
            SDKImpl_advance(text, pen, advance);
            continue;
        }
        s32 parts = text->font->data->widths[(u16)(glyph + 1)] & 0xff;
        glyph += 2;
        for (s32 part = 0; part < parts; part++) {
            FontData *font = text->font->data;
            u16 u = (font->widths[glyph] & 0xff) | ((font->widths[glyph + 1] & 0xff) << 8);
            u16 next = glyph + 2;
            u16 v = (font->widths[next] & 0xff) | ((font->widths[next + 1] & 0xff) << 8);
            s32 left = font->widths[(u16)(glyph + 4)];
            s32 top = font->widths[(u16)(glyph + 5)];
            s32 w = font->widths[(u16)(glyph + 6)] & 0xff;
            s32 h = font->widths[(u16)(glyph + 7)] & 0xff;
            s32 offset[4] = { left, top - ascent, -left - w, ascent - top - h };
            GRAPHICS->drawRegion(font->image, u, v, w, h, font->header->transform, pen[0] + offset[across],
                                 pen[1] + offset[along], 0);
            glyph += 8;
        }
        SDKImpl_advance(text, pen, advance);
    }
    GRAPHICS->setColor(colour);
}

void SDKUtils_drawString(TextStr *str, s32 x, s32 y, s32 anchor)
{
    if (str && str->rep->data)
        SDKUtils_drawSubString(str, 0, str->length(), x, y, anchor);
}

void DrawText(TextStr *str, const s16 *lines, s32 first, s32 count, s32 x, s32 y, s32 anchor)
{
    if (!str || !str->rep->data)
        return;
    TextSystem *text = g_App->text;
    s32 height = SDKUtils_getLineSize();
    s32 offset;
    if (anchor & ANCHOR_MIDDLE)
        offset = (lines[0] * height - text->font->data->header->spacing) >> 1;
    else if (anchor & ANCHOR_BOTTOM) {
        offset = lines[0] * height - text->font->data->header->spacing;
        anchor ^= ANCHOR_BOTTOM;
    } else
        offset = 0;
    s32 dx, dy;
    s32 down = text->font->data->header->down;
    if (down == 1) {
        x -= offset;
        dx = height;
        dy = 0;
    } else if (down == 4) {
        x += offset;
        dx = -height;
        dy = 0;
    } else if (down == 2) {
        y -= offset;
        dx = 0;
        dy = height;
    } else {
        y += offset;
        dx = 0;
        dy = -height;
    }
    s16 newline = lines[lines[0] + 2];
    for (s32 i = first; i < first + count; i++) {
        s32 start = lines[i];
        s32 length = lines[i + 1] - start;
        u16 last = str->charCodeAt(lines[i + 1] - 1);
        if (last == newline || last == ' ')
            length--;
        SDKUtils_drawSubString(str, start, length, x, y, anchor);
        x += dx;
        y += dy;
    }
}

void SDKUtils_setFont(Font *font)
{
    TextSystem *text = g_App->text;
    text->font = font;
    if (text->charsets) {
        s8 charset = text->charsets[text->language];
        if (font->data->header->charset == charset)
            return;
        if (charset > 1)
            SDKImpl_refreshISOOffsets(text);
    }
}
