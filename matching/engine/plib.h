// What the engine library's files use from its own standard library.
#ifndef ENGINE_PLIB_H
#define ENGINE_PLIB_H
#include "types.h"
#include <stdarg.h>

extern "C" {
    void PAssert(const char *what, const char *file, s32 line);
    s32 PAtoi(const char *text, const char **end, s32 base);
    char *PFxtoa(char *to, s32 value, s32 digits, s32 fraction);
    char *PUtoa(char *to, u32 value, s32 fill, s32 width);
    char *PItoa(char *to, s32 value, s32 fill, s32 width);
    s32 PMemCmp(const void *a, const void *b, u32 size);
    void *PMemMove(void *to, const void *from, u32 size);
    void *PMemCopy(void *to, const void *from, u32 size);
    void *PMemSet(void *to, u32 value, u32 size);
    void PMemSet16(void *to, u32 value, u32 count);
    void _PDebugV(const char *format, va_list values);
    void _PDebug(const char *format, ...);
    char *_psprintf(char *to, u32 room, const char *format, va_list values, u32 *length);
    char *PSprintf(char *to, const char *format, ...);
    char *PStrCat(char *to, const char *from);
    s32 PStrCaseCmp(const char *a, const char *b);
    char *PStrChr(const char *text, s32 what);
    s32 PStrCmp(const char *a, const char *b);
    char *PStrCpy(char *to, const char *from);
    char *PStrCpyN(char *to, const char *from, u32 size);
    char *PStrDup(const char *text);
    s32 PStrLen(const char *text);
    char *PStrRChr(const char *text, s32 what);
    u32 PSwap32(u32 value);
    void PSetTls(void *data);
    void *PGetTls();
    void *PAlloc(u32 size);
    void *PAllocZ(u32 size);
    void PFree(void *what);
}
s32 PStrStrI(const char *in, const char *what);         // the position, -1 when it is not there
const char *PStrStr(const char *in, const char *what);

#define TAG_IS(p, a, b, c, d) ((p)[0] == a && (p)[1] == b && (p)[2] == c && (p)[3] == d)
#endif
