#include "gapi.h"
#include <stdio.h>
#include <string.h>

namespace GAPI {

int GameAddressTCP::Serialize(void *data)
{
    *(u32 *)data = m_ip;
    *(u16 *)((char *)data + 4) = m_port;
    return 6;
}

int GameAddressTCP::Deserialize(void *data)
{
    m_ip = *(u32 *)data;
    m_port = *(u16 *)((char *)data + 4);
    return 6;
}

void GameAddressTCP::FromString(char *text)
{
    int a, b, c, d;
    char *port = strchr(text, ':');
    if (port)
        *port++ = 0;
    sscanf(text, "%d.%d.%d.%d", &a, &b, &c, &d);
    m_ip = (u8)a << 24 | (u8)b << 16 | (u8)c << 8 | (u8)d;
    if (port) {
        sscanf(port, "%d", &a);
        m_port = a;
    }
}

void GameAddressTCP::ToString(char *text)
{
    sprintf(text, "%d.%d.%d.%d:%d", m_ip >> 24, m_ip >> 16 & 255, m_ip >> 8 & 255, m_ip & 255, m_port);
}

GameAddressTCP::~GameAddressTCP()
{
}

s8 GameAddressTCP::Equals(GameAddress *other)
{
    if (m_type != other->m_type)
        return false;
    GameAddressTCP *o = (GameAddressTCP *)other;
    return o->m_ip == m_ip && o->m_port == m_port;
}

void GameAddressTCP::Assign(GameAddress *other)
{
    if (m_type == other->m_type) {
        GameAddressTCP *o = (GameAddressTCP *)other;
        m_ip = o->m_ip;
        m_port = o->m_port;
    }
}

GameAddressTCP::GameAddressTCP()
{
    m_type = 1;
}

}
