#ifndef CONTEST_2022_H
#define CONTEST_2022_H

#include "contest_2022_platform.h"
#include "contest_2022_protocol.h"

typedef enum
{
    C22_STATE_IDLE = 0,
    C22_STATE_RUNNING,
    C22_STATE_WAITING_AT_E,
    C22_STATE_FINISHED,
    C22_STATE_FAULT
} Contest2022State;

typedef struct
{
    Contest2022Role role;
    Contest2022Mission mission;
    Contest2022State state;
    Contest2022Path path;
    Contest2022Command leader_command;
    uint8_t lap;
    uint8_t target_laps;
    uint8_t radio_sequence;
    uint8_t last_rx_sequence;
    uint8_t line_lost_ticks;
    float base_speed_cmps;
    float line_kp;
    float follow_integral;
    float follow_last_error;
    uint32_t state_started_ms;
    uint32_t last_radio_ms;
    uint32_t leader_stopped_ms;
    Contest2022Platform io;
} Contest2022;

void Contest2022_Init(Contest2022 *ctx, Contest2022Role role,
                      const Contest2022Platform *platform);
bool Contest2022_Start(Contest2022 *ctx, Contest2022Mission mission);
void Contest2022_Tick(Contest2022 *ctx);
void Contest2022_Stop(Contest2022 *ctx);
void Contest2022_OnRadioData(Contest2022 *ctx, const uint8_t *data, size_t length);

#endif
