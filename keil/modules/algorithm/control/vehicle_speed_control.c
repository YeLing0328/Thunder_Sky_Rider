#include "vehicle_speed_control.h"

#include "hal_tb6612.h"
#include "mt_flag.h"
#include "mt_test.h"
#include "ti_msp_dl_config.h"


#define SPEED_OUTPUT_STEP_MIN       0.10f
#define SPEED_OUTPUT_STEP_MAX       3.0f
#define SPEED_PWM_DEADZONE          3.0f
#define MOTOR_SPEED_SCALE           1.0f
#define MOTOR_LEFT_OUTPUT_SCALE     1.00f
#define MOTOR_RIGHT_OUTPUT_SCALE    0.92f

static float speed_error[WHEEL_NUM];
static float speed_feedback[WHEEL_NUM];
static float speed_error_last[WHEEL_NUM];
static bool s_feedback_fault;

static float SpeedAbs(float value)
{
    return (value >= 0.0f) ? value : -value;
}

static float SpeedLimit(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void SpeedControlOne(uint8_t wheel, float target, float kp, float ki)
{
    static uint16_t no_feedback_ticks[WHEEL_NUM];
    const uint16_t feedback_loss_limit = 40U;

    speed_feedback[wheel] = wheel_speed_cmps[wheel];
    if ((SpeedAbs(target) >= 3.0f) && (SpeedAbs(speed_feedback[wheel]) < 0.5f)) {
        if (no_feedback_ticks[wheel] < 0xFFFFU) ++no_feedback_ticks[wheel];
    } else {
        no_feedback_ticks[wheel] = 0U;
    }

    speed_error[wheel] = SpeedLimit(target - speed_feedback[wheel],
                                    -speed_err_max, speed_err_max);
    speed_integral[wheel] = SpeedLimit(
        speed_integral[wheel] + ki * speed_error[wheel],
        -speed_integral_max, speed_integral_max);
    if (no_feedback_ticks[wheel] >= feedback_loss_limit) {
        s_feedback_fault = true;
        speed_integral[wheel] = 0.0f;
        speed_output[wheel] = SpeedLimit(speed_output[wheel], -25.0f, 25.0f);
    }

    add_limit[wheel] = SpeedLimit(
        ki * speed_error[wheel] + kp * (speed_error[wheel] - speed_error_last[wheel]),
        -SPEED_OUTPUT_STEP_MAX, SPEED_OUTPUT_STEP_MAX);
    if (SpeedAbs(add_limit[wheel]) > SPEED_OUTPUT_STEP_MIN) {
        speed_output[wheel] += add_limit[wheel];
    }
    speed_output[wheel] = SpeedLimit(speed_output[wheel],
                                     -(float)motor_max_default,
                                     (float)motor_max_default);
    if (no_feedback_ticks[wheel] >= feedback_loss_limit) {
        speed_output[wheel] = SpeedLimit(speed_output[wheel], -25.0f, 25.0f);
    }
    if ((target > 0.0f) && (speed_output[wheel] < 0.0f)) {
        speed_output[wheel] = 0.0f;
        speed_integral[wheel] = 0.0f;
    } else if ((target < 0.0f) && (speed_output[wheel] > 0.0f)) {
        speed_output[wheel] = 0.0f;
        speed_integral[wheel] = 0.0f;
    }
    speed_error_last[wheel] = speed_error[wheel];
}

static float OutputWithDeadzone(float output)
{
    if (output > 0.0f) output += SPEED_PWM_DEADZONE;
    else if (output < 0.0f) output -= SPEED_PWM_DEADZONE;
    return SpeedLimit(output, -(float)motor_max_default, (float)motor_max_default);
}

static uint16_t OutputToCompare(float output)
{
    float pwm = SpeedAbs(output);
    if (pwm > 99.0f) pwm = 99.0f;
    return (uint16_t)(99U - (uint16_t)pwm);
}

static void StopHardware(void)
{
    AIN1_OUT(0); AIN2_OUT(0); BIN1_OUT(0); BIN2_OUT(0);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
}

void VehicleSpeed_Init(void)
{
    VehicleSpeed_Stop();
}

void VehicleSpeed_SetTarget(float left_cmps, float right_cmps)
{
    v_target_l = left_cmps;
    v_target_r = right_cmps;
    Flag.Start_Car = 1U;
    Flag.Stop_Car = 0U;
}

void VehicleSpeed_Stop(void)
{
    uint8_t i;
    v_target_l = 0.0f;
    v_target_r = 0.0f;
    speed_setup = 0.0f;
    Flag.Start_Car = 0U;
    Flag.Stop_Car = 1U;
    for (i = 0U; i < WHEEL_NUM; ++i) {
        speed_error[i] = speed_error_last[i] = 0.0f;
        speed_integral[i] = speed_output[i] = add_limit[i] = 0.0f;
    }
    left_pwm = right_pwm = 0.0f;
    s_feedback_fault = false;
    StopHardware();
}

static void VehicleSpeedControl(void)
{
    s_feedback_fault = false;
    SpeedControlOne(WHEEL_LR, v_target_l * MOTOR_SPEED_SCALE,
                    speed_kp_l, speed_ki_l);
    SpeedControlOne(WHEEL_RR, v_target_r * MOTOR_SPEED_SCALE,
                    speed_kp_r, speed_ki_r);
}

bool VehicleSpeed_FeedbackFault(void)
{
    return s_feedback_fault;
}

static void VehicleMotorOutput(void)
{
    float lr_pwm, rr_pwm;
    if (Flag.Start_Car != 1U) {
        StopHardware();
        return;
    }
    lr_pwm = OutputWithDeadzone(speed_output[WHEEL_LR]) * MOTOR_LEFT_OUTPUT_SCALE;
    rr_pwm = OutputWithDeadzone(speed_output[WHEEL_RR]) * MOTOR_RIGHT_OUTPUT_SCALE;
    left_pwm = lr_pwm;
    right_pwm = rr_pwm;
    if (left_pwm >= 0.0f) { BIN1_OUT(1); BIN2_OUT(0); }
    else { BIN1_OUT(0); BIN2_OUT(1); }
    if (right_pwm >= 0.0f) { AIN1_OUT(1); AIN2_OUT(0); }
    else { AIN1_OUT(0); AIN2_OUT(1); }
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, OutputToCompare(lr_pwm),
                                     DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, OutputToCompare(rr_pwm),
                                     DL_TIMER_CC_1_INDEX);
}

void VehicleSpeed_Tick10ms(void)
{
    get_wheel_speed();
    VehicleSpeedControl();
    VehicleMotorOutput();
}
