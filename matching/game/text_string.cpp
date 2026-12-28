// The engine's strings: big-endian two-byte characters, or one byte with the language's table above 0x7f.
#include "text.h"

extern "C" void *_PMemCopy(void *to, const void *from, s32 size);
extern "C" void *_PMemSet(void *to, s32 value, s32 size);
extern "C" s32 _PStrLen(const char *text) __attribute__((pure));
void *operator new(__SIZE_TYPE__);
void operator delete(void *) throw();
void *newArrFunc(u32 size, u32 count);
struct TextApp { u8 pad_0[0x0c]; TextSystem *text; };
extern TextApp *g_App;
u16 SDKImpl_utf2iso(TextSystem *text, u16 code);
char *SDKImpl_itoa(TextSystem *text, s32 value);
s32 SDKImpl_convertBytes(TextSystem *text, const char *from, s32 from_start, char *to, s32 to_start, u16 count,
                      s32 from_set, s32 to_set);

inline bool Writable(const StrRep *rep)
{
    return rep->flags & 0x80;
}

TextObject::~TextObject()
{
}

u16 TextStr::charCodeAt(s32 at)
{
    if (!(rep->flags & 0x3f)) {
        s32 i = at * 2 + rep->start;
        return ((u8)rep->data[i] << 8) | (u8)rep->data[i + 1];
    }
    return (u8)rep->data[rep->start + at];
}

s32 TextStr::length()
{
    return rep->length;
}

s32 TextStr::getEncoding()
{
    return rep->flags & 0x3f;
}

TextStr::TextStr(s32 capacity, s32 charset)
{
    rep = new StrRep;
    rep->flags = charset | 0xc0;
    rep->data = (char *)newArrFunc(1, charset ? capacity : capacity * 2);
    rep->capacity = capacity;
    rep->start = 0;
    rep->length = 0;
}

TextStr::TextStr()
{
    rep = new StrRep;
}

TextStr *TextStr::concat(TextStr *other)
{
    s32 set = rep->flags & 0x3f;
    s32 other_set = other->rep->flags & 0x3f;
    TextStr *out = new TextStr;
    out->rep->length = rep->length + other->rep->length;
    out->rep->capacity = out->rep->length;
    out->rep->start = 0;
    if (set == other_set || other_set == 1)
        out->rep->flags = set;
    else
        out->rep->flags = 0;
    out->rep->data = (char *)newArrFunc(1, !out->rep->flags ? out->rep->length * 2 : out->rep->length);
    s32 at = SDKImpl_convertBytes(g_App->text, rep->data, rep->start, out->rep->data, 0, rep->length, set, out->rep->flags);
    SDKImpl_convertBytes(g_App->text, other->rep->data, other->rep->start, out->rep->data, at, other->rep->length, other_set,
                      out->rep->flags);
    out->rep->flags |= 0x40;
    return out;
}

TextStr *TextStr::replace(TextStr **with)
{
    TextStr *out = new TextStr;
    out->rep->flags = rep->flags & 0x3f;
    out->rep->start = 0;
    s32 extra = 0;
    for (s32 i = 0; i < rep->length; i++) {
        if (charCodeAt(i) == '\\') {
            i++;
            if (i < rep->length) {
                s16 c = charCodeAt(i);
                if (c == '\\')
                    extra--;
                else if (c >= '0' && c <= 'Z') {
                    s32 n = c - '0';
                    if ((with[n]->rep->flags & 0x3f) != out->rep->flags)
                        out->rep->flags = 0;
                    extra += with[n]->rep->length - 2;
                }
            }
        }
    }
    out->rep->flags |= 0x40;
    out->rep->length = rep->length + extra;
    out->rep->capacity = out->rep->length;
    out->rep->data = (char *)newArrFunc(1, !(out->rep->flags & 0x3f) ? out->rep->length * 2 : out->rep->length);
    s32 to = 0;
    s32 from = 0;
    s32 size = !(rep->flags & 0x3f) ? 2 : 1;
    for (s32 i = 0; i < rep->length; i++) {
        if (charCodeAt(i) == '\\') {
            to += SDKImpl_convertBytes(g_App->text, rep->data, rep->start + size * from, out->rep->data, to, i - from,
                                    rep->flags & 0x3f, out->rep->flags & 0x3f);
            from = i;
            i++;
            if (i < rep->length) {
                s16 c = charCodeAt(i);
                if (c == '\\')
                    from = i;
                else if (c >= '0' && c <= 'Z') {
                    s32 n = c - '0';
                    StrRep *insert = with[n]->rep;
                    to += SDKImpl_convertBytes(g_App->text, insert->data, insert->start, out->rep->data, to, insert->length,
                                            insert->flags & 0x3f, out->rep->flags & 0x3f);
                    from = i + 1;
                }
            }
        }
    }
    SDKImpl_convertBytes(g_App->text, rep->data, rep->start + size * from, out->rep->data, to, rep->length - from,
                      rep->flags & 0x3f, out->rep->flags & 0x3f);
    return out;
}

TextStr *TextStr::replaceFirst(TextStr *insert)
{
    if (!rep->inserts)
        rep->inserts = (TextStr **)newArrFunc(4, 1);
    rep->inserts[0] = insert;
    return replace(rep->inserts);
}

u16 TextStr::charAt(s32 at)
{
    u16 code = charCodeAt(at);
    if (code > 127 && (rep->flags & 0x3f))
        return SDKImpl_iso2utf(g_App->text, code);
    return code;
}

void TextStr::toString(char *to)
{
    for (s32 i = 0; i < rep->length; i++)
        to[i] = charAt(i);
    to[rep->length] = 0;
}

char *TextStr::toString()
{
    char *to = (char *)newArrFunc(1, rep->length + 1);
    for (s32 i = 0; i < rep->length; i++)
        to[i] = charAt(i);
    to[rep->length] = 0;
    return to;
}

void TextStr::setCharAt(s32 at, u16 code)
{
    if (!Writable(rep))
        return;
    s32 set = rep->flags & 0x3f;
    u16 out = code >= 128 && set ? SDKImpl_utf2iso(g_App->text, code) : code;
    s32 i = rep->start + (set ? at : at * 2);
    if (!set)
        rep->data[i++] = out >> 8;
    rep->data[i] = out;
}

TextStr::~TextStr()
{
    if (rep->data && (rep->flags & 0x40))
        deleteArrFunc(rep->data);
    if (rep->arguments)
        deleteArrFunc(rep->arguments);
    if (rep->inserts)
        deleteArrFunc(rep->inserts);
    delete rep;
}

TextStr::TextStr(s32 number)
{
    rep = new StrRep;
    rep->flags = 0x41;
    rep->start = 0;
    rep->data = SDKImpl_itoa(g_App->text, number);
    rep->length = _PStrLen(rep->data);
    rep->capacity = rep->length;
}

TextStr::TextStr(const u16 *from, s32 at, s32 end)
{
    rep = new StrRep;
    rep->start = 0;
    rep->length = end;
    rep->capacity = rep->length * 2;
    rep->flags = 0x40;
    rep->data = (char *)newArrFunc(1, rep->capacity);
    _PMemSet(rep->data, 0, rep->capacity);
    for (; at < end; at++) {
        rep->data[at << 1] = from[at] >> 8;
        rep->data[(at << 1) + 1] = from[at];
    }
}

TextStr::TextStr(const char *from)
{
    rep = new StrRep;
    rep->start = 0;
    rep->length = _PStrLen(from);
    rep->capacity = rep->length;
    rep->flags = 0x41;
    rep->data = (char *)newArrFunc(1, rep->capacity);
    _PMemSet(rep->data, 0, rep->capacity);
    _PMemCopy(rep->data, from, rep->capacity);
}

TextStr *TextStr::append(const char *from)
{
    if (Writable(rep)) {
        s32 more = _PStrLen(from);
        u16 length = rep->length;
        rep->length = length + more;
        for (s32 i = 0; i < _PStrLen(from); i++)
            setCharAt(i + length, (s8)from[i]);
    }
    return this;
}

TextStr *TextStr::Append(TextStr *other)
{
    if (Writable(rep)) {
        s8 set = rep->flags & 0x3f;
        s8 other_set = other->rep->flags & 0x3f;
        s32 end;
        if (other_set == 1 || other_set == set || !set) {
            end = rep->start + (!set ? rep->length * 2 : rep->length);
            SDKImpl_convertBytes(g_App->text, other->rep->data, other->rep->start, rep->data, end, other->rep->length,
                              other_set, set);
            rep->length += other->rep->length;
        }
    }
    return this;
}

void TextStr::setLength(s32 to)
{
    if (Writable(rep))
        rep->length = to;
}

TextStr *TextStr::substring(s32 from, s32 to)
{
    TextStr *out = new TextStr;
    out->rep->flags = rep->flags & 0x3f;
    out->rep->length = to - from;
    out->rep->capacity = out->rep->length;
    out->rep->start = from * (!out->rep->flags ? 2 : 1) + rep->start;
    out->rep->data = rep->data;
    return out;
}

TextStr *TextStr::concat(const char *other)
{
    TextStr *added = new TextStr(other);
    TextStr *out = concat(added);
    delete added;
    return out;
}

TextStr *TextStr::replaceFirst(const char *insert)
{
    if (!rep->inserts)
        rep->inserts = (TextStr **)newArrFunc(4, 1);
    rep->inserts[0] = new TextStr(insert);
    TextStr *out = replace(rep->inserts);
    delete rep->inserts[0];
    return out;
}

TextStr *TextStr::replaceFirst(s32 insert)
{
    if (!rep->inserts)
        rep->inserts = (TextStr **)newArrFunc(4, 1);
    rep->inserts[0] = new TextStr(insert);
    TextStr *out = replace(rep->inserts);
    delete rep->inserts[0];
    return out;
}

TextStr *TextStr::toSDKString()
{
    TextStr empty("");
    return concat(&empty);
}
