#include "gapi.h"
#include <string.h>

namespace GAPI {

s8 GameConnection::IsConnected()
{
    if (!m_socket)
        return false;
    return m_socket->IsConnected() != 0;
}

void GameConnection::Close()
{
    if (m_socket) {
        m_socket->Close();
        delete m_socket;
        m_socket = 0;
        m_peer->AttachTo(0);
    }
}

void GameConnection::SetSocket(Socket *socket)
{
    Close();
    m_socket = socket;
    m_peer->AttachTo(socket);
}

int GameConnection::FlushSendBuffer()
{
    return m_peer->FlushSendBuffer();
}

int GameConnection::SendMsg(const void *data, u16 size)
{
    return m_peer->SendPacket(data, size, true);
}

void GameConnection::GetMsg(void **data, u16 *size)
{
    m_peer->GetNextPacket(data, size);
}

int GameConnection::GetMsgCount()
{
    return m_peer->GetAvailablePacketCount();
}

int GameConnection::ReceiveData()
{
    return m_peer->Receive();
}

GameConnection::~GameConnection()
{
    Close();
    if (m_peer) {
        delete m_peer;
        m_peer = 0;
    }
}

GameConnection::GameConnection(int receive_size, int send_size)
{
    m_socket = 0;
    m_peer = new DTPeer(receive_size, send_size);
}

}
