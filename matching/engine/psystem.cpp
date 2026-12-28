#include "pdisplay.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>

void PSleep(s32 ms)
{
    usleep(ms * 1000);
}

s32 PTickCount()
{
    timeval now;
    gettimeofday(&now, 0);
    return now.tv_sec * 1000 + now.tv_usec / 1000 - 1187194880;
}

static s32 g_logStarted;

void _PDebugV(const char *format, va_list values)
{
    char text[512];
    _psprintf(text, sizeof(text), format, values, 0);
    printf(text);
    FILE *file;
    if (g_logStarted) {
        file = fopen("/tmp/log.debug", "a");
    } else {
        file = fopen("/tmp/log.debug", "w");
        g_logStarted = 1;
    }
    if (file) {
        fprintf(file, "%s\n", text);
        fclose(file);
    }
}
