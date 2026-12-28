// The device that hosts: it announces the game, accepts the other device and holds the choice of map and money.
#include "wifi.h"
#include "gapi.h"
#include "netgame.h"
#include "app.h"
#include "level.h"
#include "menu.h"

extern "C" char *strcpy(char *to, const char *from);
extern "C" u32 strlen(const char *text);
void EA_SdkTrackingCall(s32 event);
u8 *Net_CreatePlayerName();
void *NetPacker_EncapsulateSetFaction(s8 who, s8 faction);
extern bool g_GameOverSent;
extern s32 g_UsageTrackingOn;

s32 GameServer::BuildBeacon()
{
    s32 header;
    if (g_LevelIndex == 24 && g_DownloadedMapId >= 3000) {
        header = 8;
        strcpy(beacon, "VLADIKI");
    } else {
        header = 6;
        strcpy(beacon, "BELGI");
    }
    GAPI::GameAddress *address = tcp->CreateLocalAddress();
    s32 length = address->Serialize(beacon + header) + header;
    delete address;
    if (g_LevelIndex == 24 && g_DownloadedMapId >= 3000) {
        *(s32 *)(beacon + length) = 24;
        length += 4;
        *(u32 *)(beacon + length) = g_DownloadedMapId;
        length += 4;
    } else {
        *(s32 *)(beacon + length) = g_LevelIndex;
        length += 4;
    }
    strcpy(beacon + length, (const char *)g_RedAlert3->buffer);
    return strlen((const char *)g_RedAlert3->buffer) + 1 + length;
}

s32 GameServer::StartHosting()
{
    ResetConnections();
    switch (link_type) {
    case LINK_WIFI: {
        if (tcp->Listen(0x2009, 0x2222) < 0)
            return 0;
        if (!g_RedAlert3->buffer)
            g_RedAlert3->buffer = Net_CreatePlayerName();
        u16 size = BuildBeacon();
        tcp->SetBeaconInterval(30);
        tcp->SetBeacon(beacon, size);
        break;
    }
    case LINK_BLUETOOTH:
        if (!g_RedAlert3->buffer)
            g_RedAlert3->buffer = Net_CreatePlayerName();
        if (bluetooth->Open("RA3RS", 0) < 0)
            return 0;
        break;
    }
    SetState(WIFI_HOSTING);
    g_MenuManager->FindById(0xaf1)->Disable();
    g_MenuManager->FindById(0xb02)->Hide();
    g_MenuManager->FindById(0xb03)->Hide();
    g_MenuManager->FindById(0xafc)->Show();
    g_MenuManager->FindById(0xaf8)->Hide();
    CBaseMenu *button = g_MenuManager->FindById(0xaf2);
    button->text_id = 0x41;
    button->PrepareComponent();
    peer_has_expansion = 0;
    {
        CBaseMenu *side;
        if (g_ExpansionOwned)
            side = g_MenuManager->FindById(0x1c)->FindComponent(0xb01);
        else
            side = g_MenuManager->FindById(0x1c)->FindComponent(0xb00);
        side->FindComponent(g_PlayerFaction + 0xaf3)->Select();
    }
    ((ComboBox *)g_MenuManager->FindById(0x1c)->FindComponent(0xaf7))->SelectItem(g_PlayerFaction);
    return 1;
}

void GameServer::Cancel()
{
    WifiInterface::Cancel();
}

void GameServer::ResetConnections()
{
    WifiInterface::ResetConnections();
}

GameServer::~GameServer()
{
}

GameServer::GameServer()
{
    beacon = new char[0x5c];
    role = 1;
}

void GameServer::Update()
{
    WifiInterface::Update();
    switch (state) {
    case WIFI_OFF:
        if (!g_GameOverSent) {
            g_GameOverSent = true;
            if (g_UsageTrackingOn) {
                if (link_type == LINK_WIFI)
                    EA_SdkTrackingCall(0xc35a);
                else
                    EA_SdkTrackingCall(0xc357);
            }
        }
        break;
    case WIFI_IDLE:
        if (!g_GameOverSent) {
            g_GameOverSent = true;
            if (g_UsageTrackingOn) {
                if (link_type == LINK_WIFI)
                    EA_SdkTrackingCall(0xc35a);
                else
                    EA_SdkTrackingCall(0xc357);
            }
        }
        if (g_RedAlert3->screen != 2)
            break;
        if (g_MenuManager->GetCurrentScreenId() == 0x13 || g_MenuManager->GetCurrentScreenId() == 0x18 ||
            g_MenuManager->GetCurrentScreenId() == 0x1f || g_MenuManager->GetCurrentScreenId() == 0x14)
            break;
        if (!StartHosting())
            g_MenuManager->ScheduleScreenSwitch(1);
        break;
    case WIFI_HOSTING: {
        s32 result;
        if (link_type == LINK_WIFI) {
            tcp->TickBroadcast();
            result = tcp->PollAccept(connection);
        } else if (link_type == LINK_BLUETOOTH) {
            result = bluetooth->Poll(connection);
        } else {
            break;
        }
        if (result > 0) {
            packet_size = 0;
            SetState(WIFI_CONNECTED);
            g_MenuManager->FindById(0xaf1)->Enable();
            g_MenuManager->FindById(0xafc)->Hide();
            g_MenuManager->FindById(0xaf8)->Show();
            CBaseMenu *button = g_MenuManager->FindById(0xaf2);
            button->text_id = 0x308;
            button->PrepareComponent();
            SendSystemMessage(SYS_EXPANSION);
            SendSystemMessage(SYS_MAP);
            SendSystemMessage(SYS_NAME);
            void *choice = NetPacker_EncapsulateSetFaction(1, g_PlayerFaction);
            g_RedAlert3->GetOpponent()->WriteSetFaction(choice);
            SendSystemMessage(SYS_MONEY);
            ResetPing(false);
            silence_ms = 0;
        } else if (result != 0) {
            g_MenuManager->SelectComponent(0xaf2);
        }
        break;
    }
    case WIFI_CONNECTED:
        if (silence_ms >= 10000 && g_RedAlert3->screen == 2 && !StartHosting())
            g_MenuManager->SelectComponent(0xaf2);
        break;
    }
}

s32 GameServer::ProcessSpecificData(const s8 *message)
{
    if (message[0] == NET_SYSTEM)
        switch (message[1]) {
        case SYS_HOST_LEFT:
            StartHosting();
            return 6;
        case SYS_LOBBY: {
            u8 who = message[6];
            s8 faction = message[7];
            if (g_RedAlert3->screen == 2)
                if (who == 2) {
                    CBaseMenu *side;
                    if (peer_has_expansion)
                        side = g_MenuManager->FindById(0x1c)->FindComponent(0xb03);
                    else
                        side = g_MenuManager->FindById(0x1c)->FindComponent(0xb02);
                    CBaseMenu *choice = side->FindComponent(faction + 0xbba);
                    g_AiFaction = faction;
                    choice->Select();
                    g_MenuManager->SetParam(12, faction);
                    ((ComboBox *)g_MenuManager->FindById(0x1c)->FindComponent(0xaf8))->SelectItem(g_AiFaction);
                }
            return 8;
        }
        case SYS_EXPANSION:
            peer_has_expansion = *(const s32 *)(message + 6) != 0;
            if (!peer_has_expansion) {
                g_MenuManager->FindById(0xb02)->Show();
                g_MenuManager->FindById(0xb03)->Hide();
            } else {
                g_MenuManager->FindById(0xb02)->Hide();
                g_MenuManager->FindById(0xb03)->Show();
            }
            return 10;
        case SYS_ROLE:
            if (role == *(const s32 *)(message + 6)) {
                SendAllBuffers();
                ResetConnections();
                CMenu_PopMenuScreen(g_MenuManager);
                CMenu_PopMenuScreen(g_MenuManager);
                g_MenuManager->ScheduleScreenSwitch(0x29);
            }
            return 10;
        case SYS_NO_MAP:
            SetState(WIFI_IDLE);
            break;
        }
    return 0;
}
