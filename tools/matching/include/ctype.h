/* Darwin's <ctype.h> as far as it shapes the code: static inline tests over the default rune table. */
#ifndef STUB_CTYPE_H
#define STUB_CTYPE_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { unsigned min, max, map; unsigned *types; } _RuneEntry;
typedef struct { int nranges; _RuneEntry *ranges; } _RuneRange;
typedef struct {
    char magic[8], encoding[32];
    void *sgetrune, *sputrune;
    int invalid_rune;
    unsigned runetype[256];
    int maplower[256], mapupper[256];
} _RuneLocale;
extern _RuneLocale _DefaultRuneLocale;
int __maskrune(int, unsigned long);
int __tolower(int);
int __toupper(int);
static __inline int isascii(int c) { return (c & ~0x7F) == 0; }
static __inline int __istype(int c, unsigned long f)
{
    return isascii(c) ? !!(_DefaultRuneLocale.runetype[c] & f) : !!__maskrune(c, f);
}
static __inline int __isctype(int c, unsigned long f)
{
    return (c < 0 || c >= 256) ? 0 : !!(_DefaultRuneLocale.runetype[c] & f);
}
static __inline int isalpha(int c) { return __istype(c, 0x100L); }
static __inline int isalnum(int c) { return __istype(c, 0x100L | 0x400L); }
static __inline int isspace(int c) { return __istype(c, 0x4000L); }
static __inline int isdigit(int c) { return __isctype(c, 0x400L); }
static __inline int tolower(int c) { return __tolower(c); }
static __inline int toupper(int c) { return __toupper(c); }
#ifdef __cplusplus
}
#endif
#endif