// CPriorityQueue: the engine's binary heap. items[1] is the smallest, items[0] is not used.
#ifndef MATCHING_PRIORITY_QUEUE_H
#define MATCHING_PRIORITY_QUEUE_H
#include "autovec.h"

template <class T> class CPriorityQueue {
public:
    typedef int (*Compare)(const T *a, const T *b);
    CPriorityQueue(Compare compare_with, s32 size, s32 more)
        : items(0), v08(0), v0c(0), compare(compare_with), capacity(size), count(0), grow(more)
    {
        items = new T[capacity];
    }
    virtual ~CPriorityQueue()
    {
        if (items)
            delete[] items;
        items = 0;
        capacity = 0;
        count = 0;
        grow = 0;
    }
    virtual void MoveLft(s32 to, s32 from) { items[to] = items[from]; }
    virtual void SetEl(s32 at, const T &item) { items[at] = item; }
    virtual void ClrEl(s32 at) {}
    virtual void RemoveAt(s32 at);
    void Push(const T &item);
    T DeQ();
    s32 Find(const T &item);
    bool IsUsed(s32 at)
    {
        if (at > 0)
            return at <= count;
        return false;
    }

    T *items;                           // 0x04
    s32 v08, v0c;                       // 0x08
    Compare compare;                    // 0x10
    s32 capacity;                       // 0x14
    s32 count;                          // 0x18
    s32 grow;                           // 0x1c
};

template <class T> void CPriorityQueue<T>::Push(const T &item)
{
    if (count == capacity - 1) {
        T *more = new T[capacity + grow];
        PMemCopy(more, items, (count + 1) * sizeof(T));
        if (items)
            delete[] items;
        items = more;
        capacity += grow;
    }
    s32 at = ++count;
    if (at > 1) {
        s32 parent = at >> 1;
        while (compare(&items[parent], &item) > 0) {
            MoveLft(at, parent);
            at = parent;
            parent = at >> 1;
            if (!parent)
                break;
        }
    }
    SetEl(at, item);
}

template <class T> T CPriorityQueue<T>::DeQ()
{
    if (count == 0)
        return items[0];
    ClrEl(1);
    T top = items[1];
    T *last = &items[count];
    count--;
    s32 child = 2, at = 1;
    for (; child <= count; child = at * 2) {
        if (child != count && compare(&items[child + 1], &items[child]) < 0)
            child++;
        if (compare(last, &items[child]) <= 0)
            break;
        MoveLft(at, child);
        at = child;
    }
    MoveLft(at, count + 1);
    return top;
}

template <class T> s32 CPriorityQueue<T>::Find(const T &item)
{
    if (count) {
        for (s32 i = 1; i <= count; i++) {
            if (items[i] == item)
                return i;
        }
    }
    return -1;
}

// As in the game: the next pair of children is found by doubling the left one, even after the right one was taken, and
// the item that fills the gap is not told its new index.
template <class T> void CPriorityQueue<T>::RemoveAt(s32 at)
{
    if (count == 0 || !IsUsed(at))
        return;
    ClrEl(at);
    T *last = &items[count];
    count--;
    s32 i = at;
    for (s32 left = at * 2; left <= count; left *= 2) {
        s32 child = left;
        if (left != count && compare(&items[left + 1], &items[left]) < 0)
            child++;
        if (compare(last, &items[child]) <= 0)
            break;
        MoveLft(i, child);
        i = child;
    }
    items[i] = *last;
}
#endif
