#include "contest_2022_internal.h"
#include "contest_2022_config.h"

/* ==================== FOLLOWER CAR CODE ==================== */

static float LimitFloat(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

void Contest2022_FollowerStart(Contest2022 *ctx)
{
    /* Follower waits for the leader's RUN frame. */
    ctx->leader_command = C22_CMD_IDLE;
    ctx->last_radio_ms = Contest2022_Now(ctx);
    ctx->io.stop_motors();
}

void Contest2022_FollowerOnFrame(Contest2022 *ctx,
                                 const Contest2022RadioFrame *frame)
{
    if (frame->sequence == ctx->last_rx_sequence)
    {
        return;
    }

    ctx->last_rx_sequence = frame->sequence;
    ctx->last_radio_ms = Contest2022_Now(ctx);
    ctx->mission = (Contest2022Mission)frame->mission;
    ctx->leader_command = (Contest2022Command)frame->command;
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
        ctx->state = C22_STATE_FAULT;
        return;
    }

    if (ctx->leader_command != C22_CMD_RUN)
    {
        ctx->io.stop_motors();
        return;
    }

    if ((ctx->io.front_distance_mm == NULL) ||
        !ctx->io.front_distance_mm(&distance_mm))
    {
        ctx->io.stop_motors();
        ctx->state = C22_STATE_FAULT;
        return;
    }

    if (distance_mm <= C22_FOLLOW_EMERGENCY_MM)
    {
        ctx->io.stop_motors();
        return;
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
    ctx->leader_command = C22_CMD_STOP;
}
