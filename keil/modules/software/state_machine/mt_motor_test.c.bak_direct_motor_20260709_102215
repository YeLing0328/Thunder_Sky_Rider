#include "mt_motor_test.h"

#include "drv_oled.h"
#include "hal_encode.h"
#include "hal_key.h"
#include "hal_tb6612.h"
#include "hal_vofa.h"
#include "mt_flag.h"
#include "mt_test.h"
#include "ti/driverlib/dl_gpio.h"
#include "ti_msp_dl_config.h"
#include <ti/driverlib/dl_timera.h>
#include <ti/driverlib/dl_timerg.h>

#define MOTOR_TEST_PWM_C                50U
#define MOTOR_TEST_PWM_D                50U

#define MODE1_TARGET_SPEED_CMPS         30.0f
#define MODE1_SPEED_KP                  0.30f
#define MODE1_SPEED_KI                  0.06f
#define MODE1_OUTPUT_STEP_MIN           0.10f
#define MODE1_OUTPUT_STEP_MAX           3.0f
#define MODE1_OUTPUT_MAX                ((float) motor_max_default)
#define MODE1_SOFT_DELAY_SHORT          30000U
#define MODE1_SOFT_DELAY_LONG           30000U
#define MODE1_SCREEN_REFRESH_TICKS      10U
#define MODE1_ENCODER_LOST_SPEED        2.0f
#define MODE1_ENCODER_LOST_OUTPUT       35.0f
#define MODE1_ENCODER_LOST_TICKS        10U
#define MODE1_FEEDBACK_LPF_ALPHA        0.30f   /* ���ٷ���һ�׵�ͨ: ԽСԽƽ��(�ͺ�Խ��), 1.0=�ر��˲� */

enum {
    MODE1_LF = 0,
    MODE1_RF,
    MODE1_LR,
    MODE1_RR,
    MODE1_WHEEL_NUM
};

extern volatile int32_t enc_cnt[4];

static volatile uint8_t mode1_pid_active = 0;
static volatile uint8_t motor_test_open_loop_active = 0;
static volatile uint16_t mode1_pid_ticks = 0;
static float mode1_target_speed_cmps = MODE1_TARGET_SPEED_CMPS;
static float mode1_right_trim_cmps = 0.0f;
static float mode1_feedback[MODE1_WHEEL_NUM];
static float mode1_error[MODE1_WHEEL_NUM];
static float mode1_last_error[MODE1_WHEEL_NUM];
static float mode1_output[MODE1_WHEEL_NUM];
static uint8_t mode1_encoder_lost[MODE1_WHEEL_NUM];
static uint16_t mode1_encoder_lost_cnt[MODE1_WHEEL_NUM];
static float mode1_kp[MODE1_WHEEL_NUM] = {
    MODE1_SPEED_KP, MODE1_SPEED_KP, MODE1_SPEED_KP, MODE1_SPEED_KP
};
static float mode1_ki[MODE1_WHEEL_NUM] = {
    MODE1_SPEED_KI, MODE1_SPEED_KI, MODE1_SPEED_KI, MODE1_SPEED_KI
};

static float Mode1_AbsFloat(float value)
{
    return (value >= 0.0f) ? value : -value;
}

static float Mode1_LimitFloat(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static void Mode1_WriteIntField(uint8_t x, uint8_t y, int value, uint8_t width)
{
    char text[8];
    uint8_t pos;
    uint8_t negative = 0;

    if (width >= sizeof(text)) {
        width = sizeof(text) - 1;
    }

    for (pos = 0; pos < width; pos++) {
        text[pos] = ' ';
    }
    text[width] = '\0';

    if (value < 0) {
        negative = 1;
        value = -value;
    }
    if (value > 999) {
        value = 999;
    }

    pos = width;
    do {
        if (pos == 0) {
            break;
        }
        pos--;
        text[pos] = (char) ('0' + (value % 10));
        value /= 10;
    } while (value > 0);

    if (negative && pos > 0) {
        text[pos - 1] = '-';
    }

    display_6_8_string(x, y, text);
}

static void Mode1_SoftDelay(uint32_t ticks)
{
    volatile uint32_t i;

    for (i = 0; i < ticks; i++) {
    }
}

static void Mode1_ClearScreen(void)
{
    uint8_t line;

    for (line = 0; line < 8; line++) {
        LCD_clear_L(0, line);
    }
}

static uint8_t Mode1_Key1Pressed(void)
{
    return ((DL_GPIO_readPins(K1_PORT, K1_PIN) & K1_PIN) == 0U);
}

static uint8_t Mode1_Key2Pressed(void)
{
    return ((DL_GPIO_readPins(K2_PORT, K2_PIN) & K2_PIN) == 0U);
}

static uint8_t Mode1_Key3Pressed(void)
{
    return ((DL_GPIO_readPins(K3_PORT, K3_PIN) & K3_PIN) == 0U);
}

static uint8_t Mode1_Key4Pressed(void)
{
    return ((DL_GPIO_readPins(K4_PORT, K4_PIN) & K4_PIN) == 0U);
}


static uint8_t Mode1_AnyKeyPressed(void)
{
    return (Mode1_Key1Pressed() || Mode1_Key2Pressed() || Mode1_Key3Pressed() ||
            Mode1_Key4Pressed());
}

static void Mode1_WaitAllKeysReleased(void)
{
    while (Mode1_AnyKeyPressed()) {
        Mode1_SoftDelay(MODE1_SOFT_DELAY_SHORT);
    }
    Mode1_SoftDelay(MODE1_SOFT_DELAY_SHORT);
}

static uint8_t Mode1_StableAnyKeyPressed(void)
{
    if (!Mode1_AnyKeyPressed()) {
        return 0;
    }
    Mode1_SoftDelay(MODE1_SOFT_DELAY_SHORT);
    return Mode1_AnyKeyPressed();
}

static uint8_t Mode1_StableKey4Pressed(void)
{
    if (!Mode1_Key4Pressed()) {
        return 0;
    }
    Mode1_SoftDelay(MODE1_SOFT_DELAY_SHORT);
    return Mode1_Key4Pressed();
}

static void Mode1_ResetController(void)
{
    uint8_t i;

    mode1_right_trim_cmps = 0.0f;

    for (i = 0; i < MODE1_WHEEL_NUM; i++) {
        mode1_feedback[i] = 0.0f;
        mode1_error[i] = 0.0f;
        mode1_last_error[i] = 0.0f;
        mode1_output[i] = 0.0f;
        mode1_encoder_lost[i] = 0;
        mode1_encoder_lost_cnt[i] = 0;
    }

    enc_cnt[0] = 0;
    enc_cnt[1] = 0;
    enc_cnt[2] = 0;
    enc_cnt[3] = 0;

    smartcar_imu.left_motor_speed_cmps = 0.0f;
    smartcar_imu.right_motor_speed_cmps = 0.0f;
    smartcar_imu.average_speed_cmps = 0.0f;
    v_target_l = mode1_target_speed_cmps;
    v_target_r = mode1_target_speed_cmps + mode1_right_trim_cmps;
    left_pwm = 0.0f;
    right_pwm = 0.0f;
}

static uint16_t Mode1_OutputToCompare(float output)
{
    uint16_t effective_pwm;

    output = Mode1_LimitFloat(output, 0.0f, MODE1_OUTPUT_MAX);
    effective_pwm = (uint16_t) output;
    if (effective_pwm > 99U) {
        effective_pwm = 99U;
    }

    return (uint16_t) (99U - effective_pwm);
}

static void Mode1_SetForwardDirection(void)
{
    BIN1_OUT(1);
    BIN2_OUT(0);
    AIN1_OUT(1);
    AIN2_OUT(0);
}

static void Mode1_ApplyPwm(void)
{
    Mode1_SetForwardDirection();

    /* 2WD + caster: only LR/RR driven; LF/RF removed */
    DL_TimerG_setCaptureCompareValue(
        PWM_1_INST, Mode1_OutputToCompare(mode1_output[MODE1_LR]), DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(
        PWM_1_INST, Mode1_OutputToCompare(mode1_output[MODE1_RR]), DL_TIMER_CC_1_INDEX);
}

static void Mode1_StopMotors(void)
{
    mode1_pid_active = 0;
    Flag.Start_Car = 0;
    v_target_l = 0.0f;
    v_target_r = 0.0f;
    left_pwm = 0.0f;
    right_pwm = 0.0f;

    AIN1_OUT(0);
    AIN2_OUT(0);
    BIN1_OUT(0);
    BIN2_OUT(0);

    /* 2WD + caster: only LR/RR exist; stop only rear channels */
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
}

static float Mode1_Median3(float a, float b, float c)
{
    float t;
    if (a > b) { t = a; a = b; b = t; }
    if (b > c) { t = b; b = c; c = t; }
    if (a > b) { t = a; a = b; b = t; }
    return b;
}

static void Mode1_ReadWheelSpeed(void)
{
    int32_t rf_cnt = enc_cnt[0];
    int32_t lf_cnt = enc_cnt[1];
    int32_t lr_cnt = enc_cnt[2];
    int32_t rr_cnt = enc_cnt[3];
    float speed_scale = (2.0f * pi * wheel_radius_cm) /
                        (pulse_num_per_circle * left_motor_period_ms * 0.001f);

    enc_cnt[0] = 0;
    enc_cnt[1] = 0;
    enc_cnt[2] = 0;
    enc_cnt[3] = 0;

    {
        /* ÿ���ٶȱ궨ϵ�� = ʵ��(��ʵ�ٶ�/Ŀ���ٶ�)��ֵ,�ѱջ�����"��ʵ�ٶ�=Ŀ��"��
         * 0.50=�ɾ���(ԭ���ٶ���Լ2����ʵ); RF=0.64 �ǲ�����������(����)��
         * ���� RF �ź��޺ò��ٶ�����, RF ҲӦ�Ļ� 0.50����ʵ���΢��?
         *   ��ϵ�� = ��ϵ�� �� (��ʵ�ٶ� / Ŀ���ٶ�) */
        static const float cal[MODE1_WHEEL_NUM] = { 0.50f, 0.64f, 0.50f, 0.50f };
        static float med_hist[MODE1_WHEEL_NUM][3];  /* ÿ�����?��ԭʼ����,����ֵ */
        static uint8_t med_idx = 0;
        float raw[MODE1_WHEEL_NUM];
        float clean;
        uint8_t i;
        raw[MODE1_LF] =  (float) lf_cnt * speed_scale * cal[MODE1_LF];
        raw[MODE1_RF] = -(float) rf_cnt * speed_scale * cal[MODE1_RF];
        raw[MODE1_LR] = -(float) lr_cnt * speed_scale * cal[MODE1_LR];
        raw[MODE1_RR] = -(float) rr_cnt * speed_scale * cal[MODE1_RR];
        /* ��3����ֵ(�ӵ���������),��һ�׵�ͨEMA(ƽ������) */
        for (i = 0; i < MODE1_WHEEL_NUM; i++) {
            med_hist[i][med_idx] = raw[i];
            clean = Mode1_Median3(med_hist[i][0], med_hist[i][1], med_hist[i][2]);
            mode1_feedback[i] += MODE1_FEEDBACK_LPF_ALPHA * (clean - mode1_feedback[i]);
        }
        med_idx++;
        if (med_idx >= 3) {
            med_idx = 0;
        }
    }

    /* 2WD + caster: left=LR, right=RR (front feedback unused) */
    smartcar_imu.left_motor_speed_cmps = mode1_feedback[MODE1_LR];
    smartcar_imu.right_motor_speed_cmps = mode1_feedback[MODE1_RR];
    smartcar_imu.average_speed_cmps =
        0.5f * (smartcar_imu.left_motor_speed_cmps + smartcar_imu.right_motor_speed_cmps);
}

static void Mode1_RunWheelPid(uint8_t wheel, float target)
{
    float delta_output;

    mode1_error[wheel] = target - mode1_feedback[wheel];
    mode1_error[wheel] = Mode1_LimitFloat(mode1_error[wheel], -speed_err_max, speed_err_max);

    delta_output = mode1_ki[wheel] * mode1_error[wheel] +
                   mode1_kp[wheel] * (mode1_error[wheel] - mode1_last_error[wheel]);

    delta_output = Mode1_LimitFloat(delta_output, -MODE1_OUTPUT_STEP_MAX, MODE1_OUTPUT_STEP_MAX);

    if (Mode1_AbsFloat(delta_output) > MODE1_OUTPUT_STEP_MIN) {
        mode1_output[wheel] += delta_output;
    }

    mode1_output[wheel] = Mode1_LimitFloat(mode1_output[wheel], 0.0f, MODE1_OUTPUT_MAX);
    mode1_last_error[wheel] = mode1_error[wheel];
}

static void Mode1_UpdateEncoderLost(uint8_t wheel)
{
    if ((Mode1_AbsFloat(mode1_feedback[wheel]) < MODE1_ENCODER_LOST_SPEED) &&
        (mode1_output[wheel] > MODE1_ENCODER_LOST_OUTPUT)) {
        if (mode1_encoder_lost_cnt[wheel] < MODE1_ENCODER_LOST_TICKS) {
            mode1_encoder_lost_cnt[wheel]++;
        }
    } else {
        mode1_encoder_lost_cnt[wheel] = 0;
        mode1_encoder_lost[wheel] = 0;
    }

    if (mode1_encoder_lost_cnt[wheel] >= MODE1_ENCODER_LOST_TICKS) {
        mode1_encoder_lost[wheel] = 1;
    }
}

static void Mode1_ApplyEncoderFallback(void)
{
    uint8_t i;

    /* 2WD + caster: only rear wheels exist; no front<->rear redundancy.
       Refresh lost flags (for display) only; never copy outputs. */
    for (i = 0; i < MODE1_WHEEL_NUM; i++) {
        Mode1_UpdateEncoderLost(i);
    }
}

static void Mode1_ShowWaitScreen(void)
{
    Mode1_ClearScreen();
    display_6_8_string(45, 1, "Mode1");
    display_6_8_string(10, 3, "Press KEY Start");
    display_6_8_string(10, 4, "Release After Run");
    display_6_8_string(0, 5, "Tar:");
    display_6_8_number(30, 5, (int) mode1_target_speed_cmps);
    display_6_8_string(70, 5, "cm/s");
}

static void Mode1_ShowRunScreen(uint8_t full_refresh)
{
    if (full_refresh) {
        Mode1_ClearScreen();
        display_6_8_string(0, 0, "Mode1 RUN");
        display_6_8_string(0, 1, "Tar:");
        display_6_8_string(65, 1, "Trim:");
        display_6_8_string(0, 2, "LF");
        display_6_8_string(36, 2, "P");
        display_6_8_string(66, 2, "RF");
        display_6_8_string(102, 2, "P");
        display_6_8_string(0, 3, "LR");
        display_6_8_string(36, 3, "P");
        display_6_8_string(66, 3, "RR");
        display_6_8_string(102, 3, "P");
        display_6_8_string(0, 4, "Lavg:");
        display_6_8_string(65, 4, "Ravg:");
        display_6_8_string(0, 6, "K1/K2 Speed");
        display_6_8_string(0, 7, "K3 Trim K4 Stop ");
    }

    Mode1_WriteIntField(25, 1, (int) mode1_target_speed_cmps, 4);
    Mode1_WriteIntField(100, 1, (int) mode1_right_trim_cmps, 4);

    Mode1_WriteIntField(12, 2, (int) mode1_feedback[MODE1_LF], 4);
    Mode1_WriteIntField(42, 2, (int) mode1_output[MODE1_LF], 4);
    Mode1_WriteIntField(78, 2, (int) mode1_feedback[MODE1_RF], 4);
    Mode1_WriteIntField(108, 2, (int) mode1_output[MODE1_RF], 3);

    Mode1_WriteIntField(12, 3, (int) mode1_feedback[MODE1_LR], 4);
    Mode1_WriteIntField(42, 3, (int) mode1_output[MODE1_LR], 4);
    Mode1_WriteIntField(78, 3, (int) mode1_feedback[MODE1_RR], 4);
    Mode1_WriteIntField(108, 3, (int) mode1_output[MODE1_RR], 3);

    Mode1_WriteIntField(30, 4, (int) smartcar_imu.left_motor_speed_cmps, 4);
    Mode1_WriteIntField(95, 4, (int) smartcar_imu.right_motor_speed_cmps, 4);

    display_6_8_string(0, 5, mode1_encoder_lost[MODE1_LF] ? "ELF" : "   ");
    display_6_8_string(30, 5, mode1_encoder_lost[MODE1_RF] ? "ERF" : "   ");
    display_6_8_string(60, 5, mode1_encoder_lost[MODE1_LR] ? "ELR" : "   ");
    display_6_8_string(90, 5, mode1_encoder_lost[MODE1_RR] ? "ERR" : "   ");
}

void Motor_Test(void)
{
    motor_test_open_loop_active = 1;
    Motor_Foreward_Left(MOTOR_TEST_PWM_C);
    Motor_Foreward_Right(MOTOR_TEST_PWM_D);
}

void Motor_Test_Loop(void)
{
    motor_test_open_loop_active = 1;
    while (1) {
        Motor_Test();
    }
}

uint8_t Motor_Test_OpenLoop_IsActive(void)
{
    return motor_test_open_loop_active;
}

uint8_t Mode1_PID_Test_IsActive(void)
{
    return mode1_pid_active;
}

void Mode1_PID_Test_10ms(void)
{
    float left_target;
    float right_target;

    if (!mode1_pid_active) {
        return;
    }

    mode1_pid_ticks++;

    left_target = Mode1_LimitFloat(mode1_target_speed_cmps, 0.0f, speed_expect_default);
    right_target = Mode1_LimitFloat(mode1_target_speed_cmps + mode1_right_trim_cmps,
                                    0.0f, speed_expect_default);

    v_target_l = left_target;
    v_target_r = right_target;
    speed_setup = mode1_target_speed_cmps;

    Mode1_ReadWheelSpeed();
    /* 2WD + caster: only rear wheels driven */
    Mode1_RunWheelPid(MODE1_LR, left_target);
    Mode1_RunWheelPid(MODE1_RR, right_target);
    Mode1_ApplyEncoderFallback();

    left_pwm = mode1_output[MODE1_LR];
    right_pwm = mode1_output[MODE1_RR];

    Mode1_ApplyPwm();
}

void Mode1_PID_Test_Loop(void)
{
    uint16_t last_screen_ticks = 0;
    uint16_t vofa_last_tick = 0;
    uint8_t param_changed = 0;

    Mode1_StopMotors();
    Mode1_ResetController();
    Mode1_ShowWaitScreen();

    while (1) {
        if (!mode1_pid_active) {
            if (Mode1_StableAnyKeyPressed()) {
                Mode1_ResetController();
                Flag.Start_Car = 1;
                mode1_pid_active = 1;
                mode1_pid_ticks = 0;
                last_screen_ticks = 0;
                Mode1_ShowRunScreen(1);
                Mode1_WaitAllKeysReleased();
            } else {
                Mode1_SoftDelay(MODE1_SOFT_DELAY_LONG);
            }
            continue;
        }

        if (Mode1_StableKey4Pressed()) {
            Mode1_WaitAllKeysReleased();
            Mode1_StopMotors();
            Mode1_ResetController();
            Mode1_ShowWaitScreen();
            continue;
        }

        param_changed = 0;

        if (Mode1_Key1Pressed()) {
            mode1_target_speed_cmps = Mode1_LimitFloat(
                mode1_target_speed_cmps + 5.0f, 0.0f, speed_expect_default);
            Mode1_WaitAllKeysReleased();
            param_changed = 1;
        } else if (Mode1_Key2Pressed()) {
            mode1_target_speed_cmps = Mode1_LimitFloat(
                mode1_target_speed_cmps - 5.0f, 0.0f, speed_expect_default);
            Mode1_WaitAllKeysReleased();
            param_changed = 1;
        } else if (Mode1_Key3Pressed()) {
            mode1_right_trim_cmps = Mode1_LimitFloat(mode1_right_trim_cmps - 1.0f, -20.0f, 20.0f);
            Mode1_WaitAllKeysReleased();
            param_changed = 1;
        } else if (Mode1_Key4Pressed()) {
            mode1_right_trim_cmps = Mode1_LimitFloat(mode1_right_trim_cmps + 1.0f, -20.0f, 20.0f);
            Mode1_WaitAllKeysReleased();
            param_changed = 1;
        }

        if (param_changed ||
            ((uint16_t) (mode1_pid_ticks - last_screen_ticks) >= MODE1_SCREEN_REFRESH_TICKS)) {
            last_screen_ticks = mode1_pid_ticks;
            Mode1_ShowRunScreen(0);
        }

        /* VOFA+ JustFloat 9ͨ��: I0=Ŀ�� I1-4=�ٶ�(LF/RF/LR/RR) I5-8=���P(LF/RF/LR/RR) */
        if (vofa_last_tick != mode1_pid_ticks) {
            vofa_last_tick = mode1_pid_ticks;
            vofa_add_data(mode1_target_speed_cmps);
            vofa_add_data(mode1_feedback[MODE1_LF]);
            vofa_add_data(mode1_feedback[MODE1_RF]);
            vofa_add_data(mode1_feedback[MODE1_LR]);
            vofa_add_data(mode1_feedback[MODE1_RR]);
            vofa_add_data(mode1_output[MODE1_LF]);
            vofa_add_data(mode1_output[MODE1_RF]);
            vofa_add_data(mode1_output[MODE1_LR]);
            vofa_add_data(mode1_output[MODE1_RR]);
            vofa_send();
        }
        Mode1_SoftDelay(MODE1_SOFT_DELAY_LONG);
    }
}
