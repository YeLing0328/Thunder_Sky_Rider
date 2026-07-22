#include <assert.h>

#include "contest_2022_protocol.h"

int main(void)
{
    Contest2022RadioFrame input = {0};
    Contest2022RadioFrame output = {0};
    uint8_t wire[C22_RADIO_FRAME_SIZE];

    input.magic = C22_RADIO_MAGIC;
    input.sequence = 255U;
    input.mission = C22_MISSION_3;
    input.command = C22_CMD_RUN;
    input.path = C22_PATH_INNER;
    input.lap = 2U;
    input.speed_cmps_x10 = 150;
    Contest2022_ProtocolFinalize(&input);

    assert(Contest2022_ProtocolEncode(&input, wire, sizeof(wire)));
    assert(Contest2022_ProtocolDecode(wire, sizeof(wire), &output));
    assert(output.sequence == input.sequence);
    assert(output.mission == input.mission);
    assert(output.command == input.command);
    assert(output.path == input.path);
    assert(output.lap == input.lap);
    assert(output.speed_cmps_x10 == input.speed_cmps_x10);

    wire[5] ^= 1U;
    assert(!Contest2022_ProtocolDecode(wire, sizeof(wire), &output));
    wire[5] ^= 1U;
    assert(!Contest2022_ProtocolDecode(wire, sizeof(wire) - 1U, &output));
    assert(!Contest2022_ProtocolEncode(&input, wire, sizeof(wire) - 1U));
    return 0;
}
