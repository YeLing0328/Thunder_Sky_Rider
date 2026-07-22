#include "contest_2022_internal.h"
#include "contest_2022_config.h"

/* ==================== LEADER CAR CODE ==================== */

static bool LeaderSend(Contest2022 *ctx, Contest2022Command command)
{
    Contest2022RadioFrame frame;
    uint8_t wire[C22_RADIO_FRAME_SIZE];

    if (ctx->io.radio_send == NULL)
    {
        return false;
    }
    frame.magic = C22_RADIO_MAGIC;
    frame.sequence = ++ctx->radio_sequence;
    frame.mission = (uint8_t)ctx->mission;
    frame.command = (uint8_t)command;
    frame.path = (uint8_t)ctx->path;
    frame.lap = ctx->lap;
    frame.reserved = 0U;
    frame.speed_cmps_x10 = (int16_t)(ctx->base_speed_cmps * 10.0f);
    Contest2022_ProtocolFinalize(&frame);
    if (!Contest2022_ProtocolEncode(&frame, wire, sizeof(wire)))
    {
        return false;
    }
    if (ctx->io.radio_send(wire, sizeof(wire)))
    {
        ctx->radio_tx_fail_count = 0U;
        ctx->last_radio_ms = Contest2022_Now(ctx);
        return true;
    }

    if (ctx->radio_tx_fail_count < 0xFFU) ++ctx->radio_tx_fail_count;
    if (ctx->radio_tx_fail_count >= C22_RADIO_TX_FAIL_LIMIT)
    {
        Contest2022_EnterFault(ctx, C22_FAULT_RADIO_TX);
        frame.sequence = ++ctx->radio_sequence;
        frame.command = (uint8_t)C22_CMD_STOP;
        Contest2022_ProtocolFinalize(&frame);
        if (Contest2022_ProtocolEncode(&frame, wire, sizeof(wire)))
        {
            (void)ctx->io.radio_send(wire, sizeof(wire));
        }
    }
    return false;
}

static void LeaderFinish(Contest2022 *ctx)
{
    ctx->io.stop_motors();
    ctx->state = C22_STATE_FINISHED;
    LeaderSend(ctx, C22_CMD_STOP);
}

static void LeaderSelectLapPath(Contest2022 *ctx)
{
    /* Q3: lap1 both outer; lap2 leader outer/follower inner;
       lap3 leader inner/follower outer. */
    ctx->path = ((ctx->mission == C22_MISSION_3) && (ctx->lap >= 2U))
                    ? C22_PATH_INNER
                    : C22_PATH_OUTER;
}

void Contest2022_LeaderStart(Contest2022 *ctx)
{
    ctx->target_laps = (ctx->mission == C22_MISSION_1) ? 1U :
                       (ctx->mission == C22_MISSION_2) ? 2U :
                       (ctx->mission == C22_MISSION_3) ? 3U : 1U;
    ctx->base_speed_cmps = (ctx->mission == C22_MISSION_1) ? C22_SPEED_Q1_CMPS :
                           (ctx->mission == C22_MISSION_2) ? C22_SPEED_Q2_CMPS :
                           (ctx->mission == C22_MISSION_3) ? C22_SPEED_Q3_DEFAULT_CMPS :
                                                             C22_SPEED_Q4_CMPS;
    ctx->base_speed_cmps = Contest2022_LimitSpeed(ctx->base_speed_cmps);
    ctx->lap = 1U;
    LeaderSelectLapPath(ctx);
    LeaderSend(ctx, C22_CMD_RUN);
}

void Contest2022_LeaderTick(Contest2022 *ctx)
{
    uint32_t now = Contest2022_Now(ctx);

    if ((ctx->io.encoder_fault != NULL) && ctx->io.encoder_fault())
    {
        Contest2022_EnterFault(ctx, C22_FAULT_ENCODER);
        LeaderSend(ctx, C22_CMD_STOP);
        return;
    }

    if ((uint32_t)(now - ctx->last_radio_ms) >= C22_RADIO_HEARTBEAT_MS)
    {
        LeaderSend(ctx, (ctx->state == C22_STATE_WAITING_AT_E)
                            ? C22_CMD_HOLD : C22_CMD_RUN);
        if (ctx->state == C22_STATE_FAULT) return;
    }

    if (ctx->state == C22_STATE_WAITING_AT_E)
    {
        ctx->io.stop_motors();
        if ((uint32_t)(now - ctx->state_started_ms) >= C22_Q4_WAIT_TIME_MS)
        {
            ctx->state = C22_STATE_RUNNING;
            LeaderSend(ctx, C22_CMD_RUN);
        }
        return;
    }

    if (!Contest2022_ApplyLineControl(ctx, ctx->base_speed_cmps))
    {
        LeaderSend(ctx, C22_CMD_STOP);
        return;
    }

    if ((ctx->io.stop_mark_event != NULL) && ctx->io.stop_mark_event())
    {
        if (ctx->mission == C22_MISSION_4)
        {
            /* Q4 first encountered marker is E (wait 5 s), next is A (finish). */
            if (ctx->lap == 1U)
            {
                ctx->lap = 2U; /* marker phase, not a completed lap count */
                ctx->state = C22_STATE_WAITING_AT_E;
                ctx->state_started_ms = now;
                ctx->io.stop_motors();
                if (ctx->io.alert != NULL) ctx->io.alert();
                LeaderSend(ctx, C22_CMD_HOLD);
            }
            else
            {
                LeaderFinish(ctx);
            }
            return;
        }

        if (ctx->lap >= ctx->target_laps)
        {
            LeaderFinish(ctx);
        }
        else
        {
            ++ctx->lap;
            LeaderSelectLapPath(ctx);
            LeaderSend(ctx, C22_CMD_RUN);
        }
    }
}

void Contest2022_LeaderStop(Contest2022 *ctx)
{
    ctx->io.stop_motors();
    LeaderSend(ctx, C22_CMD_STOP);
}
