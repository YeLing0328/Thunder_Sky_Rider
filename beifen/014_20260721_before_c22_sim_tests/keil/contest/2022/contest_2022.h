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

typedef enum
{
    C22_FAULT_NONE = 0,
    C22_FAULT_LINE_LOST,
    C22_FAULT_RADIO_TIMEOUT,
    C22_FAULT_TOF_INVALID,
    C22_FAULT_TOF_TOO_CLOSE,
    C22_FAULT_ENCODER,
    C22_FAULT_PROTOCOL,
    C22_FAULT_RADIO_TX,
    C22_FAULT_START_CONFIG
} Contest2022Fault;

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
    uint8_t radio_rx_seen;
    uint8_t run_confirm_count;
    uint8_t radio_tx_fail_count;
    uint16_t radio_invalid_frames;
    Contest2022Mission run_candidate_mission;
    Contest2022Path run_candidate_path;
    uint8_t run_candidate_lap;
    int16_t run_candidate_speed_x10;
    Contest2022Fault fault;
    float base_speed_cmps;
    float line_kp;
    float follow_integral;
    float follow_last_error;
    uint16_t tof_samples_mm[3];
    uint16_t tof_last_mm;
    uint8_t tof_sample_count;
    uint8_t tof_sample_index;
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
void Contest2022_ResetForReady(Contest2022 *ctx);
void Contest2022_OnRadioData(Contest2022 *ctx, const uint8_t *data, size_t length);
void Contest2022_OnRadioInvalid(Contest2022 *ctx);

#endif
