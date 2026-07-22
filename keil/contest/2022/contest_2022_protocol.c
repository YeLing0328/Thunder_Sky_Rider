#include "contest_2022_protocol.h"
#include "contest_2022_config.h"

static uint16_t ChecksumBytes(const uint8_t *bytes)
{
    uint16_t value = 0x5A5AU;
    size_t i;
    for (i = 0U; i < 10U; ++i)
    {
        value = (uint16_t)((value << 5) | (value >> 11));
        value ^= bytes[i];
    }
    return value;
}

static void EncodePayload(const Contest2022RadioFrame *frame, uint8_t *data)
{
    uint16_t speed = (uint16_t)frame->speed_cmps_x10;
    data[0] = (uint8_t)(frame->magic & 0xFFU);
    data[1] = (uint8_t)(frame->magic >> 8);
    data[2] = frame->sequence;
    data[3] = frame->mission;
    data[4] = frame->command;
    data[5] = frame->path;
    data[6] = frame->lap;
    data[7] = frame->reserved;
    data[8] = (uint8_t)(speed & 0xFFU);
    data[9] = (uint8_t)(speed >> 8);
}

uint16_t Contest2022_ProtocolChecksum(const Contest2022RadioFrame *frame)
{
    uint8_t bytes[C22_RADIO_FRAME_SIZE];
    EncodePayload(frame, bytes);
    return ChecksumBytes(bytes);
}

void Contest2022_ProtocolFinalize(Contest2022RadioFrame *frame)
{
    frame->magic = C22_RADIO_MAGIC;
    frame->checksum = Contest2022_ProtocolChecksum(frame);
}

bool Contest2022_ProtocolEncode(const Contest2022RadioFrame *frame,
                                uint8_t *data, size_t length)
{
    uint16_t checksum;
    if ((frame == NULL) || (data == NULL) || (length != C22_RADIO_FRAME_SIZE))
    {
        return false;
    }
    EncodePayload(frame, data);
    checksum = ChecksumBytes(data);
    data[10] = (uint8_t)(checksum & 0xFFU);
    data[11] = (uint8_t)(checksum >> 8);
    return true;
}

bool Contest2022_ProtocolDecode(const uint8_t *data, size_t length,
                                Contest2022RadioFrame *frame)
{
    uint16_t checksum;
    if ((data == NULL) || (frame == NULL) || (length != C22_RADIO_FRAME_SIZE))
    {
        return false;
    }

    checksum = (uint16_t)data[10] | ((uint16_t)data[11] << 8);
    if (checksum != ChecksumBytes(data)) return false;

    frame->magic = (uint16_t)data[0] | ((uint16_t)data[1] << 8);
    frame->sequence = data[2];
    frame->mission = data[3];
    frame->command = data[4];
    frame->path = data[5];
    frame->lap = data[6];
    frame->reserved = data[7];
    frame->speed_cmps_x10 = (int16_t)((uint16_t)data[8] | ((uint16_t)data[9] << 8));
    frame->checksum = checksum;

    if ((frame->magic != C22_RADIO_MAGIC) ||
        (frame->mission < C22_MISSION_1) || (frame->mission > C22_MISSION_4) ||
        (frame->command > C22_CMD_STOP) ||
        (frame->path > C22_PATH_INNER) ||
        (frame->lap == 0U) || (frame->lap > 3U) ||
        (frame->speed_cmps_x10 < 0) ||
        (frame->speed_cmps_x10 > (int16_t)(C22_SPEED_Q4_CMPS * 10.0f)))
    {
        return false;
    }
    return true;
}
