#include "line_self_test.h"

#include "hal_encode.h"
#include "hal_gray.h"
#include "hal_tb6612.h"
#include "ti_msp_dl_config.h"
#include <ti/driverlib/dl_timerg.h>

/* Conservative first-ground defaults. One complete gray frame arrives every 40 ms. */
#define LINE_BASE_SPEED_CMPS       13.0f
#define LINE_CURVE_SPEED_CMPS       9.0f
#define LINE_CORNER_SPEED_CMPS      7.0f
#define LINE_SEARCH_SPEED_CMPS      5.0f
#define LINE_STEER_KP               3.2f
#define LINE_STEER_KD               4.6f
#define LINE_STEER_LIMIT_CMPS      10.0f
#define LINE_TARGET_STEP_CMPS       1.2f
#define LINE_CORNER_CONFIRM_FRAMES  2U
#define LINE_CROSS_CONFIRM_FRAMES   2U
#define LINE_CROSS_HOLD_TICKS      18U
#define LINE_LOST_SEARCH_TICKS     70U
#define LINE_CORNER_TIMEOUT_TICKS 120U
#define LINE_ENCODER_FAULT_TICKS   80U
#define SPEED_KP_PWM_PER_CMPS       1.8f
#define SPEED_KI_PWM_PER_CMPS       0.10f
#define MOTOR_PWM_LIMIT            65.0f
#define MOTOR_PWM_DEADZONE          4.0f

static volatile LineSelfTestState s_state;
static volatile LineSelfTestFault s_fault;
static uint8_t s_running;
static uint8_t s_last_mask;
static int8_t s_last_direction;
static uint16_t s_state_ticks;
static uint16_t s_lost_ticks;
static uint16_t s_left_stall_ticks;
static uint16_t s_right_stall_ticks;
static uint8_t s_left_corner_frames;
static uint8_t s_right_corner_frames;
static uint8_t s_cross_frames;
static float s_last_error;
static float s_prev_control_error;
static float s_target_left;
static float s_target_right;
static float s_integral_left;
static float s_integral_right;

static float limitf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static float rampf(float now, float target, float step)
{
    if (target > now + step) return now + step;
    if (target < now - step) return now - step;
    return target;
}

static float absf(float x) { return (x >= 0.0f) ? x : -x; }

static uint16_t pwm_compare(float pwm)
{
    float mag = absf(pwm);
    if (mag > 99.0f) mag = 99.0f;
    return (uint16_t)(99U - (uint16_t)mag);
}

static void motor_hardware_stop(void)
{
    AIN1_OUT(0); AIN2_OUT(0); BIN1_OUT(0); BIN2_OUT(0);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
}

static float speed_pi(float target, float feedback, float *integral)
{
    float error = target - feedback;
    *integral = limitf(*integral + SPEED_KI_PWM_PER_CMPS * error, -25.0f, 25.0f);
    if (absf(target) < 0.2f) {
        *integral = 0.0f;
        return 0.0f;
    }
    error = SPEED_KP_PWM_PER_CMPS * error + *integral;
    error += (error >= 0.0f) ? MOTOR_PWM_DEADZONE : -MOTOR_PWM_DEADZONE;
    return limitf(error, -MOTOR_PWM_LIMIT, MOTOR_PWM_LIMIT);
}

static void motor_tick(float left_target, float right_target)
{
    float lpwm, rpwm;
    s_target_left = rampf(s_target_left, left_target, LINE_TARGET_STEP_CMPS);
    s_target_right = rampf(s_target_right, right_target, LINE_TARGET_STEP_CMPS);
    get_wheel_speed();
    lpwm = speed_pi(s_target_left, wheel_speed_cmps[WHEEL_LR], &s_integral_left);
    rpwm = speed_pi(s_target_right, wheel_speed_cmps[WHEEL_RR], &s_integral_right);

    if (lpwm >= 0.0f) { BIN1_OUT(1); BIN2_OUT(0); }
    else { BIN1_OUT(0); BIN2_OUT(1); }
    if (rpwm >= 0.0f) { AIN1_OUT(1); AIN2_OUT(0); }
    else { AIN1_OUT(0); AIN2_OUT(1); }
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, pwm_compare(lpwm), DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, pwm_compare(rpwm), DL_TIMER_CC_1_INDEX);

    if (absf(s_target_left) > 4.0f && absf(wheel_speed_cmps[WHEEL_LR]) < 0.5f) ++s_left_stall_ticks;
    else s_left_stall_ticks = 0U;
    if (absf(s_target_right) > 4.0f && absf(wheel_speed_cmps[WHEEL_RR]) < 0.5f) ++s_right_stall_ticks;
    else s_right_stall_ticks = 0U;
}

static void set_state(LineSelfTestState state)
{
    if (s_state != state) {
        s_state = state;
        s_state_ticks = 0U;
    }
}

static void fault_stop(LineSelfTestFault fault)
{
    s_fault = fault;
    s_running = 0U;
    s_state = LINE_TEST_FAULT_STOP;
    s_target_left = s_target_right = 0.0f;
    motor_hardware_stop();
}

void LineSelfTest_Init(void)
{
    s_state = LINE_TEST_STOPPED;
    s_fault = LINE_TEST_FAULT_NONE;
    s_running = 0U;
    s_last_direction = 1;
    s_last_error = 0.0f;
    s_prev_control_error = 0.0f;
    s_target_left = s_target_right = 0.0f;
    s_integral_left = s_integral_right = 0.0f;
    motor_hardware_stop();
}

void LineSelfTest_Start(void)
{
    s_fault = LINE_TEST_FAULT_NONE;
    s_running = 1U;
    s_state_ticks = s_lost_ticks = 0U;
    s_left_stall_ticks = s_right_stall_ticks = 0U;
    s_left_corner_frames = s_right_corner_frames = s_cross_frames = 0U;
    s_last_error = gray_status;
    s_prev_control_error = gray_status;
    s_last_direction = (gray_status < 0.0f) ? -1 : 1;
    set_state(LINE_TEST_NORMAL);
}

void LineSelfTest_Stop(void)
{
    s_running = 0U;
    s_state = LINE_TEST_STOPPED;
    s_fault = LINE_TEST_FAULT_NONE;
    s_target_left = s_target_right = 0.0f;
    s_integral_left = s_integral_right = 0.0f;
    motor_hardware_stop();
}

void LineSelfTest_Tick10ms(void)
{
    float error, steer, base;
    uint8_t mask;
    if (!s_running) { motor_hardware_stop(); return; }
    ++s_state_ticks;

    if (gray_frame_ready != 0U) {
        gray_frame_ready = 0U;
        mask = (uint8_t)(gray_state.state & 0xFFU);
        s_last_mask = mask;
        if (mask == 0xFFU) ++s_cross_frames; else s_cross_frames = 0U;
        if (((mask & 0x07U) != 0U) && ((mask & 0x18U) == 0U)) ++s_left_corner_frames;
        else s_left_corner_frames = 0U;
        if (((mask & 0xE0U) != 0U) && ((mask & 0x18U) == 0U)) ++s_right_corner_frames;
        else s_right_corner_frames = 0U;

        if (gray_line_valid != 0U && mask != 0xFFU) {
            s_lost_ticks = 0U;
            s_last_error = gray_status;
            if (gray_status < -0.15f) s_last_direction = -1;
            else if (gray_status > 0.15f) s_last_direction = 1;
        } else if (mask == 0U) {
            s_lost_ticks += 4U;
        }
    }

    if (s_cross_frames >= LINE_CROSS_CONFIRM_FRAMES) set_state(LINE_TEST_CROSS);
    else if (s_left_corner_frames >= LINE_CORNER_CONFIRM_FRAMES) set_state(LINE_TEST_LEFT_CORNER);
    else if (s_right_corner_frames >= LINE_CORNER_CONFIRM_FRAMES) set_state(LINE_TEST_RIGHT_CORNER);

    if (s_lost_ticks > LINE_LOST_SEARCH_TICKS) {
        fault_stop(LINE_TEST_FAULT_LINE_LOST);
        return;
    }
    if (s_lost_ticks > 0U && s_state != LINE_TEST_CROSS) {
        set_state((s_last_direction < 0) ? LINE_TEST_SEARCH_LEFT : LINE_TEST_SEARCH_RIGHT);
    }

    switch (s_state) {
    case LINE_TEST_CROSS:
        /* Ignore the ambiguous all-black centroid and continue the pre-cross heading. */
        steer = limitf(LINE_STEER_KP * s_last_error, -3.0f, 3.0f);
        motor_tick(LINE_CURVE_SPEED_CMPS + steer, LINE_CURVE_SPEED_CMPS - steer);
        if (s_state_ticks >= LINE_CROSS_HOLD_TICKS && s_last_mask != 0xFFU) set_state(LINE_TEST_NORMAL);
        break;
    case LINE_TEST_LEFT_CORNER:
        motor_tick(-LINE_CORNER_SPEED_CMPS, LINE_CORNER_SPEED_CMPS);
        if ((s_last_mask & 0x18U) != 0U) set_state(LINE_TEST_NORMAL);
        else if (s_state_ticks > LINE_CORNER_TIMEOUT_TICKS) fault_stop(LINE_TEST_FAULT_LINE_LOST);
        break;
    case LINE_TEST_RIGHT_CORNER:
        motor_tick(LINE_CORNER_SPEED_CMPS, -LINE_CORNER_SPEED_CMPS);
        if ((s_last_mask & 0x18U) != 0U) set_state(LINE_TEST_NORMAL);
        else if (s_state_ticks > LINE_CORNER_TIMEOUT_TICKS) fault_stop(LINE_TEST_FAULT_LINE_LOST);
        break;
    case LINE_TEST_SEARCH_LEFT:
        motor_tick(-LINE_SEARCH_SPEED_CMPS, LINE_SEARCH_SPEED_CMPS);
        if (gray_line_valid != 0U) set_state(LINE_TEST_NORMAL);
        break;
    case LINE_TEST_SEARCH_RIGHT:
        motor_tick(LINE_SEARCH_SPEED_CMPS, -LINE_SEARCH_SPEED_CMPS);
        if (gray_line_valid != 0U) set_state(LINE_TEST_NORMAL);
        break;
    case LINE_TEST_NORMAL:
    default:
        error = gray_status;
        steer = LINE_STEER_KP * error + LINE_STEER_KD * (error - s_prev_control_error);
        steer = limitf(steer, -LINE_STEER_LIMIT_CMPS, LINE_STEER_LIMIT_CMPS);
        base = (absf(error) > 1.4f) ? LINE_CURVE_SPEED_CMPS : LINE_BASE_SPEED_CMPS;
        motor_tick(base + steer, base - steer);
        s_prev_control_error = error;
        break;
    }

    if (s_left_stall_ticks > LINE_ENCODER_FAULT_TICKS) fault_stop(LINE_TEST_FAULT_LEFT_ENCODER);
    else if (s_right_stall_ticks > LINE_ENCODER_FAULT_TICKS) fault_stop(LINE_TEST_FAULT_RIGHT_ENCODER);
}

uint8_t LineSelfTest_IsRunning(void) { return s_running; }
LineSelfTestState LineSelfTest_GetState(void) { return s_state; }
LineSelfTestFault LineSelfTest_GetFault(void) { return s_fault; }
