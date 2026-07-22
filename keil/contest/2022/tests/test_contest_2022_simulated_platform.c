#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "contest_2022.h"
#include "contest_2022_config.h"

typedef struct
{
    uint32_t now_ms;
    float line_error;
    bool line_valid;
    bool mark_event;
    bool tof_valid;
    uint16_t tof_mm;
    bool encoder_fault;
    bool radio_send_ok;
    float left_target;
    float right_target;
    uint32_t stop_count;
    uint32_t reset_count;
    uint32_t radio_send_count;
} FakeHardware;

static FakeHardware hw;

static uint32_t FakeMillis(void) { return hw.now_ms; }
static float FakeLineError(bool outer_path) { (void)outer_path; return hw.line_error; }
static bool FakeLineValid(void) { return hw.line_valid; }
static bool FakeMarkEvent(void)
{
    bool event = hw.mark_event;
    hw.mark_event = false;
    return event;
}
static bool FakeTof(uint16_t *distance_mm)
{
    if (!hw.tof_valid) return false;
    *distance_mm = hw.tof_mm;
    return true;
}
static void FakeSetSpeed(float left, float right)
{
    hw.left_target = left;
    hw.right_target = right;
}
static void FakeStop(void)
{
    hw.left_target = 0.0f;
    hw.right_target = 0.0f;
    ++hw.stop_count;
}
static void FakeAlert(void) { }
static bool FakeRadioSend(const uint8_t *data, size_t length)
{
    assert(data != NULL);
    assert(length == C22_RADIO_FRAME_SIZE);
    ++hw.radio_send_count;
    return hw.radio_send_ok;
}
static void FakeResetRun(void) { ++hw.reset_count; }
static bool FakeEncoderFault(void) { return hw.encoder_fault; }

static Contest2022Platform FakePlatform(void)
{
    Contest2022Platform io = {
        FakeMillis, FakeLineError, FakeLineValid, FakeMarkEvent, FakeTof,
        FakeSetSpeed, FakeStop, FakeAlert, FakeRadioSend,
        FakeResetRun, FakeEncoderFault
    };
    return io;
}

static void ResetHardware(void)
{
    memset(&hw, 0, sizeof(hw));
    hw.line_valid = true;
    hw.tof_valid = true;
    hw.tof_mm = C22_FOLLOW_TARGET_MM;
    hw.radio_send_ok = true;
}

static void DeliverFrame(Contest2022 *ctx, uint8_t sequence,
                         Contest2022Mission mission, Contest2022Command command,
                         Contest2022Path path, uint8_t lap, int16_t speed_x10)
{
    Contest2022RadioFrame frame = {0};
    uint8_t wire[C22_RADIO_FRAME_SIZE];
    frame.sequence = sequence;
    frame.mission = (uint8_t)mission;
    frame.command = (uint8_t)command;
    frame.path = (uint8_t)path;
    frame.lap = lap;
    frame.speed_cmps_x10 = speed_x10;
    Contest2022_ProtocolFinalize(&frame);
    assert(Contest2022_ProtocolEncode(&frame, wire, sizeof(wire)));
    Contest2022_OnRadioData(ctx, wire, sizeof(wire));
}

static void TestStartValidation(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    io.line_error = NULL;
    Contest2022_Init(&ctx, C22_ROLE_LEADER, &io);
    assert(!Contest2022_Start(&ctx, C22_MISSION_1));
    assert(ctx.fault == C22_FAULT_START_CONFIG);
}

static void TestFinalWheelLimit(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_LEADER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    hw.line_error = 3.5f;
    Contest2022_Tick(&ctx);
    assert(hw.left_target <= C22_SAFE_MAX_SPEED_CMPS);
    assert(hw.right_target <= C22_SAFE_MAX_SPEED_CMPS);
    assert(hw.left_target >= -C22_SAFE_MAX_SPEED_CMPS);
    assert(hw.right_target >= -C22_SAFE_MAX_SPEED_CMPS);
}

static void TestLineLostAndReadyReset(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    uint8_t i;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_LEADER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    hw.line_valid = false;
    for (i = 0U; i < C22_LINE_LOST_STOP_TICKS; ++i) Contest2022_Tick(&ctx);
    assert(ctx.state == C22_STATE_FAULT);
    assert(ctx.fault == C22_FAULT_LINE_LOST);
    Contest2022_ResetForReady(&ctx);
    assert(ctx.state == C22_STATE_IDLE);
    assert(ctx.fault == C22_FAULT_NONE);
    assert(ctx.lap == 0U);
    assert(hw.left_target == 0.0f && hw.right_target == 0.0f);
}

static void TestEncoderFault(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_LEADER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    hw.encoder_fault = true;
    Contest2022_Tick(&ctx);
    assert(ctx.state == C22_STATE_FAULT);
    assert(ctx.fault == C22_FAULT_ENCODER);
}

static void TestFollowerRunConfirmationAndTimeout(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_FOLLOWER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    DeliverFrame(&ctx, 1U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 150);
    assert(ctx.leader_command != C22_CMD_RUN);
    DeliverFrame(&ctx, 2U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 140);
    assert(ctx.leader_command != C22_CMD_RUN);
    DeliverFrame(&ctx, 3U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 140);
    assert(ctx.leader_command == C22_CMD_RUN);
    Contest2022_Tick(&ctx);
    assert(hw.left_target > 0.0f && hw.right_target > 0.0f);
    hw.now_ms += C22_RADIO_TIMEOUT_MS + 1U;
    Contest2022_Tick(&ctx);
    assert(ctx.fault == C22_FAULT_RADIO_TIMEOUT);
}

static void TestFollowerTofFaults(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_FOLLOWER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    DeliverFrame(&ctx, 1U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 150);
    DeliverFrame(&ctx, 2U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 150);
    hw.tof_valid = false;
    Contest2022_Tick(&ctx);
    assert(ctx.fault == C22_FAULT_TOF_INVALID);

    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_FOLLOWER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_1));
    DeliverFrame(&ctx, 1U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 150);
    DeliverFrame(&ctx, 2U, C22_MISSION_1, C22_CMD_RUN, C22_PATH_OUTER, 1U, 150);
    hw.tof_mm = C22_FOLLOW_EMERGENCY_MM;
    Contest2022_Tick(&ctx);
    assert(ctx.fault == C22_FAULT_TOF_TOO_CLOSE);
}

static void TestMission4WaitAndFinish(void)
{
    Contest2022 ctx;
    Contest2022Platform io;
    ResetHardware();
    io = FakePlatform();
    Contest2022_Init(&ctx, C22_ROLE_LEADER, &io);
    assert(Contest2022_Start(&ctx, C22_MISSION_4));
    hw.mark_event = true;
    Contest2022_Tick(&ctx);
    assert(ctx.state == C22_STATE_WAITING_AT_E);
    hw.now_ms += C22_Q4_WAIT_TIME_MS;
    Contest2022_Tick(&ctx);
    assert(ctx.state == C22_STATE_RUNNING);
    hw.mark_event = true;
    Contest2022_Tick(&ctx);
    assert(ctx.state == C22_STATE_FINISHED);
}

int main(void)
{
    TestStartValidation();
    TestFinalWheelLimit();
    TestLineLostAndReadyReset();
    TestEncoderFault();
    TestFollowerRunConfirmationAndTimeout();
    TestFollowerTofFaults();
    TestMission4WaitAndFinish();
    return 0;
}
