#include "pdisplay.h"

class PTicker {
public:
    PTicker();
    s32 operator()() const;
    s32 start, v04, v08;
};

PTicker::PTicker()
{
    start = PTickCount();
    v04 = 0;
    v08 = 0;
}

s32 PTicker::operator()() const
{
    return PTickCount() - start;
}
