#include "gapi.h"
#include <string.h>

namespace GAPI {

GameConnectorBT::GameConnectorBT(int buffer_size)
{
    m_buffer_size = buffer_size;
    m_socket = 0;
}

void GameConnectorBT::DeleteSocket()
{
    if (m_socket) {
        delete m_socket;
        m_socket = 0;
    }
}

void GameConnectorBT::Cancel()
{
    if (m_socket) {
        m_socket->DismissPicker();
        m_socket->Close();
    }
    DeleteSocket();
}

int GameConnectorBT::Poll(GameConnection *connection)
{
    if (!m_socket)
        return 0;
    int r = m_socket->PollConnect();
    if (r > 0) {
        connection->SetSocket(m_socket);
        m_socket = 0;
    }
    return r;
}

int GameConnectorBT::Open(const char *id, const char *name)
{
    if (!m_socket)
        m_socket = SocketBt::Create(m_buffer_size);
    return m_socket->Connect(id, name);
}

GameConnectorBT::~GameConnectorBT()
{
    DeleteSocket();
}

}
