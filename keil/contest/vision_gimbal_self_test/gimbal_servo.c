#include "gimbal_servo.h"
#include "ti_msp_dl_config.h"
#include <ti/driverlib/dl_timera.h>

/* Pan: WHEELTEC 360-degree continuous servo, visual closed-loop speed control.
 * Tilt: default 180/270-degree positional servo. Change the limits only after
 * confirming the fitted rocker servo and mechanical travel. */
#define SERVO_TIMER_HZ          125000.0f
#define SERVO_PERIOD_TICKS      2500U
#define PAN_NEUTRAL_US          1500.0f
#define PAN_MAX_OFFSET_US        260.0f
#define PAN_KP_US_PER_NORM       230.0f
#define PAN_KD_US_PER_NORM        55.0f
#define TILT_CENTER_US          1500.0f
#define TILT_MIN_US              750.0f
#define TILT_MAX_US             2250.0f
#define TILT_STEP_US_PER_NORM      8.0f
#define VISION_DEADBAND_NORM       0.05f

static float s_pan_us;
static float s_tilt_us;
static float s_last_x;

static float limitf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static uint16_t pulse_to_compare(float us)
{
    float ticks = us * (SERVO_TIMER_HZ / 1000000.0f);
    ticks = limitf(ticks, 1.0f, (float)(SERVO_PERIOD_TICKS - 1U));
    return (uint16_t)((float)SERVO_PERIOD_TICKS - ticks);
}

static void write_servos(void)
{
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, pulse_to_compare(s_pan_us), DL_TIMER_CC_0_INDEX);
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, pulse_to_compare(s_tilt_us), DL_TIMER_CC_1_INDEX);
}

void GimbalServo_Init(void)
{
    DL_TimerA_stopCounter(PWM_0_INST);
    DL_TimerA_setLoadValue(PWM_0_INST, SERVO_PERIOD_TICKS - 1U);
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C0_IOMUX, GPIO_PWM_0_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_PWM_0_C0_PORT, GPIO_PWM_0_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_PWM_0_C1_IOMUX, GPIO_PWM_0_C1_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_PWM_0_C1_PORT, GPIO_PWM_0_C1_PIN);
    s_pan_us = PAN_NEUTRAL_US;
    s_tilt_us = TILT_CENTER_US;
    s_last_x = 0.0f;
    write_servos();
    DL_TimerA_startCounter(PWM_0_INST);
}

void GimbalServo_StopPan(void)
{
    s_pan_us = PAN_NEUTRAL_US;
    s_last_x = 0.0f;
    write_servos();
}

void GimbalServo_Track(float error_x, float error_y)
{
    float command;
    if (error_x > -VISION_DEADBAND_NORM && error_x < VISION_DEADBAND_NORM) error_x = 0.0f;
    if (error_y > -VISION_DEADBAND_NORM && error_y < VISION_DEADBAND_NORM) error_y = 0.0f;
    command = PAN_KP_US_PER_NORM * error_x + PAN_KD_US_PER_NORM * (error_x - s_last_x);
    command = limitf(command, -PAN_MAX_OFFSET_US, PAN_MAX_OFFSET_US);
    s_pan_us = PAN_NEUTRAL_US + command;
    /* Positive image Y is downward: increase/decrease may need one sign flip
       after checking the actual tilt-servo mounting direction. */
    s_tilt_us = limitf(s_tilt_us + TILT_STEP_US_PER_NORM * error_y,
                       TILT_MIN_US, TILT_MAX_US);
    s_last_x = error_x;
    write_servos();
}

float GimbalServo_GetPanPulseUs(void) { return s_pan_us; }
float GimbalServo_GetTiltPulseUs(void) { return s_tilt_us; }
