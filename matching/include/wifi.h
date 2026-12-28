// The network game's side of a connection: WifiInterface and the two roles, GameClient and GameServer.
#ifndef MATCHING_WIFI_H
#define MATCHING_WIFI_H
#include "types.h"

namespace GAPI {
class GameConnection;
class GameConnectorTCP;
class GameConnectorBT;
class MemoryStream;
class GameAddress;
}

// What the send functions hand to the connection: the type, the size of the data, the data.
struct NetMessage {
    u8 type;
    u32 size;
    const void *data;
};

// Packets are runs of records: kind, type, 32-bit length, data.
enum { NET_GAME = 1, NET_SYSTEM = 2 };
enum SystemMessage {
    SYS_PING = 1, SYS_HOST_LEFT = 2, SYS_START = 3, SYS_LOADING = 5, SYS_LOBBY = 6, SYS_TIME_REQUEST = 7,
    SYS_TIME_REPLY = 8, SYS_PAUSE = 10, SYS_RESUME = 11, SYS_QUIT = 12, SYS_NAME = 13, SYS_MONEY = 14,
    SYS_EXPANSION = 15, SYS_MAP = 16, SYS_ROLE = 17, SYS_NO_MAP = 18, SYS_TO_MENU = 19
};
enum WifiState { WIFI_OFF, WIFI_IDLE, WIFI_CONNECTING, WIFI_CONNECTED, WIFI_SEARCHING, WIFI_HOSTING };
enum { LINK_BLUETOOTH, LINK_WIFI };
enum { PACKET_SIZE = 0x400 };

class WifiInterface {
public:
    WifiInterface();
    virtual ~WifiInterface();
    virtual void ProcessIncomingData();                                               // vt+0x08
    virtual s32 ProcessSpecificData(const s8 *message) { return 0; }
    virtual void SendToAll(NetMessage *message, s32 kind);                   // vt+0x10
    virtual void QueueMessageData(const void *data, u32 size, s32 kind, s32 type)
    {
        NetMessage message;
        message.type = type;
        message.size = size;
        message.data = data;
        SendToAll(&message, kind);
    }
    virtual void SendAllBuffers();                                                       // vt+0x18
    virtual bool ReceiveFromPlayer();
    virtual void SendToPlayer() {}                                                     // vt+0x20
    virtual void Update();
    virtual void ResetConnections();                                                  // vt+0x28
    virtual bool IsConnected();
    virtual void Cancel();                                                      // vt+0x30

    void SendSystemMessage(s32 id);
    void SetState(s32 to);
    void ResetPing(bool send);
    void SetLinkType(s32 to);

    GAPI::GameConnection *connection;           // 0x04
    GAPI::GameConnectorTCP *tcp;                // 0x08
    GAPI::GameConnectorBT *bluetooth;           // 0x0c
    GAPI::MemoryStream *stream_10, *stream_14;  // 0x10
    char peer_name[15];                         // 0x18
    bool peer_has_expansion;                    // 0x27
    s32 state;                                  // 0x28: WifiState
    s32 role;                                   // 0x2c: 1 host, 2 client
    s32 unused_30;                              // 0x30
    u16 packet_size;                            // 0x34
    u8 packet[PACKET_SIZE];                     // 0x36
    u16 received_size;                          // 0x436
    s8 *received;                               // 0x438
    s64 ping_ms;                                // 0x43c: since the last keep-alive was queued
    s64 silence_ms;                             // 0x444: since the other side's last one
    s32 error;                                  // 0x44c
    s32 link_type;                              // 0x450
    s32 unused_454;
    s32 round_trip_ms;                          // 0x458
    u32 time_request_tick;                      // 0x45c
    s32 round_trips;                            // 0x460
    s32 round_trip_sum;                         // 0x464: of about the last 30
};

struct ServerEntry {                    // one game found by the search
    GAPI::GameAddress *address;
    char name[16];                      // 0x04
    s32 level;                          // 0x14
    s32 age_ms;                         // 0x18: since its last beacon
};

class GameClient : public WifiInterface {
public:
    GameClient();
    virtual ~GameClient();
    virtual s32 ProcessSpecificData(const s8 *message);
    virtual void Update();
    virtual void ResetConnections();
    virtual void Cancel();

    s32 FindOrAddServer(GAPI::GameAddress *address, s32 level);
    void RemoveServer(s8 which);
    void ShowLobby();
    s32 JoinServer(s32 which);
    s32 ParseBeacon(const char *data, u16 size);
    void PollBeacons();
    s32 StartSearch();

    u8 server_count;                    // 0x468
    ServerEntry servers[8];             // 0x46c
    bool list_changed;                  // 0x54c
    bool downloaded_map;                // 0x54d
};

class GameServer : public WifiInterface {
public:
    GameServer();
    virtual ~GameServer();
    virtual s32 ProcessSpecificData(const s8 *message);
    virtual void Update();
    virtual void ResetConnections();
    virtual void Cancel();

    s32 BuildBeacon();
    s32 StartHosting();

    char *beacon;                       // 0x468
};
#endif
