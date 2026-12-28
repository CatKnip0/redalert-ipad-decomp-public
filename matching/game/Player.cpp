#include "player.h"
#include "autovec.h"

u16 Crc16_Update(const void *data, s32 size, u16 crc);

void Player::LoadVariablesFromFile(CStream *stream)
{
    s32 size = 0;
    u8 buffer[4096];
    stream->Read(&size, 4);
    u8 *at = buffer;
    stream->Read(at, size);
    PMemCopy(&frame_counter, at, sizeof frame_counter); at += sizeof frame_counter;
    PMemCopy(groups, at, sizeof groups); at += sizeof groups;
    PMemCopy(&ai_script_slot, at, sizeof ai_script_slot); at += sizeof ai_script_slot;
    PMemCopy(&defence_response_on, at, 1); at += 1;
    PMemCopy(&ai_script_on, at, 1); at += 1;
    PMemCopy(superweapon_timers, at, sizeof superweapon_timers); at += sizeof superweapon_timers;
    PMemCopy(&base_ref_top, at, 20);
}

u16 Player::SaveVariablesToFile(CStream *stream, u16 crc)
{
    u8 buffer[4096];
    u8 *at = buffer;
    at = (u8 *)PMemCopy(at, &frame_counter, sizeof frame_counter);
    at = (u8 *)PMemCopy(at, groups, sizeof groups);
    at = (u8 *)PMemCopy(at, &ai_script_slot, sizeof ai_script_slot);
    at = (u8 *)PMemCopy(at, &defence_response_on, 1);
    at = (u8 *)PMemCopy(at, &ai_script_on, 1);
    at = (u8 *)PMemCopy(at, superweapon_timers, sizeof superweapon_timers);
    at = (u8 *)PMemCopy(at, &base_ref_top, 20);
    s32 length = at - buffer;
    s32 size = length;
    stream->Write(&size, 4);
    crc = Crc16_Update(&size, 4, crc);
    stream->Write(buffer, length);
    return Crc16_Update(buffer, length, crc);
}

Player::~Player()
{
}

Player::Player()
{
    frame_counter = 0;
    PMemSet(groups, 0, sizeof groups);
    ai_script_slot = 0;
    defence_response_on = 0;
    ai_script_on = 0;
}
