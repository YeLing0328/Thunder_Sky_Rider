#include "ti_msp_dl_config.h"

#include "contest_2022.h"
#include "contest_2022_config.h"
#include "contest_2022_menu.h"
#include "contest_2022_mspm0.h"
#include "drv_oled.h"
#include "hal_delay.h"
#include "hal_encode.h"
#include "hal_timer.h"
#include "imu_filter.h"
#include "mt_flag.h"
#include "mt_test.h"
#include "move_filter.h"
#include "vehicle_speed_control.h"
#include "OS_System.h"
#include "cpu.h"
#include "zf_device_imu660ra.h"

#ifndef C22_CAR_ROLE
#error "Select Car-2022-Leader or Car-2022-Follower target"
#endif

#ifndef C22_DEFAULT_MISSION
#define C22_DEFAULT_MISSION 1
#endif

Contest2022 g_contest2022;
Contest2022Menu g_contest2022_menu;

static void Contest2022Task(void)
{
    Contest2022_Mspm0Tick10ms();
    Contest2022_JDY31Process();
    Contest2022Menu_Tick10ms(&g_contest2022_menu);
    if (Contest2022Menu_IsRunning(&g_contest2022_menu))
    {
        Contest2022_Tick(&g_contest2022);
    }
}

int main(void)
{
    Contest2022Platform platform;

    SYSCFG_DL_init();
    hal_CPUInit();
    hal_delay_ms(200U);
    (void)imu660ra_init();

    OS_TaskInit();
    oled_init();
    IIR_imu();
    gyroOffsetInit();
    ctrl_params_init();
    VehicleSpeed_Init();
    hal_Encoder_Init();
    Flag_Init();

    DL_TimerA_setCaptureCompareValue(PWM_0_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerA_setCaptureCompareValue(PWM_0_INST, 99U, DL_TIMER_CC_1_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
    DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
    DL_TimerG_startCounter(PWM_1_INST);

    TIMG0_Init();
    TIMG6_Init();
    move_filter_init(&left_speed_cmps);
    move_filter_init(&right_speed_cmps);

    platform = Contest2022_Mspm0Platform();
    Contest2022_Init(&g_contest2022, (Contest2022Role)C22_CAR_ROLE, &platform);
    Contest2022_Mspm0Bind(&g_contest2022);

    Contest2022Menu_Init(&g_contest2022_menu, &g_contest2022,
                         (Contest2022Mission)C22_DEFAULT_MISSION,
                         C22_TOF_AVAILABLE != 0U);

    OS_CreatTask(OS_TASK1, Contest2022Task, 1U, OS_RUN);
    TIMG7_Init();
    OS_Start();
    return 0;
}
