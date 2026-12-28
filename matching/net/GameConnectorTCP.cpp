#include "gapi.h"
#include <string.h>

namespace GAPI {

GameConnectorTCP::GameConnectorTCP()
{
    m_listen = 0;
    m_client = 0;
    m_udp = 0;
    m_beacons = 0;
    m_packet = 0;
    m_countdown = -1;
    m_interval = -1;
    m_beacon = 0;
    m_beacon_size = 0;
}

int GameConnectorTCP::SendBroadcast(const void *data, u16 size)
{
    if (!m_udp || !m_udp->IsConnected())
        return -1;
    static_cast<Socket *>(m_udp)->Send(data, size);
    return 1;
}

int GameConnectorTCP::TickBroadcast()
{
    if (m_countdown > 0 && --m_countdown == 0) {
        m_countdown = m_interval;
        return SendBroadcast(m_beacon, m_beacon_size);
    }
    return 0;
}

void GameConnectorTCP::SetBeacon(const void *data, u16 size)
{
    m_beacon = data;
    m_beacon_size = size;
}

void GameConnectorTCP::SetBeaconInterval(u16 frames)
{
    m_interval = frames;
    m_countdown = frames;
}

void GameConnectorTCP::Close()
{
    if (m_listen)
        m_listen->Close();
    if (m_client)
        m_client->Close();
    if (m_udp)
        m_udp->Close();
    m_port = -1;
    m_udp_port = -1;
    m_interval = -1;
    m_countdown = -1;
    if (m_beacons)
        m_beacons->Reset();
    if (m_packet)
        m_packet->ResetCursor();
}

void GameConnectorTCP::DeleteSockets()
{
    Close();
    if (m_listen) {
        delete m_listen;
        m_listen = 0;
    }
    if (m_client) {
        delete m_client;
        m_client = 0;
    }
    if (m_udp) {
        delete m_udp;
        m_udp = 0;
    }
    if (m_beacons) {
        delete m_beacons;
        m_beacons = 0;
    }
    if (m_packet) {
        delete m_packet;
        m_packet = 0;
    }
}

void GameConnectorTCP::PopBeacon(void **data, u16 *size)
{
    m_beacons->ReadMessage(data, size);
}

int GameConnectorTCP::GetBeaconCount()
{
    return m_beacons->GetAvailableMessageCount();
}

int GameConnectorTCP::ReceiveBeacon()
{
    if (!m_udp || !m_udp->IsConnected())
        return -1;
    int n = m_udp->Recv(m_packet->GetBuffer(), m_packet->GetMaxSize());
    if (n > 0) {
        void *to = m_beacons->FitMessage(n);
        if (to) {
            memcpy(to, m_packet->GetBuffer(), n);
            m_beacons->FinishedWritingMessageData();
        }
    }
    return n;
}

int GameConnectorTCP::PollConnect(GameConnection *connection)
{
    int r = m_client->Poll();
    if (r > 0) {
        connection->SetSocket(m_client);
        m_client = new SocketTcp();
    }
    return r;
}

GameConnectorTCP::~GameConnectorTCP()
{
    DeleteSockets();
}

int GameConnectorTCP::ConnectTo(GameAddress *address, GameConnection *connection)
{
    char text[32];
    address->ToString(text);
    return m_client->ConnectTo(text);
}

int GameConnectorTCP::InitClient(u32 port, int buffer_size, int packet_size)
{
    Close();
    if (!m_udp)
        m_udp = new SocketUdp();
    if (m_udp->InitBroadcastSocket(port) < 0)
        return -1;
    m_udp_port = port;
    if (!m_client)
        m_client = new SocketTcp();
    if (m_packet && m_packet->GetMaxSize() != packet_size) {
        delete m_packet;
        m_packet = 0;
    }
    if (!m_packet)
        m_packet = new MemoryStream(packet_size);
    m_packet->ResetCursor();
    if (m_beacons && m_beacons->GetMaxSize() != buffer_size) {
        delete m_beacons;
        m_beacons = 0;
    }
    if (!m_beacons)
        m_beacons = new CircularMessageBuffer(buffer_size);
    m_beacons->Reset();
    return 0;
}

GameAddress *GameConnectorTCP::CreateLocalAddress()
{
    GameAddressTCP *address = new GameAddressTCP();
    address->m_ip = Net_GetLocalIPSwapped();
    address->m_port = m_port;
    return address;
}

int GameConnectorTCP::PollAccept(GameConnection *connection)
{
    int r = m_listen->Accept(m_client);
    if (r > 0) {
        connection->SetSocket(m_client);
        m_client = new SocketTcp();
    }
    return r;
}

int GameConnectorTCP::Listen(u16 port, u16 broadcast_port)
{
    Close();
    if (!m_listen)
        m_listen = new SocketTcp();
    if (m_listen->Listen(port) < 0)
        return -1;
    m_port = port;
    if (!m_client)
        m_client = new SocketTcp();
    if (!m_udp)
        m_udp = new SocketUdp();
    if (m_udp->InitBroadcastSocket(broadcast_port) < 0)
        return -1;
    m_udp_port = port;
    m_interval = -1;
    m_countdown = -1;
    return 0;
}

}
