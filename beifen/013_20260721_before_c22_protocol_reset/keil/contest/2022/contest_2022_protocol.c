#include "contest_2022_protocol.h"
#include "contest_2022_config.h"

#include <string.h>

uint16_t Contest2022_ProtocolChecksum(const Contest2022RadioFrame *frame)
{
    const uint8_t *bytes = (const uint8_t *)frame;
    uint16_t value = 0x5A5AU;
    size_t i;

    for (i = 0; i < offsetof(Contest2022RadioFrame, checksum); ++i)
    {
        value = (uint16_t)((value << 5) | (value >> 11));
        value ^= bytes[i];
    }
    return value;
}

void Contest2022_ProtocolFinalize(Contest2022RadioFrame *frame)
{
    frame->magic = C22_RADIO_MAGIC;
    frame->checksum = Contest2022_ProtocolChecksum(frame);
}

bool Contest2022_ProtocolDecode(const uint8_t *data, size_t length,
                                Contest2022RadioFrame *frame)
{
    if ((data == NULL) || (frame == NULL) ||
        (length != sizeof(Contest2022RadioFrame)))
    {
        return false;
    }

    memcpy(frame, data, sizeof(*frame));
    if ((frame->magic != C22_RADIO_MAGIC) ||
        (frame->checksum != Contest2022_ProtocolChecksum(frame)))
    {
        return false;
    }
    if ((frame->mission < C22_MISSION_1) || (frame->mission > C22_MISSION_4) ||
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
