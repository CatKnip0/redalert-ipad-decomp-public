// The network layer: sockets (TCP, UDP, Bluetooth), addresses, message buffers, and the connectors that set a game up.
#ifndef MATCHING_GAPI_H
#define MATCHING_GAPI_H
#include "types.h"
#include <netinet/in.h>

s32 Net_GetLocalIPAddress();
u32 Net_GetLocalIPSwapped();

namespace GAPI {

class MemoryStream {
public:
    MemoryStream();
    MemoryStream(unsigned long capacity);
    virtual ~MemoryStream();
    void Init(void *buffer, unsigned long capacity);
    void ResetCursor();
    void *GetBuffer();
    int GetMaxSize();
    void Init(unsigned long capacity);
private:
    s8 m_state;                     // 0x04
    s8 m_owned;                     // 0x05
    int m_position;                 // 0x08
    unsigned long m_capacity;       // 0x0c
    char *m_buffer;                 // 0x10
};

// Messages (16-bit length, then the data) or plain bytes in a ring.
class CircularMessageBuffer {
public:
    CircularMessageBuffer(unsigned long capacity);
    virtual ~CircularMessageBuffer();
    void Reset();
    void *FitMessage(u16 size);
    void FinishedWritingMessageData();
    int GetAvailableMessageCount();
    void ReadMessage(void **data, u16 *size);
    void ReadData(void **data, u16 *size, s8 peek);
    int SkipData(u16 size);
    int GetMaxSize();
    int WriteData(const void *data, u16 size);
private:
    char *m_data;                   // 0x04
    int m_write;                    // 0x08
    int m_read;                     // 0x0c
    int m_end;                      // 0x10, where the last message before the wrap ends
    int m_capacity;                 // 0x14
    int m_count;                    // 0x18
};

class GameAddress {
public:
    GameAddress() {}
    virtual ~GameAddress() {}
    virtual void ToString(char *text) = 0;
    virtual void FromString(char *text) = 0;
    virtual int Serialize(void *data) = 0;
    virtual int Deserialize(void *data) = 0;
    virtual s8 Equals(GameAddress *other) = 0;
    virtual void Assign(GameAddress *other) = 0;
    int m_type;                     // 0x04: 0 Bluetooth, 1 TCP
};

class GameAddressTCP : public GameAddress {
public:
    GameAddressTCP();
    virtual ~GameAddressTCP();
    virtual void ToString(char *text);
    virtual void FromString(char *text);
    virtual int Serialize(void *data);
    virtual int Deserialize(void *data);
    virtual s8 Equals(GameAddress *other);
    virtual void Assign(GameAddress *other);
    u32 m_ip;                       // 0x08
    u16 m_port;                     // 0x0c
};

class GameAddressBT : public GameAddress {
public:
    GameAddressBT();
    virtual ~GameAddressBT();
    virtual void ToString(char *text);
    virtual void FromString(char *text);
    virtual int Serialize(void *data);
    virtual int Deserialize(void *data);
    virtual s8 Equals(GameAddress *other);
    virtual void Assign(GameAddress *other);
    int SetPeerId(const char *id);
    int SetName(const char *name);
    struct PeerId { char text[12]; } m_id;      // 0x08
    struct Name { char text[32]; } m_name;      // 0x14
};

class Socket {
public:
    virtual ~Socket() {}
    virtual int IsConnected() = 0;
    virtual int Recv(void *data, int size) = 0;
    virtual int Send(const void *data, int size) = 0;
    virtual int Close() = 0;
};

class SocketTcp : public Socket {
public:
    SocketTcp();
    virtual ~SocketTcp();
    virtual int IsConnected();
    virtual int Recv(void *data, int size);
    virtual int Send(const void *data, int size);
    virtual int Close();
    void SetNonBlocking(int fd);
    int Poll();
    int ConnectToHost(const char *host, u32 port);
    int ConnectTo(char *address);
    int Accept(SocketTcp *client);
    int Listen(u32 port);
private:
    int m_type;                     // 0x04
    int m_socket;                   // 0x08
    s8 m_client;                    // 0x0c
};

class SocketUdp : public Socket {
public:
    SocketUdp();
    virtual ~SocketUdp();
    virtual int IsConnected();
    virtual int Recv(void *data, int size);
    virtual int Send(const void *data, int size);
    virtual int Close();
    void SetNonBlocking(int fd);
    int InitBroadcastSocket(u32 port);
private:
    int m_type;                     // 0x04
    int m_socket;                   // 0x08
    int m_port;                     // 0x0c
    sockaddr_in m_to;               // 0x10
    sockaddr_in m_from;             // 0x20
    u32 m_from_size;                // 0x30
    s8 m_client;                    // 0x34
};

class SocketBt : public Socket {
public:
    SocketBt();
    virtual ~SocketBt() {}
    virtual int Connect(const char *id, const char *name) = 0;     // vt+0x18
    virtual int PollConnect() = 0;                                  // vt+0x1c
    virtual void DismissPicker() = 0;                               // vt+0x20
    static SocketBt *Create(int buffer_size);
};

class SocketBt_iphone : public SocketBt {
public:
    SocketBt_iphone(int buffer_size);
    virtual ~SocketBt_iphone();
    virtual int IsConnected();
    virtual int Recv(void *data, int size);
    virtual int Send(const void *data, int size);
    virtual int Close();
    virtual int Connect(const char *id, const char *name);
    virtual int PollConnect();
    virtual void DismissPicker();
    void SetState(int state) __attribute__((nothrow));
private:
    int m_unused;                   // 0x04
    int m_state;                    // 0x08: 0 connected, 1 connecting, 2 failed
    void *m_lock;                   // 0x0c: the Objective-C objects, as ids
    void *m_session;                // 0x10
    void *m_delegate;               // 0x14
    class CircularMessageBuffer *m_receive;     // 0x18
    void *m_receiveLock;            // 0x1c
};

// Both ends of a connection: length-prefixed messages over a socket.
class DTPeer {
public:
    DTPeer(int receive_size, int send_size);
    virtual ~DTPeer();
    int SendRawData(const void *data, u16 size);
    int FlushSendBuffer();
    int SendPacket(const void *data, u16 size, s8 buffered);
    void GetNextPacket(void **data, u16 *size);
    int GetAvailablePacketCount();
    int Receive();
    void AttachTo(Socket *socket);
private:
    enum { LENGTH, SPACE, DATA };
    Socket *m_socket;                       // 0x04
    CircularMessageBuffer *m_receive;       // 0x08
    CircularMessageBuffer *m_send;          // 0x0c
    s8 m_state;                             // 0x10
    char *m_target;                         // 0x14
    u16 m_size;                             // 0x18
    u16 m_left;                             // 0x1a
    int m_unsent;                           // 0x1c
};

class GameConnection {
public:
    GameConnection(int receive_size, int send_size);
    virtual ~GameConnection();
    s8 IsConnected();
    void Close();
    void SetSocket(Socket *socket);
    int FlushSendBuffer();
    int SendMsg(const void *data, u16 size);
    void GetMsg(void **data, u16 *size);
    int GetMsgCount();
    int ReceiveData();
private:
    Socket *m_socket;                       // 0x04
    DTPeer *m_peer;                         // 0x08
};

class GameConnector {
public:
    virtual ~GameConnector() {}
};

class GameConnectorBT : public GameConnector {
public:
    GameConnectorBT(int buffer_size);
    virtual ~GameConnectorBT();
    void DeleteSocket();
    void Cancel();
    int Poll(GameConnection *connection);
    int Open(const char *id, const char *name);
private:
    int m_pad;                              // 0x04
    int m_buffer_size;                      // 0x08
    SocketBt *m_socket;                     // 0x0c
};

class GameConnectorTCP : public GameConnector {
public:
    GameConnectorTCP();
    virtual ~GameConnectorTCP();
    int SendBroadcast(const void *data, u16 size);
    int TickBroadcast();
    void SetBeacon(const void *data, u16 size);
    void SetBeaconInterval(u16 frames);
    void Close();
    void DeleteSockets();
    void PopBeacon(void **data, u16 *size);
    int GetBeaconCount();
    int ReceiveBeacon();
    int PollConnect(GameConnection *connection);
    int ConnectTo(GameAddress *address, class GameConnection *connection);
    int InitClient(u32 port, int buffer_size, int packet_size);
    GameAddress *CreateLocalAddress();
    int PollAccept(GameConnection *connection);
    int Listen(u16 port, u16 broadcast_port);
private:
    int m_pad;                              // 0x04
    u16 m_port;                             // 0x08
    SocketTcp *m_listen;                    // 0x0c
    SocketTcp *m_client;                    // 0x10
    u16 m_udp_port;                         // 0x14
    SocketUdp *m_udp;                       // 0x18
    int m_interval;                         // 0x1c
    int m_countdown;                        // 0x20
    const void *m_beacon;                   // 0x24
    int m_beacon_size;                      // 0x28
    CircularMessageBuffer *m_beacons;       // 0x2c
    MemoryStream *m_packet;                 // 0x30
};

}
#endif
