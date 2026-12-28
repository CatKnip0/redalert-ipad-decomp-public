#include "types.h"
#include <string.h>
#include <sys/sysctl.h>
#include <unistd.h>

extern "C" void PStrCpyN(char *to, const char *from, int size);
s32 Net_GetLocalIPAddress();
u32 Net_GetLocalIPSwapped();
void Net_GetHostName(char *name, int size);

char *Net_CreatePlayerName()
{
    char *name = new char[15];
    Net_GetHostName(name, 15);
    name[14] = 0;
    return name;
}

bool Device_IsCapableHardware()
{
    size_t size;
    char model[256];
    sysctlbyname("hw.machine", NULL, &size, NULL, 0);
    sysctlbyname("hw.machine", model, &size, NULL, 0);
    if (strcmp(model, "i386") == 0 || strcmp(model, "iPhone1,1") == 0 || strcmp(model, "iPod1,1") == 0)
        return false;
    return true;
}

u32 Net_GetLocalIPSwapped()
{
    s32 ip = Net_GetLocalIPAddress();
    return ip << 24 | (u32)ip >> 24 | (ip << 8 & 0xff0000) | ((u32)ip >> 8 & 0xff00);
}

bool Net_HasUsableAddress()
{
    u32 ip = Net_GetLocalIPSwapped();
    if (ip == 0x7f000001 || ip == 0x100007f || ip == 0 || ip == 0xffffffff)
        return false;
    return (ip & 0xe0000000) != 0xe0000000;
}

void Net_GetHostName(char *name, int size)
{
    char host[256];
    gethostname(host, sizeof host);
    PStrCpyN(name, host, size);
}
