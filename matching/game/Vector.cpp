// The SDK's growing list of pointers, shaped after Java's Vector.
#include "sprites.h"
#include "sdk.h"


s32 Vector::Size()
{
    return count;
}

void *Vector::ElementAt(s32 index)
{
    if (index >= 0 && index < count) return items[index];
    return 0;
}

void Vector::Init(s32 room, s32 step)
{
    void **block = (void **)newArrFunc(4, room);
    capacity = room;
    increment = step;
    count = 0;
    items = block;
}

void Vector::Grow()
{
    if (increment == 0)
        capacity *= 2;
    else
        capacity += increment;
    void **bigger = (void **)newArrFunc(4, capacity);
    for (s32 i = 0; i < count; i++) bigger[i] = items[i];
    deleteArrFunc(items);
    items = bigger;
}

void Vector::AddElement(void *element)
{
    if (capacity == count) Grow();
    items[count++] = element;
}

Vector::~Vector()
{
    deleteArrFunc(items);
}

Vector::Vector()
{
    Init(1, 0);
}
