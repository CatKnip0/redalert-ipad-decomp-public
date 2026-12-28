#include "plib.h"

extern "C" {

extern const char PHexDigs[], PHexDigsU[];
extern const u8 _PCharLCaseMap[];

void PAssert(const char *what, const char *file, s32 line)
{
    _PDebug("** ASSERT **:\n%s(%d) : failed assertion `%s'\n", file, line, what);
    *(volatile char *)0 = 0;
}

s32 PAtoi(const char *text, const char **end, s32 base)
{
    while (*text == ' ' || *text == '\t')
        text++;
    s32 sign;
    if (*text == '-') {
        do
            text++;
        while (*text == ' ');
        sign = -1;
    } else {
        if (*text == '+')
            do
                text++;
            while (*text == ' ' || *text == '\t');
        sign = 1;
    }
    if (*text == '0') {
        text++;
        if (*text == 'x' || *text == 'X') {
            text++;
            base = 16;
        } else if (*text == 'b' || *text == 'B') {
            text++;
            base = 2;
        } else if (base == 0)
            base = 8;
    } else if (base == 0)
        base = 10;
    s32 value = 0;
    for (s32 i = 0; *text; text++, i++) {
        if (base == 16 && i == 8)
            break;
        char c = *text;
        s32 digit;
        if (c >= '0' && c <= '9')
            digit = c - '0';
        else if (c >= 'a' && c <= 'z')
            digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z')
            digit = c - 'A' + 10;
        else
            break;
        if (digit >= base)
            break;
        value = digit + value * base;
    }
    if (end)
        *end = text;
    return value * sign;
}

// A fixed-point number with "fraction" bits behind the point; digits 0 rounds to a whole number.
char *PFxtoa(char *to, s32 value, s32 digits, s32 fraction)
{
    if (digits == 0)
        value = (value + (1 << (fraction - 1))) & -(1 << fraction);
    s32 low = (value >> 31) << fraction;
    low += value & ((1 << fraction) - 1);
    u32 part;
    if (low < 0)
        part = -low & ((1 << fraction) - 1);
    else
        part = low;
    u64 rest = part;
    s32 whole = value / (1 << fraction);
    char *p;
    if (whole == 0) {
        if (value < 0)
            *to++ = '-';
        p = to;
        *p++ = '0';
    } else
        p = PItoa(to, whole, 0, 0);
    if (part || digits > 0) {
        *p++ = '.';
        if (digits > 0) {
            s32 half = 1 << (fraction - 1);
            for (s32 i = 0; i < digits; i++)
                half /= 10;
            rest += half;
        }
        s32 done = 0;
        u32 i;
        for (;;) {
            rest *= 10;
            *p++ = PHexDigs[(u32)(rest >> fraction) % 10];
            done++;
            if (rest == 0) {
fill:
                i = done;
                break;
            }
            if (digits > done)
                continue;
            goto fill;
        }
        for (; digits > (s32)i; i++)
            *p++ = '0';
        *p = 0;
    }
    return p;
}

char *PUtoa(char *to, u32 value, s32 fill, s32 width)
{
    char digits[34];
    char *p = digits;
    do {
        *p = "0123456789abcdefghijklmnopqrstuvwxyz"[value % 10];
        value /= 10;
        p++;
    } while (value);
    s32 count = p - digits;
    s32 left = width;
    while (left > count) {
        *to++ = fill;
        left--;
    }
    s32 i = count - 1;
    char *out = to;
    count += (s32)to;
    while ((s32)out != count)
        *out++ = digits[i--];
    *out = 0;
    return out;
}

char *PItoa(char *to, s32 value, s32 fill, s32 width)
{
    if (value < 0) {
        char *end = PUtoa(to + 1, -value, fill, width - 1);
        if (fill && width && to[1] == fill) {       // the sign stands behind the fill
            char *p = to + 1;
            while (p[1] == fill)
                p++;
            *p = '-';
        } else
            *to = '-';
        return end;
    }
    return PUtoa(to, value, fill, width);
}

s32 PMemCmp(const void *first, const void *second, u32 size)
{
    const u8 *a = (const u8 *)first, *b = (const u8 *)second;
    u32 i, words;
    if (!(((u32)a | (u32)b) & 3)) {
        if (size > 4) {
            words = size >> 2;
            for (i = 0; i != words; ) {
                i++;
                if (*(const u32 *)a != *(const u32 *)b)
                    break;
                a += 4;
                b += 4;
                size -= 4;
            }
        }
    }
    while (size--) {
        if (*a != *b)
            return *a - *b;
        a++;
        b++;
    }
    return 0;
}

// Both return the end of what they wrote.
void *PMemMove(void *target, const void *source, u32 size)
{
    char *to = (char *)target;
    const char *from = (const char *)source;
    if (to == from)
        return to + size;
    if (from < to && to < from + size) {
        from += size;
        to += size;
        while (size--)
            *--to = *--from;
    } else
        while (size--)
            *to++ = *from++;
    return to;
}

void *PMemCopy(void *to, const void *from, u32 size)
{
    return PMemMove(to, from, size);
}

void *PMemSet(void *target, u32 value, u32 size)
{
    u8 *to = (u8 *)target;
    value |= value << 8;
    value |= value << 16;
    if ((u32)to & 3) {
        u32 lead = (4 - (u32)to) & 3;
        if (lead > size)
            lead = size;
        size -= lead;
        while (lead--)
            *to++ = value;
    }
    u32 tail = size & 3;
    for (s32 words = size >> 2; words; words--, to += 4)
        *(u32 *)to = value;
    for (u8 *end = to + tail; to != end;)
        *to++ = value;
}

void PMemSet16(void *target, u32 value, u32 count)
{
    u16 *to = (u16 *)target;
    if (count == 0)
        return;
    value |= value << 16;
    if ((u32)to & 2) {
        *to++ = value;
        count--;
    }
    u32 odd = count & 1;
    count >>= 1;
    while (count--) {
        *(u32 *)to = value;
        to += 2;
    }
    if (odd)
        *to = value;
}

void _PDebug(const char *format, ...)
{
    va_list values;
    va_start(values, format);
    _PDebugV(format, values);
    va_end(values);
}

void *zcalloc(void *, u32 count, u32 size)
{
    return PAlloc(count * size);
}

void zcfree(void *, void *what)
{
    PFree(what);
}

// printf into a buffer. With "length" the buffer grows (and is made when there is none), its address is returned and the
// length stored; without it the end of the text is returned. %q: fixed point with the precision as its fraction bits,
// %Q: 16.16 with the precision as its digits, %S: 16-bit characters.
s32 PStrLen(const char *text) __attribute__((pure));   // the game keeps "format" in a register across the call

char *_psprintf(char *start, u32 room, const char *format, va_list values, u32 *length)
{
    enum { ZERO = 1, SPACE = 2, ALTERNATE = 4, PLUS = 8, LONG = 0x10, LONG_LONG = 0x20, LEFT = 0x40 };
    char buffer[66];
    if (length && !start) {
        room = (PStrLen(format) * 2 + 15) & ~15;
        start = new char[room + 1];
        if (!start) {
            *length = 0;
            return 0;
        }
    }
    char *out = start;
    while (*format && room) {
        const char *percent = format;
        if (*format != '%' || !format[1]) {
            u32 used = out - start;
            if (room == used && length) {
                char *bigger = new char[used + 17];
                if (!bigger)
                    break;
                PMemCopy(bigger, start, used);
                out = bigger + used;
                delete[] start;
                start = bigger;
                room = used + 16;
            }
            *out++ = *format++;
            continue;
        }
        u32 flags = 0;
        for (;;) {
            format++;
            switch (*format) {
            case ' ': flags |= SPACE; continue;
            case '+': flags |= PLUS; continue;
            case '-': flags |= LEFT; continue;
            case '#': flags |= ALTERNATE; continue;
            case '0':
                if (flags & ZERO)
                    break;
                flags |= ZERO;
                continue;
            }
            break;
        }
        s32 width, precision = -1;
        if (*format == '*') {
            width = va_arg(values, s32);
            format++;
        } else if (*format >= '0' && *format <= '9')
            width = PAtoi(format, &format, 10);
        else
            width = -1;
        if (*format == '.') {
            format++;
            if (*format == '*') {
                precision = va_arg(values, s32);
                format++;
            } else if (*format >= '0' && *format <= '9')
                precision = PAtoi(format, &format, 10);
        }
        switch (*format) {
        case 'L':
        case 'l':
            if (format[1] == *format) {
                flags |= LONG_LONG;
                format += 2;
            } else {
                flags |= LONG;
                format++;
            }
            break;
        case 'h':
            if (format[1] == 'h')
                format++;
        case 'j':
        case 't':
        case 'z':
            format++;
            break;
        }

        char *text = buffer;
        s32 count;
        switch (*format) {
        case '%': {
            const char *p = format;
            *out = '%';
            format = p + 1;
            out++;
            continue;
        }
        case 'n':                               // the letter itself comes out as text after it
            *va_arg(values, s32 *) = out - start;
            continue;
        case 'c':
            buffer[0] = va_arg(values, s32);
            count = 1;
            break;
        case 'S':
            flags |= LONG;
        case 's':
            text = va_arg(values, char *);
            if (precision >= 0)
                count = precision;
            else
                count = 0;
            if (!text) {
                flags &= ~LONG;
                text = (char *)"(null)";
                if (count == 0)
                    count = 6;
            } else if ((flags & LONG) && count == 0) {
                const u16 *end = (const u16 *)text;
                while (*end)
                    end++;
                count = end - (const u16 *)text;
            }
            break;
        case 'd':
        case 'i':
            if (precision != -1) {
                flags |= ZERO;
                width = precision;
            }
            count = PItoa(buffer, va_arg(values, s32), 0, 0) - buffer;
            if (precision == 0 && buffer[0] == '0') {
                format++;
                continue;
            }
            break;
        case 'u':
            if (precision != -1) {
                flags |= ZERO;
                width = precision;
            }
            count = PUtoa(buffer, va_arg(values, u32), 0, 0) - buffer;
            if (precision == 0 && buffer[0] == '0') {
                format++;
                continue;
            }
            break;
        case 'p':
            flags |= ALTERNATE;
        case 'X':
        case 'x': {
            if (precision != -1) {
                flags |= ZERO;
                width = precision;
            }
            const char *digits = *format == 'X' ? PHexDigsU : PHexDigs;
            text = buffer + 65;
            *text = 0;
            u32 value = va_arg(values, u32);
            do {
                *--text = digits[value & 15];
                value >>= 4;
            } while (value);
            if (precision == 0 && *text == '0') {
                format++;
                continue;
            }
            count = 0;
            if (flags & ALTERNATE) {
                count = PStrLen(text);
                if (flags & ZERO)
                    for (; width > count; count++)
                        *--text = '0';
                *--text = *format == 'X' ? 'X' : 'x';
                *--text = '0';
                count += 2;
            }
            break;
        }
        case 'O':
        case 'o': {
            if (precision != -1) {
                precision++;
                flags |= ZERO;
                width = precision;
            }
            text = buffer + 65;
            *text = 0;
            u32 value = va_arg(values, u32);
            do {
                *--text = PHexDigs[value & 7];
                value >>= 3;
            } while (value);
            if (precision == 0 && *text == '0') {
                format++;
                continue;
            }
            count = 0;
            if ((flags & (ALTERNATE | ZERO)) == (ALTERNATE | ZERO)) {
                count = PStrLen(text);
                do {
                    *--text = '0';
                    count++;
                } while (width > count);
            } else if (flags & ALTERNATE)
                *--text = '0';
            break;
        }
        case 'q': {
            s32 value = va_arg(values, s32);
            s32 fraction = precision != -1 ? precision : 16;
            count = PFxtoa(buffer, value, value & ((1 << fraction) - 1) ? 6 : 0, fraction) - buffer;
            break;
        }
        case 'Q': {
            s32 value = va_arg(values, s32);
            if (precision == -1)
                precision = 6;
            count = PFxtoa(buffer, value, precision, 16) - buffer;
            break;
        }
        default:
            while (percent <= format)
                *out++ = *percent++;
            format++;
            continue;
        }

        if (count == 0)
            count = PStrLen(text);
        s32 size = count >= width ? count : width;
        if (length && room <= size + (out - start)) {
            room = (size + (out - start) + 17) & ~15;
            char *bigger = new char[room + 1];
            if (!bigger)
                break;
            PMemCopy(bigger, start, out - start);
            out = bigger + (out - start);
            if (!start)
                start = bigger;
            else {
                delete[] start;
                start = bigger;
            }
        } else if (room < size + (out - start)) {
            if (count < width) {
                if (room >= (u32)count)
                    width = count;
                else {
                    count = room;
                    if ((s32)room < width)
                        width = count;
                }
            } else
                count = room;
        }
        if (width > count && !(flags & LEFT)) {
            char fill = flags & ZERO ? '0' : ' ';
            for (s32 i = count; i < width; i++)
                *out++ = fill;
        }
        if ((*format == 's' || *format == 'S') && (flags & LONG)) {
            const u16 *wide = (const u16 *)text;
            for (s32 i = 0; i < count && *wide; i++)
                *out++ = *wide++;
        } else
            for (s32 i = 0; i < count && *text; i++)
                *out++ = *text++;
        if (count < width && (flags & LEFT)) {
            char fill = flags & ZERO ? '0' : ' ';
            for (s32 i = width; i > count; i--)
                *out++ = fill;
        }
        format++;
    }
    if (!room && !length) {
        *--out = 0;
        start = out;
        return start;
    }
    u32 used = out - start;
    if (used < room)
        *out = 0;
    if (!length)
        start = out;
    else
        *length = used;
    return start;
}

char *PSprintf(char *to, const char *format, ...)
{
    va_list values;
    va_start(values, format);
    char *end = _psprintf(to, 0xffffffff, format, values, 0);
    va_end(values);
    return end;
}

// Each byte's top bit: set when the byte is not 0.
#define USED_BYTES(word) ((((word) & 0x7f7f7f7f) + 0x7f7f7f7f | (word)) & 0x80808080)

// Both are written out where they are used: as functions they would work on copies of "to".
#define SKIP_TO_END(text)                               \
    text--;                                             \
    do {                                                \
        text++;                                         \
        if (((u32)text & 3) == 0) {                     \
            u32 word;                                   \
            do {                                        \
                word = *(const u32 *)text;              \
                text += 4;                              \
            } while (USED_BYTES(word) == 0x80808080);   \
            text -= 4;                                  \
        }                                               \
    } while (*text)

#define COPY_TEXT(to, from)                                             \
    const char *p = from;                                               \
    if (((u32)to | (u32)from) & 3) {                                    \
        if (((u32)to ^ (u32)from) & 3) {                                \
            while (*from)                                               \
                *to++ = *from++;                                        \
            *to = 0;                                                    \
            return to;                                                  \
        }                                                               \
        u32 lead = (4 - (u32)to) & 3;                                   \
        while (*p && lead) {                                            \
            *to++ = *p++;                                               \
            lead--;                                                     \
        }                                                               \
    }                                                                   \
    while (*p) {                                                        \
        u32 word = *(const u32 *)p;                                     \
        u32 used = USED_BYTES(word);                                    \
        if (used == 0x80808080) {                                       \
            p += 4;                                                     \
            *(u32 *)to = word;                                          \
            to += 4;                                                    \
        } else {                                                        \
            if (used & 0x80) {                                          \
                *to++ = word;                                           \
                if (used & 0x8000) {                                    \
                    *to++ = word >> 8;                                  \
                    if (used & 0x800000)                                \
                        *to++ = word >> 16;                             \
                }                                                       \
            }                                                           \
            break;                                                      \
        }                                                               \
    }                                                                   \
    *to = 0;                                                            \
    return to

char *PStrCat(char *to, const char *from)
{
    SKIP_TO_END(to);
    COPY_TEXT(to, from);
}

s32 PStrCaseCmp(const char *a, const char *b)
{
    const u8 *x = (const u8 *)a, *y = (const u8 *)b;
    while (*x && *y) {
        if (_PCharLCaseMap[*x] != _PCharLCaseMap[*y])
            break;
        x++;
        y++;
    }
    return _PCharLCaseMap[*x] - _PCharLCaseMap[*y];
}

char *PStrChr(const char *text, s32 what)
{
    const char *p = text;
    while (*p != what && *p)
        p++;
    return *p == what ? (char *)p : 0;
}

s32 PStrCmp(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (*a != *b)
            break;
    return *a - *b;
}

static inline char *CopyText(char *to, const char *from)
{
    COPY_TEXT(to, from);
}

char *PStrCpy(char *to, const char *from)
{
    return CopyText(to, from);
}

char *PStrCpyN(char *to, const char *from, u32 size)
{
    u32 i;
    for (i = 0; i < size && *from; i++)
        *to++ = *from++;
    char *fill = to;
    while (i < size) {
        *fill++ = 0;
        i++;
    }
    return to;
}

char *PStrDup(const char *text)
{
    char *copy = (char *)PAlloc(PStrLen(text) + 1);
    if (copy)
        PStrCpy(copy, text);
    return copy;
}

s32 PStrLen(const char *text)
{
    const char *start = text;
    SKIP_TO_END(text);
    return text - start;

}

char *PStrRChr(const char *text, s32 what)
{
    for (const char *p = text + PStrLen(text); p > text; )
        if (*--p == what)
            return (char *)p;
    return 0;
}

}

s32 PStrStrI(const char *in, const char *what)
{
    s32 length = PStrLen(what);
    if (length == 0)
        return -1;
    for (const char *p = in; *p; p++) {
        if (*p != *what)
            continue;
        s32 i;
        for (i = 1; i < length; i++) {
            if (!p[i])
                return what[i] ? -1 : p - in;
            if (p[i] != what[i])
                break;
        }
        if (i == length)
            return p - in;
    }
    return -1;
}

const char *PStrStr(const char *in, const char *what)
{
    s32 at = PStrStrI(in, what);
    if (at < 0)
        return 0;
    return in + at;
}

extern "C" {

u32 PSwap32(u32 value)
{
    return value << 24 | (value & 0xff00) << 8 | (value >> 8 & 0xff00) | value >> 24;
}

static void *_p_tls_user_data;

void PSetTls(void *data)
{
    _p_tls_user_data = data;
}

void *PGetTls()
{
    return _p_tls_user_data;
}

}
