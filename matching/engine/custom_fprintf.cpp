// fprintf for TinyXML, which writes to the engine's files.
#include <stdarg.h>
#include "pfile.h"

extern "C" {
void PMemSet(void *to, u32 value, u32 size);
s32 PStrLen(const char *text);
int vsprintf(char *, const char *, va_list);
}

static inline s32 Min(s32 a, s32 b)
{
    return a < b ? a : b;
}

void custom_fprintf(PFile *file, const char *format, ...)
{
    char text[1024];
    PMemSet(text, 0, sizeof text);
    va_list list;
    va_start(list, format);
    vsprintf(text, format, list);
    va_end(list);
    file->Write(&text[0], Min(PStrLen(text), 1024));
}
