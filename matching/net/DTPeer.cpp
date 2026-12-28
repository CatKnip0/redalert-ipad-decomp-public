#include "gapi.h"
#include <string.h>

namespace GAPI {

int DTPeer::SendRawData(const void *data, u16 size)
{
    int sent = 0;
    do {
        int n = m_socket->Send((const char *)data + sent, size - sent);
        if (n > 0)
            sent += n;
        else if (n == 0)
            break;
        else
            return -1;
    } while (sent < size);
    return sent;
}

int DTPeer::FlushSendBuffer()
{
    if (!m_socket || !m_socket->IsConnected() || !m_send)
        return -1;
    int sent = 0;
    void *data;
    u16 size;
    for (;;) {
        m_send->ReadData(&data, &size, true);
        if (!data)
            break;
        int n = SendRawData(data, size);
        if (n <= 0)
            return n;
        m_send->SkipData(n);
        sent += n;
        m_unsent -= n;
    }
    return sent;
}

int DTPeer::SendPacket(const void *data, u16 size, s8 buffered)
{
    if (!m_socket || !m_socket->IsConnected())
        return -1;
    m_unsent += size + 2;
    if (!buffered || !m_send) {
        int n = SendRawData(&size, 2);
        if (n > 0)
            n = SendRawData(data, size);
        return n;
    }
    for (;;) {
        if (m_send->WriteData(&size, 2) > 0)
            break;
        int n = FlushSendBuffer();
        if (n <= 0)
            return n;
    }
    for (;;) {
        if (m_send->WriteData(data, size) > 0)
            return 1;
        int n = FlushSendBuffer();
        if (n <= 0)
            return n;
    }
}

void DTPeer::GetNextPacket(void **data, u16 *size)
{
    m_receive->ReadMessage(data, size);
}

int DTPeer::GetAvailablePacketCount()
{
    return m_receive->GetAvailableMessageCount();
}

int DTPeer::Receive()
{
    if (!m_socket || !m_socket->IsConnected())
        return -1;
    for (;;) {
        s8 state = m_state;
        if (state == LENGTH) {
            int n = m_socket->Recv((char *)&m_size + 2 - m_left, m_left);
            if (n == 0)
                return 1;
            if (n <= 0)
                return -1;
            m_left -= n;
            if (m_left != 0)
                continue;
            m_state = SPACE;
        } else if (state == SPACE) {
            m_target = (char *)m_receive->FitMessage(m_size);
            if (!m_target)
                return 1;
            m_state = DATA;
            m_left = m_size;
        } else if (state == DATA) {
            int n = m_socket->Recv(m_target, m_left);
            if (n == 0)
                return 1;
            if (n <= 0)
                return -1;
            m_target += n;
            m_left -= n;
            if (m_left == 0) {
                m_state = LENGTH;
                m_left = 2;
                m_receive->FinishedWritingMessageData();
            }
        }
    }
}

void DTPeer::AttachTo(Socket *socket)
{
    m_socket = socket;
    m_state = LENGTH;
    m_left = 2;
    m_unsent = 0;
    m_receive->Reset();
    m_send->Reset();
}

DTPeer::~DTPeer()
{
    if (m_receive) {
        delete m_receive;
        m_receive = 0;
    }
    if (m_send) {
        delete m_send;
        m_send = 0;
    }
}

DTPeer::DTPeer(int receive_size, int send_size)
{
    m_receive = new CircularMessageBuffer(receive_size);
    if (send_size > 0)
        m_send = new CircularMessageBuffer(send_size);
    else
        m_send = 0;
    m_socket = 0;
}

}
