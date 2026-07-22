#include "contest_2022_internal.h"
#include "contest_2022_config.h"

#include <string.h>

uint32_t Contest2022_Now(const Contest2022 *ctx)
{
    return (ctx->io.millis != NULL) ? ctx->io.millis() : 0U;
}

void Contest2022_EnterFault(Contest2022 *ctx, Contest2022Fault fault)
{
    if (ctx == NULL) return;
    if (ctx->io.stop_motors != NULL) ctx->io.stop_motors();
    ctx->fault = fault;
    ctx->state = C22_STATE_FAULT;
    ctx->state_started_ms = Contest2022_Now(ctx);
}

float Contest2022_LimitSpeed(float speed_cmps)
{
#if C22_SAFE_TEST_MODE
    if (speed_cmps > C22_SAFE_MAX_SPEED_CMPS)
    {
        return C22_SAFE_MAX_SPEED_CMPS;
    }
#endif
    return speed_cmps;
}

static float Contest2022_LimitWheelTarget(float speed_cmps)
{
    float limit = C22_SAFE_TEST_MODE ? C22_SAFE_MAX_SPEED_CMPS : C22_SPEED_Q4_CMPS;
    if (speed_cmps > limit) return limit;
    if (speed_cmps < -limit) return -limit;
    return speed_cmps;
}

bool Contest2022_ApplyLineControl(Contest2022 *ctx, float speed_cmps)
{
    float error = 0.0f;
    float correction;

    if ((ctx->io.line_valid != NULL) && !ctx->io.line_valid())
    {
        if (ctx->line_lost_ticks < 0xFFU) ++ctx->line_lost_ticks;
        if (ctx->line_lost_ticks >= C22_LINE_LOST_STOP_TICKS)
        {
            Contest2022_EnterFault(ctx, C22_FAULT_LINE_LOST);
            return false;
        }
        if (speed_cmps > C22_LINE_SEARCH_SPEED_CMPS)
        {
            speed_cmps = C22_LINE_SEARCH_SPEED_CMPS;
        }
    }
    else
    {
        ctx->line_lost_ticks = 0U;
    }

    speed_cmps = Contest2022_LimitSpeed(speed_cmps);

    if (ctx->io.line_error != NULL)
    {
        error = ctx->io.line_error(ctx->path == C22_PATH_OUTER);
    }
    correction = ctx->line_kp * error;
    ctx->io.set_wheel_speed_cmps(
        Contest2022_LimitWheelTarget(speed_cmps - correction),
        Contest2022_LimitWheelTarget(speed_cmps + correction));
    return true;
}

void Contest2022_Init(Contest2022 *ctx, Contest2022Role role,
                      const Contest2022Platform *platform)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->role = role;
    ctx->state = C22_STATE_IDLE;
    ctx->path = C22_PATH_OUTER;
    ctx->line_kp = 3.0f;
    ctx->fault = C22_FAULT_NONE;
    if (platform != NULL)
    {
        ctx->io = *platform;
    }
}

bool Contest2022_Start(Contest2022 *ctx, Contest2022Mission mission)
{
    if ((ctx == NULL) || (ctx->io.millis == NULL) ||
        (ctx->io.line_error == NULL) || (ctx->io.line_valid == NULL) ||
        (ctx->io.set_wheel_speed_cmps == NULL) ||
        (ctx->io.stop_motors == NULL) ||
        (ctx->io.reset_run_state == NULL) ||
        (ctx->io.encoder_fault == NULL) ||
        (mission < C22_MISSION_1) || (mission > C22_MISSION_4))
    {
        if (ctx != NULL) ctx->fault = C22_FAULT_START_CONFIG;
        return false;
    }
    if (((ctx->role == C22_ROLE_LEADER) &&
         ((ctx->io.stop_mark_event == NULL) || (ctx->io.radio_send == NULL))) ||
        ((ctx->role == C22_ROLE_FOLLOWER) && (ctx->io.front_distance_mm == NULL)))
    {
        ctx->fault = C22_FAULT_START_CONFIG;
        return false;
    }

    ctx->mission = mission;
    ctx->state = C22_STATE_RUNNING;
    ctx->lap = 0U;
    ctx->path = C22_PATH_OUTER;
    ctx->state_started_ms = Contest2022_Now(ctx);
    ctx->follow_integral = 0.0f;
    ctx->follow_last_error = 0.0f;
    ctx->line_lost_ticks = 0U;
    ctx->radio_rx_seen = 0U;
    ctx->run_confirm_count = 0U;
    ctx->radio_tx_fail_count = 0U;
    ctx->radio_invalid_frames = 0U;
    ctx->fault = C22_FAULT_NONE;
    if (ctx->io.reset_run_state != NULL)
    {
        ctx->io.reset_run_state();
    }

    if (ctx->role == C22_ROLE_LEADER)
    {
        Contest2022_LeaderStart(ctx);
    }
    else
    {
        Contest2022_FollowerStart(ctx);
    }
    return true;
}

void Contest2022_Tick(Contest2022 *ctx)
{
    if ((ctx == NULL) ||
        ((ctx->state != C22_STATE_RUNNING) &&
         (ctx->state != C22_STATE_WAITING_AT_E)))
    {
        return;
    }

    if (ctx->role == C22_ROLE_LEADER)
    {
        Contest2022_LeaderTick(ctx);
    }
    else
    {
        Contest2022_FollowerTick(ctx);
    }
}

void Contest2022_Stop(Contest2022 *ctx)
{
    if (ctx == NULL)
    {
        return;
    }
    if (ctx->role == C22_ROLE_LEADER)
    {
        Contest2022_LeaderStop(ctx);
    }
    else
    {
        Contest2022_FollowerStop(ctx);
    }
    ctx->state = C22_STATE_FINISHED;
}

void Contest2022_ResetForReady(Contest2022 *ctx)
{
    if (ctx == NULL) return;
    if (ctx->io.stop_motors != NULL) ctx->io.stop_motors();
    ctx->state = C22_STATE_IDLE;
    ctx->mission = C22_MISSION_NONE;
    ctx->path = C22_PATH_OUTER;
    ctx->leader_command = C22_CMD_IDLE;
    ctx->lap = 0U;
    ctx->target_laps = 0U;
    ctx->line_lost_ticks = 0U;
    ctx->radio_rx_seen = 0U;
    ctx->run_confirm_count = 0U;
    ctx->radio_tx_fail_count = 0U;
    ctx->follow_integral = 0.0f;
    ctx->follow_last_error = 0.0f;
    ctx->tof_sample_count = 0U;
    ctx->tof_sample_index = 0U;
    ctx->tof_last_mm = 0U;
    ctx->fault = C22_FAULT_NONE;
    if (ctx->io.reset_run_state != NULL) ctx->io.reset_run_state();
}

void Contest2022_OnRadioData(Contest2022 *ctx, const uint8_t *data, size_t length)
{
    Contest2022RadioFrame frame;

    if ((ctx == NULL) || (ctx->role != C22_ROLE_FOLLOWER))
    {
        return;
    }
    if (Contest2022_ProtocolDecode(data, length, &frame))
    {
        Contest2022_FollowerOnFrame(ctx, &frame);
    }
}

void Contest2022_OnRadioInvalid(Contest2022 *ctx)
{
    if ((ctx != NULL) && (ctx->radio_invalid_frames < 0xFFFFU))
    {
        ++ctx->radio_invalid_frames;
    }
}
