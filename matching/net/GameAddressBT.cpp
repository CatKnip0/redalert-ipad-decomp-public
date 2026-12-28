#include "gapi.h"
#include <stdio.h>
#include <string.h>

namespace GAPI {

GameAddressBT::GameAddressBT()
{
    m_type = 0;
    m_id.text[0] = 0;
    m_name.text[0] = 0;
}

void GameAddressBT::ToString(char *text)
{
    Serialize(text);
}

void GameAddressBT::FromString(char *text)
{
    Deserialize(text);
}

int GameAddressBT::Serialize(void *data)
{
    int n = strlen(m_id.text);
    if (n > 11)
        n = 11;
    if (data) {
        memcpy(data, m_id.text, n);
        ((char *)data)[n] = 0;
    }
    int size = n + 1;
    if (data)
        data = (char *)data + 1 + n;
    n = strlen(m_name.text);
    if (n > 31)
        n = 31;
    if (data) {
        memcpy(data, m_name.text, n);
        ((char *)data)[n] = 0;
    }
    return n + size + 1;
}

int GameAddressBT::SetName(const char *name)
{
    if (!name) {
        m_name.text[0] = 0;
        return 0;
    }
    int n = strlen(name);
    if (n >= 31)
        n = 31;
    memcpy(m_name.text, name, n);
    m_name.text[n] = 0;
    return n + 1;
}

int GameAddressBT::SetPeerId(const char *id)
{
    if (!id) {
        m_id.text[0] = 0;
        return 0;
    }
    int n = strlen(id);
    if (n >= 11)
        n = 11;
    memcpy(m_id.text, id, n);
    m_id.text[n] = 0;
    return n + 1;
}

int GameAddressBT::Deserialize(void *data)
{
    const char *text = (const char *)data;
    SetPeerId(text);
    int n = strlen(text);
    text = text + 1 + n;
    SetName(text);
    return n + strlen(text) + 2;
}

GameAddressBT::~GameAddressBT()
{
}

s8 GameAddressBT::Equals(GameAddress *other)
{
    if (m_type != other->m_type)
        return false;
    GameAddressBT *o = (GameAddressBT *)other;
    return strcmp(m_id.text, o->m_id.text) == 0 && strcmp(m_name.text, o->m_name.text) == 0;
}

void GameAddressBT::Assign(GameAddress *other)
{
    if (m_type != other->m_type)
        return;
    GameAddressBT *o = (GameAddressBT *)other;
    memcpy(&m_id, &o->m_id, sizeof m_id);
    memcpy(&m_name, &o->m_name, sizeof m_name);
}

}
