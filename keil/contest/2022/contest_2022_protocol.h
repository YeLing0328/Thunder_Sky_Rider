#ifndef CONTEST_2022_PROTOCOL_H
#define CONTEST_2022_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define C22_RADIO_MAGIC 0x22C2U
#define C22_RADIO_FRAME_SIZE 12U

typedef enum
{
    C22_ROLE_LEADER = 1,
    C22_ROLE_FOLLOWER = 2
} Contest2022Role;

typedef enum
{
    C22_MISSION_NONE = 0,
    C22_MISSION_1 = 1,
    C22_MISSION_2 = 2,
    C22_MISSION_3 = 3,
    C22_MISSION_4 = 4
} Contest2022Mission;

typedef enum
{
    C22_PATH_OUTER = 0,
    C22_PATH_INNER = 1
} Contest2022Path;

typedef enum
{
    C22_CMD_IDLE = 0,
    C22_CMD_RUN = 1,
    C22_CMD_HOLD = 2,
    C22_CMD_STOP = 3
} Contest2022Command;

typedef struct
{
    uint16_t magic;
    uint8_t sequence;
    uint8_t mission;
    uint8_t command;
    uint8_t path;
    uint8_t lap;
    uint8_t reserved;
    int16_t speed_cmps_x10;
    uint16_t checksum;
} Contest2022RadioFrame;

typedef char C22_CheckRadioFrameSize[(sizeof(Contest2022RadioFrame) == 12U) ? 1 : -1];

uint16_t Contest2022_ProtocolChecksum(const Contest2022RadioFrame *frame);
void Contest2022_ProtocolFinalize(Contest2022RadioFrame *frame);
bool Contest2022_ProtocolDecode(const uint8_t *data, size_t length,
                                Contest2022RadioFrame *frame);
bool Contest2022_ProtocolEncode(const Contest2022RadioFrame *frame,
                                uint8_t *data, size_t length);

#endif
