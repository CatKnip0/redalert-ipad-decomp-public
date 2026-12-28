#include "gapi.h"

namespace GAPI {

void MemoryStream::Init(void *buffer, unsigned long capacity)
{
    ResetCursor();
    m_capacity = capacity;
    m_buffer = (char *)buffer;
    m_owned = false;
}

MemoryStream::MemoryStream()
{
    Init(0, 0);
}

void MemoryStream::ResetCursor()
{
    m_position = 0;
    m_state = false;
}

void *MemoryStream::GetBuffer()
{
    return m_buffer;
}

int MemoryStream::GetMaxSize()
{
    return m_capacity;
}

void MemoryStream::Init(unsigned long capacity)
{
    m_position = 0;
    m_state = false;
    m_capacity = capacity;
    m_buffer = new char[capacity];
    m_owned = true;
}

MemoryStream::MemoryStream(unsigned long capacity)
{
    Init(capacity);
}

MemoryStream::~MemoryStream()
{
    if (m_owned) {
        delete[] m_buffer;
        m_buffer = 0;
    }
}

}
