// The device that joins: it looks for hosts, lists them, connects, and follows the host's choices in the lobby.
#include "wifi.h"
#include "gapi.h"
#include "netgame.h"
#include "app.h"
#include "level.h"
#include "menu.h"

extern "C" void *_PMemCopy(void *to, const void *from, u32 size);
extern "C" s32 _PStrLen(const char *text) __attribute__((pure));
extern "C" void _PStrCpyN(void *to, const void *from, u32 size);
extern "C" void *PMemSet(void *to, s32 value, u32 size);
extern "C" void *memcpy(void *to, const void *from, u32 size);
extern "C" int strcmp(const char *a, const char *b);
extern "C" char *strchr(const char *text, int c);
extern "C" int sscanf(const char *text, const char *format, ...);
void EA_SdkTrackingCall(s32 event);
u8 *Net_CreatePlayerName();
void *NetPacker_EncapsulateSetFaction(s8 who, s8 faction);
s32 MapIndex_Contains(void *index, u32 id) __attribute__((pure));
void ReloadLevelRadarTexture();
extern void *g_MapIndex;
extern const char *g_LevelInfoPathTable[];
extern bool g_GameOverSent;
extern s32 g_UsageTrackingOn;

s32 GameClient::FindOrAddServer(GAPI::GameAddress *address, s32 level)
{
    for (s32 i = 0; i < server_count; i++)
        if (servers[i].address->Equals(address) && servers[i].level == level) {
            servers[i].age_ms = 0;
            return -1;
        }
    if (server_count < 8) {
        list_changed = true;
        return server_count++;
    }
    return -1;
}

void GameClient::RemoveServer(s8 which)
{
    if (servers[which].address) {
        delete servers[which].address;
        servers[which].address = 0;
    }
    for (s32 i = which; i < server_count - 1 && i < 7; i++) {
        servers[i] = servers[i + 1];
        servers[i + 1].address = 0;
    }
    server_count--;
    if (server_count == 0)
        g_MenuManager->FindById(0xb55)->Disable();
}

s32 GameClient::ProcessSpecificData(const s8 *message)
{
    if (message[0] == NET_SYSTEM) {
        switch (message[1]) {
        case SYS_HOST_LEFT:
            g_MenuManager->SelectComponent(0xbb9);
            break;
        case SYS_START:
            ((ComboBox *)g_MenuManager->FindById(0x21)->FindComponent(0xbbe))->SelectItem(g_PlayerFaction);
            ((ComboBox *)g_MenuManager->FindById(0x21)->FindComponent(0xbbf))->SelectItem(g_AiFaction);
            g_MenuManager->ShowScreen(0x21, false);
            g_RedAlert3->SetAppState(4);
            break;
        case SYS_LOBBY: {
            s8 who = message[6];
            s8 faction = message[7];
            switch (who) {
            case 2:
                if (g_ExpansionOwned)
                    g_MenuManager->FindById(0x1e)->FindComponent(0xbc4)->FindComponent(faction + 0xbba)->Select();
                else
                    g_MenuManager->FindById(0x1e)->FindComponent(0xbc3)->FindComponent(faction + 0xbba)->Select();
                g_MenuManager->SetParam(11, faction);
                ((ComboBox *)g_MenuManager->FindById(0x1e)->FindComponent(0xbbe))->SelectItem(g_PlayerFaction);
                break;
            case 1:
                if (peer_has_expansion)
                    g_MenuManager->FindById(0x1e)->FindComponent(0xbc6)->FindComponent(faction + 0xaf3)->Select();
                else
                    g_MenuManager->FindById(0x1e)->FindComponent(0xbc5)->FindComponent(faction + 0xaf3)->Select();
                g_MenuManager->SetParam(12, faction);
                ((ComboBox *)g_MenuManager->FindById(0x1e)->FindComponent(0xbbf))->SelectItem(g_AiFaction);
                g_AiFaction = faction;
                break;
            }
            return 8;
        }
        case SYS_MONEY: {
            CBaseMenu *counter = g_MenuManager->FindById(0xbc0);
            g_MenuManager->SetParam(10, *(const s32 *)(message + 6));
            counter->PrepareComponent();
            break;
        }
        case SYS_EXPANSION:
            peer_has_expansion = *(const s32 *)(message + 6) != 0;
            if (!peer_has_expansion) {
                g_MenuManager->FindById(0xbc5)->Show();
                g_MenuManager->FindById(0xbc6)->Hide();
            } else {
                g_MenuManager->FindById(0xbc5)->Hide();
                g_MenuManager->FindById(0xbc6)->Show();
            }
            return 10;
        case SYS_MAP: {
            s32 size;
            _PMemCopy(&size, message + 2, 4);
            u8 level = message[6];
            if (size == 8) {
                g_LevelIndex = (s8)level;
                _PMemCopy(&g_DownloadedMapId, message + 7, 4);
                return 0;
            }
            if ((s8)level == g_LevelIndex)
                return 10;
            g_MenuManager->SetParam(3, (s8)level);
            g_CurrentLevelInfo->LoadInfo(g_LevelInfoPathTable[g_MenuManager->GetVar(3)]);
            if (*(s32 *)((u8 *)g_CurrentLevelInfo + 0x114) >= 1)
                ReloadLevelRadarTexture();
            return 10;
        }
        case SYS_ROLE:
            if (role == *(const s32 *)(message + 6)) {
                SendAllBuffers();
                ResetConnections();
                CMenu_PopMenuScreen(g_MenuManager);
                CMenu_PopMenuScreen(g_MenuManager);
                g_MenuManager->ScheduleScreenSwitch(0x29);
            }
            return 10;
        }
        return 6;
    }
    return 0;
}

void GameClient::ShowLobby()
{
    SetState(WIFI_CONNECTING);
    silence_ms = 0;
    CBaseMenu *off, *on;
    if (g_ExpansionOwned) {
        off = g_MenuManager->FindById(0xbc3);
        on = g_MenuManager->FindById(0xbc4);
    } else {
        off = g_MenuManager->FindById(0xbc4);
        on = g_MenuManager->FindById(0xbc3);
    }
    off->Hide();
    on->Show();
    on->Disable();
    g_MenuManager->FindById(0xbc7)->Show();
    g_MenuManager->ScheduleScreenSwitch(0x1e);
}

s32 GameClient::JoinServer(s32 which)
{
    s32 bad = (server_count <= which) | (which < 0);
    if (bad)
        return 0;
    s32 result = tcp->ConnectTo(servers[which].address, connection);
    SetState(WIFI_CONNECTING);
    if (result < 0) {
        SetState(WIFI_OFF);
        return 0;
    }
    ShowLobby();
    return 1;
}

// A beacon over WiFi: "BELGI" (or "VLADIKI" for a downloaded map), the host's address, the map and the host's name.
s32 GameClient::ParseBeacon(const char *data, u16 size)
{
    downloaded_map = false;
    GAPI::GameAddress *address;
    const char *name;
    s32 level;
    GAPI::GameAddressBT *bt;
    switch (link_type) {
    case LINK_WIFI: {
        if (strcmp(data, "BELGI") == 0)
            downloaded_map = false;
        else if (strcmp(data, "VLADIKI") == 0)
            downloaded_map = true;
        else
            return 0;
        GAPI::GameAddressTCP *wifi = new GAPI::GameAddressTCP();
        s32 at;
        if (downloaded_map)
            at = (s32)data + 8;
        else
            at = (s32)data + 6;
        s32 length = wifi->Deserialize((void *)at);
        level = *(const s32 *)(at + length);
        const char *rest = (const char *)(at + length + 4);
        u32 id = 0;
        if (level == 24)
            id = *(const u32 *)rest;
        g_LevelIndex = level;
        g_DownloadedMapId = id;
        s32 have = 0;
        if (level == 24)
            have = MapIndex_Contains(g_MapIndex, id);
        if (have)
            rest += 4;
        if (level == 24 && !have) {
            SendSystemMessage(SYS_NO_MAP);
            delete wifi;
            SetState(WIFI_IDLE);
            g_MenuManager->ScheduleScreenSwitch(0x3f);
            return 0;
        }
        address = wifi;
        name = rest;
        break;
    }
    case LINK_BLUETOOTH: {
        bt = new GAPI::GameAddressBT();
        bt->Deserialize((void *)data);
        name = bt->m_name.text;
        char *bar = strchr(bt->m_name.text, '|');
        if (bar) {
            *bar = 0;
            sscanf(bar + 1, "%d", &level);
        }
        address = bt;
        break;
    }
    }
    s32 i = FindOrAddServer(address, level);
    if (i == -1) {
        if (address)
            delete address;
    } else {
        if (servers[i].address) {
            delete servers[i].address;
            servers[i].address = 0;
        }
        servers[i].address = address;
        servers[i].level = level;
        servers[i].age_ms = 0;
        _PStrCpyN(servers[i].name, name, _PStrLen(name));
        servers[i].name[_PStrLen(name) + 1] = 0;
        return 1;
    }
    return 0;
}

void GameClient::PollBeacons()
{
    tcp->ReceiveBeacon();
    if (tcp->GetBeaconCount() > 0) {
        void *data;
        u16 size;
        tcp->PopBeacon(&data, &size);
        ParseBeacon((const char *)data, size);
    }
}

s32 GameClient::StartSearch()
{
    g_MenuManager->FindById(0xb57)->RemoveChilds();
    g_MenuManager->FindById(0xb55)->Disable();
    ResetConnections();
    for (s32 i = 0; i < 8; i++)
        if (servers[i].address) {
            delete servers[i].address;
            servers[i].address = 0;
        }
    switch (link_type) {
    case LINK_WIFI:
        if (tcp->InitClient(0x2222, 0x80, 0x2e) < 0)
            return 0;
        break;
    case LINK_BLUETOOTH:
        if (bluetooth->Open("RA3RS", 0) < 0)
            return 0;
        break;
    }
    SetState(WIFI_SEARCHING);
    server_count = 0;
    list_changed = true;
    if (!g_RedAlert3->buffer)
        g_RedAlert3->buffer = Net_CreatePlayerName();
    g_MenuManager->SetParam(3, -1);
    return 1;
}

void GameClient::Cancel()
{
    WifiInterface::Cancel();
}

void GameClient::ResetConnections()
{
    WifiInterface::ResetConnections();
}

GameClient::~GameClient()
{
    for (s32 i = 0; i < 8; i++)
        if (servers[i].address) {
            delete servers[i].address;
            servers[i].address = 0;
        }
}

GameClient::GameClient()
{
    server_count = 0;
    downloaded_map = false;
    role = 2;
    PMemSet(servers, 0, sizeof(servers));
}

void GameClient::Update()
{
    list_changed = false;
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
        if (g_RedAlert3->screen == 2)
            g_MenuManager->SelectComponent(0xbb9);
        break;
    case WIFI_CONNECTING: {
        s32 result;
        if (link_type == LINK_WIFI)
            result = tcp->PollConnect(connection);
        else
            result = bluetooth->Poll(connection);
        if (result > 0) {
            packet_size = 0;
            SetState(WIFI_CONNECTED);
            g_MenuManager->FindById(0xbc7)->Hide();
            if (g_ExpansionOwned)
                g_MenuManager->FindById(0xbc4)->Enable();
            else
                g_MenuManager->FindById(0xbc3)->Enable();
            peer_has_expansion = 0;
            CBaseMenu *lobby = g_MenuManager->FindById(0x1e);
            {
                CBaseMenu *side;
                if (g_ExpansionOwned)
                    side = lobby->FindComponent(0xbc4);
                else
                    side = lobby->FindComponent(0xbc3);
                side->FindComponent(g_PlayerFaction + 0xbba)->Select();
            }
            ((ComboBox *)lobby->FindComponent(0xbbe))->SelectItem(g_PlayerFaction);
            SendSystemMessage(SYS_EXPANSION);
            SendSystemMessage(SYS_NAME);
            void *choice = NetPacker_EncapsulateSetFaction(2, g_PlayerFaction);
            g_RedAlert3->GetOpponent()->WriteSetFaction(choice);
            ResetPing(false);
        } else if (result != 0) {
            SetState(WIFI_OFF);
            if (link_type == LINK_WIFI) {
                g_MenuManager->SelectComponent(0xbb9);
            } else {
                ResetConnections();
                CMenu_PopMenuScreen(g_MenuManager);
                g_MenuManager->SelectComponent(0x3c);
            }
        }
        break;
    }
    case WIFI_CONNECTED:
        if (silence_ms >= 10000 && g_RedAlert3->screen == 2)
            g_MenuManager->SelectComponent(0xbb9);
        break;
    case WIFI_SEARCHING:
        if (link_type == LINK_WIFI) {
            PollBeacons();
            for (s32 i = 0; i < server_count;) {
                servers[i].age_ms += g_FrameMs;
                if (servers[i].age_ms < 3000) {
                    i++;
                } else {
                    RemoveServer(i);
                    list_changed = true;
                }
            }
        } else {
            ShowLobby();
        }
        break;
    }
}
