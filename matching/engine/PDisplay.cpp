#include "pdisplay.h"

PDisplay::~PDisplay()
{
}

s32 PDisplay::Activate(s32)
{
    return 1;
}

s32 PDisplay::ReConfigure(void *)
{
    return 1;
}

s32 PDisplay::Begin()
{
    return 1;
}

void PDisplay::End()
{
}

s32 PDisplay::GetSupportedOrientations()
{
    return 0;
}

s32 PDisplay::GetCurrentOrientation()
{
    return 1;
}

s32 PDisplay::SetOrientation(PDisplayOrientations)
{
    return 0;
}
