// The constructors and destructors of the SDK's application classes, as the program's core (redalert.cpp) holds them.
#include "sdk.h"

struct SDKMIDletCopy : SDKMIDlet { SDKMIDletCopy(); ~SDKMIDletCopy(); virtual s32 Init(); };

SDKMIDletCopy::SDKMIDletCopy()
{
}

SDKMIDletCopy::~SDKMIDletCopy()
{
}
