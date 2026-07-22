#include "contest_2022_internal.h"
#include "contest_2022_config.h"

/* ==================== FOLLOWER CAR CODE ==================== */

static float LimitFloat(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static uint16_t Median3(uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t t;
    if (a > b) { t = a; a = b; b = t; }
    if (b > c) { t = b; b = c; c = t; }
    if (a > b) { t = a; a = b; b = t; }
    return b;
}

static void FollowerResetControlHistory(Contest2022 *ctx)
{
    ctx->follow_integral = 0.0f;
    ctx->follow_last_error = 0.0f;
    ctx->tof_sample_count = 0U;
    ctx->tof_sample_index = 0U;
}

void Contest2022_FollowerStart(Contest2022 *ctx)
{
    /* Follower waits for the leader's RUN frame. */
    ctx->leader_command = C22_CMD_IDLE;
    ctx->last_radio_ms = Contest2022_Now(ctx);
    FollowerResetControlHistory(ctx);
    ctx->tof_last_mm = 0U;
    ctx->io.stop_motors();
}

void Contest2022_FollowerOnFrame(Contest2022 *ctx,
                                 const Contest2022RadioFrame *frame)
{
    uint8_t sequence_delta;
    bool run_matches;

    if (ctx->radio_rx_seen != 0U)
    {
        sequence_delta = (uint8_t)(frame->sequence - ctx->last_rx_sequence);
        if ((sequence_delta == 0U) || (sequence_delta >= 128U))
        {
            return;
        }
    }

    ctx->radio_rx_seen = 1U;
    ctx->last_rx_sequence = frame->sequence;
    ctx->last_radio_ms = Contest2022_Now(ctx);
    if (frame->command == C22_CMD_RUN)
    {
        run_matches = (ctx->run_confirm_count != 0U) &&
                      (ctx->run_candidate_mission == (Contest2022Mission)frame->mission) &&
                      (ctx->run_candidate_path == (Contest2022Path)frame->path) &&
                      (ctx->run_candidate_lap == frame->lap) &&
                      (ctx->run_candidate_speed_x10 == frame->speed_cmps_x10);
        if (!run_matches)
        {
            ctx->run_candidate_mission = (Contest2022Mission)frame->mission;
            ctx->run_candidate_path = (Contest2022Path)frame->path;
            ctx->run_candidate_lap = frame->lap;
            ctx->run_candidate_speed_x10 = frame->speed_cmps_x10;
            ctx->run_confirm_count = 1U;
            if (C22_RADIO_RUN_CONFIRM_FRAMES > 1U)
            {
                ctx->leader_command = C22_CMD_IDLE;
                return;
            }
        }
        if (ctx->run_confirm_count < C22_RADIO_RUN_CONFIRM_FRAMES)
        {
            ++ctx->run_confirm_count;
        }
        ctx->leader_command = (ctx->run_confirm_count >= C22_RADIO_RUN_CONFIRM_FRAMES)
                                  ? C22_CMD_RUN : C22_CMD_IDLE;
    }
    else
    {
        ctx->run_confirm_count = 0U;
        ctx->leader_command = (Contest2022Command)frame->command;
        FollowerResetControlHistory(ctx);
    }
    ctx->mission = (Contest2022Mission)frame->mission;
    ctx->lap = frame->lap;
    ctx->base_speed_cmps = (float)frame->speed_cmps_x10 / 10.0f;

    if ((ctx->mission == C22_MISSION_3) && (ctx->lap == 2U))
    {
        ctx->path = C22_PATH_INNER;
    }
    else if ((ctx->mission == C22_MISSION_3) && (ctx->lap >= 3U))
    {
        ctx->path = C22_PATH_OUTER;
    }
    else
    {
        ctx->path = (Contest2022Path)frame->path;
    }

    if ((ctx->leader_command == C22_CMD_HOLD) ||
        (ctx->leader_command == C22_CMD_STOP))
    {
        ctx->leader_stopped_ms = ctx->last_radio_ms;
        ctx->io.stop_motors();
        if (ctx->leader_command == C22_CMD_STOP)
        {
            ctx->state = C22_STATE_FINISHED;
        }
    }
}

void Contest2022_FollowerTick(Contest2022 *ctx)
{
    uint16_t distance_mm = 0U;
    float distance_error;
    float derivative;
    float speed_adjust;
    float target_speed;
    uint32_t now = Contest2022_Now(ctx);

    if ((uint32_t)(now - ctx->last_radio_ms) > C22_RADIO_TIMEOUT_MS)
    {
        ctx->io.stop_motors();
        FollowerResetControlHistory(ctx);
        ctx->fault = C22_FAULT_RADIO_TIMEOUT;
        ctx->state = C22_STATE_FAULT;
        return;
    }

    if ((ctx->io.encoder_fault != NULL) && ctx->io.encoder_fault())
    {
        ctx->io.stop_motors();
        FollowerResetControlHistory(ctx);
        ctx->fault = C22_FAULT_ENCODER;
        ctx->state = C22_STATE_FAULT;
        return;
    }

    if (ctx->leader_command != C22_CMD_RUN)
    {
        ctx->io.stop_motors();
        FollowerResetControlHistory(ctx);
        return;
    }

    if ((ctx->io.front_distance_mm == NULL) ||
        !ctx->io.front_distance_mm(&distance_mm))
    {
        ctx->io.stop_motors();
        FollowerResetControlHistory(ctx);
        ctx->fault = C22_FAULT_TOF_INVALID;
        ctx->state = C22_STATE_FAULT;
        return;
    }

    if (distance_mm <= C22_FOLLOW_EMERGENCY_MM)
    {
        ctx->io.stop_motors();
        FollowerResetControlHistory(ctx);
        ctx->fault = C22_FAULT_TOF_TOO_CLOSE;
        ctx->state = C22_STATE_FAULT;
        return;
    }

    ctx->tof_last_mm = distance_mm;
    ctx->tof_samples_mm[ctx->tof_sample_index] = distance_mm;
    ctx->tof_sample_index = (uint8_t)((ctx->tof_sample_index + 1U) % 3U);
    if (ctx->tof_sample_count < 3U) ++ctx->tof_sample_count;
    if (ctx->tof_sample_count >= 3U)
    {
        distance_mm = Median3(ctx->tof_samples_mm[0], ctx->tof_samples_mm[1],
                              ctx->tof_samples_mm[2]);
    }

    distance_error = (float)distance_mm - (float)C22_FOLLOW_TARGET_MM;
    ctx->follow_integral = LimitFloat(ctx->follow_integral + distance_error,
                                      -1000.0f, 1000.0f);
    derivative = distance_error - ctx->follow_last_error;
    ctx->follow_last_error = distance_error;

    speed_adjust = C22_FOLLOW_KP * distance_error +
                   C22_FOLLOW_KI * ctx->follow_integral +
                   C22_FOLLOW_KD * derivative;
    speed_adjust = LimitFloat(speed_adjust, -ctx->base_speed_cmps,
                              C22_FOLLOW_MAX_CATCHUP_CMPS);
    target_speed = LimitFloat(ctx->base_speed_cmps + speed_adjust,
                              0.0f, C22_SPEED_Q4_CMPS);
    if (!Contest2022_ApplyLineControl(ctx, target_speed))
    {
        ctx->state = C22_STATE_FAULT;
    }
}

void Contest2022_FollowerStop(Contest2022 *ctx)
{
    ctx->io.stop_motors();
    FollowerResetControlHistory(ctx);
    ctx->leader_command = C22_CMD_STOP;
}
