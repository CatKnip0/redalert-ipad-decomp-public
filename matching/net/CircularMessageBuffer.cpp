#include "gapi.h"
#include <string.h>

namespace GAPI {

void CircularMessageBuffer::Reset()
{
    m_write = 0;
    m_read = 0;
    m_end = m_capacity;
    m_count = 0;
}

void *CircularMessageBuffer::FitMessage(u16 size)
{
    u16 needed = size + 2;
    int total = needed;
    if (needed < size || total >= m_capacity)
        return 0;
    int start = m_write, end, wrap = m_end;
    if (start < m_read) {
        end = start + total;
        if (end >= m_read)
            return 0;
    } else {
        end = start + total;
        if (end > m_capacity) {
            if (total >= m_read)
                return 0;
            wrap = start;
            end = total;
            start = 0;
        }
    }
    *(u16 *)(m_data + start) = size;
    char *message = m_data;
    if (end >= wrap)
        m_end = end;
    else
        m_end = wrap;
    m_write = end;
    return (char *)(end + (int)message) - size;
}

void CircularMessageBuffer::FinishedWritingMessageData()
{
    m_count++;
}

int CircularMessageBuffer::GetAvailableMessageCount()
{
    return m_count;
}

void CircularMessageBuffer::ReadMessage(void **data, u16 *size)
{
    if (m_count == 0) {
        if (data)
            *data = 0;
        if (size)
            *size = 0;
    }
    m_read %= m_end;
    u16 length = *(u16 *)(m_data + m_read);
    m_read += 2;
    if (data)
        *data = m_data + m_read;
    if (size)
        *size = length;
    m_read += length;
    m_count--;
}

void CircularMessageBuffer::ReadData(void **data, u16 *size, s8 peek)
{
    if (m_read == m_write) {
        if (data)
            *data = 0;
        if (size)
            *size = 0;
        return;
    }
    int end = m_write;
    if (m_read > end)
        end = m_capacity;
    u16 length = end - m_read;
    if (data)
        *data = m_data + m_read;
    if (size)
        *size = length;
    if (!peek)
        m_read += length;
}

int CircularMessageBuffer::SkipData(u16 size)
{
    if (m_read == m_write)
        return 0;
    int end = m_write;
    if (end < m_read)
        end += m_capacity;
    if (end - m_read < size)
        size = end - m_read;
    m_read = (m_read + size) % m_capacity;
    return size;
}

int CircularMessageBuffer::GetMaxSize()
{
    return m_capacity;
}

int CircularMessageBuffer::WriteData(const void *data, u16 size)
{
    int limit = m_read;
    if (limit <= m_write)
        limit += m_capacity;
    if (m_write + size >= limit)
        return 0;
    if (m_write + size > m_capacity) {
        int first = m_capacity - m_write;
        memcpy(m_data + m_write, data, first);
        m_write = (m_write + first) % m_capacity;
        if (size == first)
            return size;
        memcpy(m_data + m_write, (const char *)data + first, size - first);
        m_write = (m_write + size - first) % m_capacity;
    } else {
        memcpy(m_data + m_write, data, size);
        m_write = (m_write + size) % m_capacity;
    }
    return size;
}

CircularMessageBuffer::~CircularMessageBuffer()
{
    if (m_data) {
        delete[] m_data;
        m_data = 0;
    }
}

CircularMessageBuffer::CircularMessageBuffer(unsigned long capacity)
{
    m_data = new char[capacity];
    m_capacity = capacity;
    Reset();
}

}
