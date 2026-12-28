// CAutoVec: the game's growing array.
#ifndef MATCHING_AUTOVEC_H
#define MATCHING_AUTOVEC_H
#include "types.h"

extern "C" void *PMemCopy(void *to, const void *from, u32 size);
extern "C" void *PMemSet(void *to, s32 value, u32 size);

template <class T> class CAutoVec {
public:
    CAutoVec(s32 size, s32 more)
    {
        capacity = size;
        grow = more;
        items = new T[capacity];
        last = -1;
    }
    ~CAutoVec() { Free(); }
    void Free()
    {
        if (items) {
            delete[] items;
            items = 0;
            capacity = 0;
            last = 0;
            grow = 0;
        }
    }
    virtual void Clear() { last = -1; }     // the only entry of the vtable
    s32 getLength() const { return last + 1; }
    T &operator[](s32 i) { return items[i]; }
    s32 Push(T item)
    {
        if (capacity - last <= 1) {
            T *more = new T[capacity + grow];
            PMemCopy(more, items, (last + 1) * sizeof(T));
            if (items)
                delete[] items;
            items = more;
            capacity += grow;
        }
        last++;
        items[last] = item;
        return last;
    }
    void RemoveAt(s32 i)
    {
        if (i > last)
            return;
        if (i < last)
            items[i] = items[last];
        last--;
    }
    T *items;                           // 0x04
    s32 capacity;                       // 0x08
    s32 last;                           // 0x0c
    s32 grow;                           // 0x10
};
#endif
