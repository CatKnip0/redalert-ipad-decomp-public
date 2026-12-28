// The engine's text: fonts, string tables, and its own strings (text.cpp).
#ifndef MATCHING_TEXT_H
#define MATCHING_TEXT_H
#include "types.h"

struct FontHeader {
    u8 v00[2];
    s8 spacing;                         // 2: added between lines
    s8 ascent;                          // 3: read with & 0xff
    s8 descent;
    u8 default_width;                   // 5
    u8 extra_width;                     // 6
    s8 transform;                       // 7
    s8 direction;                       // 8: 1 right, 4 left, 2 down, 8 up
    s8 down;                            // 9: the way lines go: 1, 4, 2 or 8
    s8 v0a;
    s8 charset;                         // 0x0b: the glyph cache was filled for this one
};
struct FontData {
    struct Image *image;
    FontHeader *header;                 // 0x04
    u16 *cache;                         // 0x08: glyph of each 8-bit character
    u16 *codes;                         // 0x0c: sorted
    u16 *glyphs;                        // 0x10
    s8 *widths;                         // 0x14
    s32 count;                          // 0x18
    s32 v1c;
};
struct Font { Font(); ~Font(); FontData *data; };

struct TextObject { ~TextObject(); };

struct TextSystem {                     // at +0x0c of the application object
    TextSystem();
    ~TextSystem();
    void *v00;
    u8 pad_4[8];
    s8 *charsets;                       // 0x0c: of each language
    char **tables;                      // 0x10: the name of each language, five letters
    u16 *group_strings;                 // 0x14: how many each group has
    s8 *group_flags;                    // 0x18: 0x80 the header's own, 0x40 the same in every language
    s8 *group_chunk;                    // 0x1c
    u32 **table_offsets;                // 0x20: of each language, the size of each group's text
    u32 *chunk_size;                    // 0x24: the largest group it holds
    s8 *chunk_group;                    // 0x28
    char **chunks;                      // 0x2c
    u32 **chunk_offsets;                // 0x30
    s8 layout;                          // 0x34: 0 a file for each language, 1 one for each group too
    s8 group_count;                     // 0x35
    s8 chunk_count;                     // 0x36
    u8 pad_37;
    u16 *chunk_strings;                 // 0x38
    s8 *v3c;                            // one byte for each language
    s8 language;                        // 0x40
    s8 table_count;                     // 0x41
    u16 charmap[128];                   // 0x42: characters 0x80 to 0xff
    s32 language_mask;                  // 0x144
    s16 *lines;                         // 0x148
    s32 line_capacity;                  // 0x14c
    class SDKGraphics *graphics;        // 0x150
    Font *font;                         // 0x154
    bool strings_loaded;                // 0x158
    bool switching;                     // 0x159: the language changes, loaded groups are read again
    u16 pack_count;                     // 0x15a
    u16 offset_size;                    // 0x15c
    u16 per_pack;                       // 0x15e
    u16 *pack_ids;                      // 0x160
    u32 **pack_offsets;                 // 0x164
    u16 resource_count;                 // 0x168
    u8 **present;                       // 0x16c
    u32 *resource_base;                 // 0x170
    u32 **resource_offsets;             // 0x174
    s32 pack;                           // 0x178: which copy of the pictures
    bool index_loaded;                  // 0x17c
    struct TextObject *object;          // 0x180
    s32 v184;
};

struct TextStr;
struct StrRep {
    StrRep() { data = 0; arguments = 0; inserts = 0; }
    char *data;                         // may belong to another string
    s32 start;
    u16 length, capacity;
    s8 flags;                           // 0x3f: 0 two-byte characters; 0x40 owns the data; 0x80 may be changed
    u8 pad_d[3];
    void *arguments;                    // 0x10
    TextStr **inserts;                  // 0x14
};
struct TextStr {                        // big-endian two-byte characters, or one byte with the language's table
    TextStr();
    TextStr(s32 capacity, s32 charset);
    TextStr(s32 number);
    TextStr(const u16 *from, s32 at, s32 end);
    TextStr(const char *from);
    ~TextStr();
    u16 charCodeAt(s32 at);
    s32 length();
    s32 getEncoding();
    u16 charAt(s32 at);
    void toString(char *to);
    void toString(char *to, s32 size);          // the size is not used
    char *toString();
    void setCharAt(s32 at, u16 code);
    void setLength(s32 to);
    TextStr *concat(TextStr *other);
    TextStr *replace(TextStr **with);        // "\0" to "\Z": the strings of the list
    TextStr *replaceFirst(TextStr *insert);
    TextStr *append(const char *from);
    TextStr *Append(TextStr *other);
    TextStr *substring(s32 from, s32 to);
    TextStr *concat(const char *other);
    TextStr *replaceFirst(const char *insert);
    TextStr *replaceFirst(s32 insert);
    TextStr *toSDKString();
    StrRep *rep;
};

void deleteArrFunc(void *block);
void SDKImpl_advance(TextSystem *text, s32 *pen, s32 by);
s32 SDKImpl_getCharAdvance(TextSystem *text, u16 glyph);
u16 SDKImpl_iso2utf(TextSystem *text, u16 code);
#endif
