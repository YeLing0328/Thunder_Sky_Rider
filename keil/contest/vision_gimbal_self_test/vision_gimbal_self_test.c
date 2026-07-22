#include "vision_gimbal_self_test.h"
#include "gimbal_servo.h"
#include "vision_protocol.h"
#include "hal_encode.h"
#include "hal_tb6612.h"
#include "ti_msp_dl_config.h"
#include <ti/driverlib/dl_timerg.h>

#define CAMERA_WIDTH_DEFAULT  320.0f
#define CAMERA_HEIGHT_DEFAULT 240.0f
#define CHASSIS_TURN_MAX_CMPS    7.0f
#define CHASSIS_TURN_KP_CMPS     6.0f
#define CHASSIS_DEADBAND_NORM    0.10f
#define SPEED_KP                 1.8f
#define SPEED_KI                 0.10f
#define PWM_LIMIT               55.0f

static volatile VisionGimbalState s_state;
static uint8_t s_running;
static uint16_t s_countdown_ms;
static uint16_t s_lost_ms;
static float s_integral_l, s_integral_r;

static float absf(float x) { return x >= 0.0f ? x : -x; }
static float limitf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
static uint16_t compare_from_pwm(float pwm)
{
    float a = absf(pwm);
    if (a > 99.0f) a = 99.0f;
    return (uint16_t)(99U - (uint16_t)a);
}

static void chassis_stop(void)
{
    AIN1_OUT(0); AIN2_OUT(0); BIN1_OUT(0); BIN2_OUT(0);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
    s_integral_l = s_integral_r = 0.0f;
}

static float speed_pi(float target, float feedback, float *integral)
{
    float error = target - feedback;
    if (absf(target) < 0.1f) { *integral = 0.0f; return 0.0f; }
    *integral = limitf(*integral + SPEED_KI * error, -20.0f, 20.0f);
    return limitf(SPEED_KP * error + *integral, -PWM_LIMIT, PWM_LIMIT);
}

static void chassis_tick(float left, float right)
{
    float lpwm, rpwm;
    get_wheel_speed();
    lpwm = speed_pi(left, wheel_speed_cmps[WHEEL_LR], &s_integral_l);
    rpwm = speed_pi(right, wheel_speed_cmps[WHEEL_RR], &s_integral_r);
    if (lpwm >= 0.0f) { BIN1_OUT(1); BIN2_OUT(0); } else { BIN1_OUT(0); BIN2_OUT(1); }
    if (rpwm >= 0.0f) { AIN1_OUT(1); AIN2_OUT(0); } else { AIN1_OUT(0); AIN2_OUT(1); }
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, compare_from_pwm(lpwm), DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, compare_from_pwm(rpwm), DL_TIMER_CC_1_INDEX);
}

void VisionGimbal_Init(void)
{
    VisionProtocol_Init();
    GimbalServo_Init();
    s_running = 0U;
    s_state = VG_STOPPED;
    chassis_stop();
}

void VisionGimbal_Start(void)
{
    chassis_stop();
    GimbalServo_StopPan();
    s_running = 1U;
    s_countdown_ms = 3000U;
    s_lost_ms = 0U;
    s_state = VG_COUNTDOWN;
}

void VisionGimbal_Stop(void)
{
    s_running = 0U;
    s_state = VG_STOPPED;
    s_countdown_ms = 0U;
    chassis_stop();
    GimbalServo_StopPan();
    VisionProtocol_SendCommand(0x03U);
}

void VisionGimbal_Tick10ms(void)
{
    VisionTarget t;
    float cx, cy, ex, ey, turn;
    VisionProtocol_Tick10ms();
    if (!s_running) { chassis_stop(); return; }
    if (s_state == VG_COUNTDOWN) {
        chassis_stop();
        GimbalServo_StopPan();
        if (s_countdown_ms > 10U) s_countdown_ms -= 10U;
        else {
            s_countdown_ms = 0U;
            s_state = VG_WAIT_TARGET;
            VisionProtocol_SendCommand(0x01U);
        }
        return;
    }
    t = VisionProtocol_GetTarget();
    if (!t.valid || t.age_ms > 250U) {
        chassis_stop();
        GimbalServo_StopPan();
        if (s_lost_ms < 60000U) s_lost_ms += 10U;
        s_state = (s_lost_ms > 500U) ? VG_TARGET_LOST : VG_WAIT_TARGET;
        return;
    }
    s_lost_ms = 0U;
    cx = CAMERA_WIDTH_DEFAULT * 0.5f;
    cy = CAMERA_HEIGHT_DEFAULT * 0.5f;
    ex = ((float)t.x + 0.5f * (float)t.w - cx) / cx;
    ey = ((float)t.y + 0.5f * (float)t.h - cy) / cy;
    ex = limitf(ex, -1.0f, 1.0f);
    ey = limitf(ey, -1.0f, 1.0f);
    GimbalServo_Track(ex, ey);
    if (absf(ex) < CHASSIS_DEADBAND_NORM) turn = 0.0f;
    else turn = limitf(CHASSIS_TURN_KP_CMPS * ex, -CHASSIS_TURN_MAX_CMPS, CHASSIS_TURN_MAX_CMPS);
    /* Chassis only pivots to assist pan tracking; it does not drive forward. */
    chassis_tick(turn, -turn);
    s_state = VG_TRACKING;
}

uint8_t VisionGimbal_IsRunning(void) { return s_running; }
VisionGimbalState VisionGimbal_GetState(void) { return s_state; }
uint16_t VisionGimbal_GetCountdownMs(void) { return s_countdown_ms; }
