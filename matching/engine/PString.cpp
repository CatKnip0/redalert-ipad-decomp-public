#include "types.h"

class PString {
public:
    struct StringRef {
        StringRef *unref();
        char *text;         // 0x00
        s32 room;
        u16 refs;           // 0x08
    };
    void Clear();
    StringRef *ref;         // 0x00
    u16 from, length;
};

PString::StringRef *PString::StringRef::unref()
{
    if (this && --refs == 0) {
        delete[] text;
        delete this;
        return 0;
    }
    return this;
}

void PString::Clear()
{
    ref->unref();
    ref = 0;
    from = 0;
    length = 0;
}
