// The connection between the two players' devices: one packet of records a frame, a keep-alive, a time-out.
#include "wifi.h"
#include "gapi.h"
#include "netgame.h"
#include "app.h"
#include "level.h"
#include "menu.h"

extern "C" void *_PMemCopy(void *to, const void *from, u32 size);
extern "C" u32 _PStrLen(const void *text);
extern "C" void _PStrCpyN(char *to, const void *from, u32 size);
extern "C" u32 PTickCount();
void EA_SdkTrackingCall(s32 event);
void cHUD_SetState(class cHUD *hud, s32 state);
void HUD_ShowMessage(class cHUD *hud, s32 x, s32 y, s32 style, s32 text, s32 title, s32 portrait, s32 side, s32 phase,
                     s32 kind);
extern class cHUD *g_Hud;
extern bool g_GameOverSent;
extern s32 g_UsageTrackingOn;

void WifiInterface::SetLinkType(s32 to)
{
    link_type = to;
}

bool WifiInterface::IsConnected()
{
    return connection->IsConnected();
}

void WifiInterface::SendSystemMessage(s32 id)
{
    NetMessage message;
    message.type = id;
    message.data = 0;
    message.size = 0;
    s32 money;
    switch (id) {
    case SYS_LOADING:
        message.data = &g_RedAlert3->loading;
        message.size = 4;
        break;
    case SYS_LOBBY:
        break;
    case SYS_NAME:
        message.data = g_RedAlert3->buffer;
        message.size = _PStrLen(g_RedAlert3->buffer);
        break;
    case SYS_MONEY:
        money = g_MenuManager->GetVar(10);
        message.data = &money;
        message.size = 4;
        break;
    case SYS_QUIT:
        SendToAll(&message, NET_SYSTEM);
        SendAllBuffers();
        SetState(WIFI_IDLE);
        error = 2;
        return;
    case SYS_EXPANSION:
        message.data = &g_ExpansionOwned;
        message.size = 4;
        break;
    case SYS_TIME_REQUEST:
        time_request_tick = PTickCount();
        break;
    case SYS_TIME_REPLY:
        break;
    case SYS_MAP: {
        s32 level = g_LevelIndex;
        if (level == 24 && g_DownloadedMapId >= 3000) {
            u8 *data = new u8[5];
            message.data = data;
            data[0] = level;
            _PMemCopy((u8 *)message.data + 1, &g_DownloadedMapId, 4);
            message.size = 8;
        } else {
            message.data = &g_LevelIndex;
            message.size = 4;
        }
        break;
    }
    case SYS_PAUSE:
    case SYS_RESUME:
        SendToAll(&message, NET_SYSTEM);
        SendAllBuffers();
        return;
    case SYS_ROLE:
        message.data = &role;
        message.size = 4;
        break;
    case SYS_TO_MENU:
        SendToAll(&message, NET_SYSTEM);
        SendAllBuffers();
        g_MenuManager->ScheduleScreenSwitch(1);
        return;
    }
    SendToAll(&message, NET_SYSTEM);
}

void WifiInterface::SetState(s32 to)
{
    state = to;
    if (to == WIFI_CONNECTED) {
        g_GameOverSent = false;
        if (g_UsageTrackingOn)
            if (link_type == LINK_WIFI)
                EA_SdkTrackingCall(0xc359);
            else
                EA_SdkTrackingCall(0xc356);
        SendSystemMessage(SYS_ROLE);
    }
}

void WifiInterface::ResetPing(bool send)
{
    round_trip_sum = 0;
    round_trips = 0;
    ping_ms = 0;
    silence_ms = 0;
    if (send && state == WIFI_CONNECTED)
        SendSystemMessage(SYS_TIME_REQUEST);
}

bool WifiInterface::ReceiveFromPlayer()
{
    if (state == WIFI_CONNECTED) {
        if (connection->ReceiveData() < 0) {
            received_size = 0;
            SetState(WIFI_IDLE);
            error = 1;
        } else {
            while (connection->GetMsgCount() > 0) {
                connection->GetMsg((void **)&received, &received_size);
                ProcessIncomingData();
            }
            return true;
        }
    }
    return false;
}

void WifiInterface::SendAllBuffers()
{
    if (state == WIFI_CONNECTED && packet_size != 0) {
        connection->SendMsg(packet, packet_size);
        s32 sent = connection->FlushSendBuffer();
        if (sent >= 0 && sent >= packet_size) {
            packet_size = 0;
            return;
        }
        packet_size = 0;
        SetState(WIFI_IDLE);
        error = 1;
    }
}

void WifiInterface::Cancel()
{
    bluetooth->Cancel();
    SetState(WIFI_IDLE);
}

void WifiInterface::ResetConnections()
{
    SetState(WIFI_OFF);
    error = 0;
    connection->Close();
    tcp->Close();
}

WifiInterface::~WifiInterface()
{
    ResetConnections();
    if (stream_10) {
        delete stream_10;
        stream_10 = 0;
    }
    if (stream_14) {
        delete stream_14;
        stream_14 = 0;
    }
    if (tcp) {
        delete tcp;
        tcp = 0;
    }
    if (bluetooth) {
        delete bluetooth;
        bluetooth = 0;
    }
    if (connection) {
        delete connection;
        connection = 0;
    }
}

WifiInterface::WifiInterface()
{
    stream_10 = new GAPI::MemoryStream(0x80);
    stream_14 = new GAPI::MemoryStream();
    tcp = new GAPI::GameConnectorTCP();
    bluetooth = new GAPI::GameConnectorBT(0x1400);
    connection = new GAPI::GameConnection(0x1400, 0x1400);
    SetState(WIFI_OFF);
    unused_30 = 0;
    received_size = 0;
    packet_size = 0;
    ping_ms = 0;
    silence_ms = 0;
}


void WifiInterface::Update()
{
    switch (state) {
    case WIFI_OFF:
        g_RedAlert3->SetFlagEC(false);
        break;
    case WIFI_IDLE:
        switch (g_RedAlert3->screen) {
        case 3:
            g_MenuManager->FindById(0x22)->FindComponent(0x835)->Enable();
        case 1:
            if (error == 1) {
                cHUD_SetState(g_Hud, 4);
                HUD_ShowMessage(g_Hud, 0, 0, 0, 0x309, -1, -1, 0, 0, 5);
            }
            break;
        case 2:
            g_RedAlert3->SetFlagEC(false);
            break;
        }
        SetState(WIFI_OFF);
        ResetConnections();
        break;
    case WIFI_CONNECTED: {
        ReceiveFromPlayer();
        s32 ms = g_FrameMs;
        silence_ms += ms;
        ping_ms += ms;
        if (ping_ms >= 2000) {
            NetMessage message;
            message.data = 0;
            message.type = SYS_PING;
            message.size = 0;
            SendToAll(&message, NET_SYSTEM);
            ping_ms = 0;
        }
        if (silence_ms >= 10000 && g_RedAlert3->screen == 1) {
            cHUD_SetState(g_Hud, 4);
            HUD_ShowMessage(g_Hud, 0, 0, 0, 0x309, -1, -1, 0, 0, 5);
            ResetConnections();
        }
        if ((u32)g_RedAlert3->screen <= 1)
            g_RedAlert3->SetFlagEC(false);
        break;
    }
    }
    SendAllBuffers();
}

void WifiInterface::SendToAll(NetMessage *message, s32 kind)
{
    if (state != WIFI_CONNECTED)
        return;
    if ((s32)(message->size + 6 + packet_size) > PACKET_SIZE) {
        SendAllBuffers();
        packet_size = 0;
    }
    _PMemCopy(&packet[packet_size], &kind, 1);
    _PMemCopy(&packet[packet_size] + 1, &message->type, 1);
    _PMemCopy(&packet[packet_size] + 2, &message->size, 4);
    _PMemCopy(&packet[packet_size] + 6, message->data, message->size);
    u32 n = message->size + 6;
    packet_size += n;
}

static inline s32 AppState()
{
    return g_RedAlert3->screen;
}

#define TAKE(field) m.field = *(const __typeof__(m.field) *)(received + at); at += sizeof(m.field)

void WifiInterface::ProcessIncomingData()
{
    s32 i = 0;
    while (i < received_size) {
        if (received[i] == NET_GAME) {
            s32 at = i + 1;
            s32 type = received[at];
            u32 size = *(const u32 *)&received[at + 1];
            at += 5;
            s32 start = at;
            switch (type) {
            case 37: {
                MsgCapture m;
                TAKE(engineer);
                TAKE(building);
                TAKE(owner);
                g_RedAlert3->GetOpponent()->RecvCaptureBuilding(&m);
                break;
            }
            case 36: {
                MsgSlot m;
                TAKE(slot);
                g_RedAlert3->GetOpponent()->RecvMoveStep(&m);
                break;
            }
            case 35: {
                MsgFlag m;
                TAKE(lost);
                g_RedAlert3->GetOpponent()->RecvGameOver(&m);
                break;
            }
            case 34: {
                MsgSlot m;
                TAKE(slot);
                g_RedAlert3->GetOpponent()->ReadCancelBuild(&m);
                break;
            }
            case 33: {
                MsgEnterGarrison m;
                TAKE(slot);
                TAKE(unit);
                g_RedAlert3->GetOpponent()->ReadGarrisonBuildingAddUnit(&m);
                break;
            }
            case 32: {
                MsgSlot m;
                TAKE(slot);
                g_RedAlert3->GetOpponent()->ReadGarrisonBuildingEvacuate(&m);
                break;
            }
            case 25: {
                MsgProduction m;
                TAKE(slot);
                TAKE(ms);
                g_RedAlert3->GetOpponent()->ReadRepairBuilding(&m);
                break;
            }
            case 31: {
                MsgSuperWeapon m;
                TAKE(type);
                TAKE(x);
                TAKE(z);
                TAKE(a);
                g_RedAlert3->GetOpponent()->ReadDropSuperWeapon(&m);
                break;
            }
            case 4: {
                MsgSell m;
                TAKE(slot);
                g_RedAlert3->GetOpponent()->ReadSellBuilding(&m);
                break;
            }
            case 30: {
                MsgDamage m;
                TAKE(slot);
                TAKE(damage);
                TAKE(bullet);
                TAKE(attacker);
                g_RedAlert3->GetOpponent()->ReadTakeDamage(&m);
                break;
            }
            case 29: {
                MsgBuildingUpdate m;
                TAKE(slot);
                TAKE(hp);
                TAKE(status);
                g_RedAlert3->GetOpponent()->ReadBuildingUpdate(&m);
                break;
            }
            case 28: {
                MsgUnitUpdate m;
                TAKE(slot);
                TAKE(x);
                TAKE(y);
                TAKE(z);
                TAKE(status);
                TAKE(order);
                TAKE(hp);
                TAKE(target);
                g_RedAlert3->GetOpponent()->ReadUnitUpdate(&m);
                break;
            }
            case 27: {
                MsgPath m;
                TAKE(slot);
                TAKE(index);
                _PMemCopy(m.points, received + at, m.index * 4 + 16);
                g_RedAlert3->GetOpponent()->ReadRequestPathResponse(&m);
                break;
            }
            case 26: {
                MsgMoveTo m;
                TAKE(slot);
                TAKE(x);
                TAKE(y);
                TAKE(z);
                TAKE(layer);
                g_RedAlert3->GetOpponent()->ReadRequestPathQuerry(&m);
                break;
            }
            case 21: {
                MsgOrder m;
                TAKE(entity);
                TAKE(order);
                TAKE(target);
                TAKE(x);
                TAKE(y);
                TAKE(z);
                TAKE(layer);
                g_RedAlert3->GetOpponent()->ReadUnitAction(&m);
                break;
            }
            case 2: {
                MsgUnitSpawn m;
                TAKE(slot);
                TAKE(type);
                TAKE(x);
                TAKE(z);
                TAKE(layer);
                TAKE(unused);
                TAKE(octant);
                TAKE(group);
                g_RedAlert3->GetOpponent()->ReadUnitSpawn(&m);
                break;
            }
            case 3: {
                MsgBuildingPlaced m;
                TAKE(slot);
                TAKE(type);
                TAKE(x);
                TAKE(z);
                TAKE(unused_10);
                TAKE(unused_14);
                TAKE(faction);
                g_RedAlert3->GetOpponent()->ReadBuildingSpawn(&m);
                break;
            }
            default:
                ProcessSpecificData(received + at - 1);
                break;
            }
            i = start + size;
        } else if (received[i] == NET_SYSTEM) {
            s32 at = i + 1;
            s32 id = received[at];
            u32 size = *(const u32 *)&received[at + 1];
            const s8 *payload = &received[at + 5];
            switch (id) {
            case SYS_PING:
                silence_ms = 0;
                break;
            case SYS_TIME_REQUEST:
                SendSystemMessage(SYS_TIME_REPLY);
                SendAllBuffers();
                break;
            case SYS_TIME_REPLY:
                round_trip_ms = PTickCount() - time_request_tick;
                if (time_request_tick == 0)
                    round_trip_ms = 0;
                else if (round_trip_ms > 2000)
                    round_trip_ms = 2000;
                if (round_trips == 30)
                    round_trip_sum -= round_trip_sum / 30;
                else
                    round_trips++;
                round_trip_sum += round_trip_ms;
                SendSystemMessage(SYS_TIME_REQUEST);
                SendAllBuffers();
                break;
            case SYS_LOADING:
                g_RedAlert3->remote_loading = *(const s32 *)payload;
                break;
            case SYS_PAUSE:
                if (AppState() == 1 || (AppState() == 3 && role == 2)) {
                    g_RedAlert3->SetAppState(3);
                    g_MenuManager->FindById(0x22)->FindComponent(0x835)->Disable();
                }
                ResetPing(false);
                break;
            case SYS_RESUME:
                if (AppState() == 1 || AppState() == 3) {
                    g_MenuManager->FindById(0x22)->FindComponent(0x835)->Enable();
                    g_RedAlert3->SetAppState(1);
                }
                ResetPing(false);
                break;
            case SYS_NAME:
                _PStrCpyN(peer_name, payload, size);
                peer_name[size] = 0;
                break;
            case SYS_QUIT:
                if (AppState() == 1 || AppState() == 3) {
                    if (g_MenuManager->popup_screen) {
                        g_MenuManager->popup_screen->Hide();
                        g_MenuManager->popup_screen = 0;
                    }
                    cHUD_SetState(g_Hud, 4);
                    HUD_ShowMessage(g_Hud, 0, 0, 0, 0x30a, -1, -1, 0, 0, 6);
                    SetState(WIFI_IDLE);
                }
                break;
            case SYS_TO_MENU:
                g_MenuManager->ScheduleScreenSwitch(1);
                break;
            default:
                ProcessSpecificData(received + at - 1);
                break;
            }
            i = at + 5 + size;
        } else {
            break;
        }
    }
    received_size = 0;
}
