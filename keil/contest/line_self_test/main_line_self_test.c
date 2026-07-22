#include "ti_msp_dl_config.h"
#include "drv_oled.h"
#include "hal_delay.h"
#include "hal_encode.h"
#include "hal_gray.h"
#include "hal_key.h"
#include "hal_timer.h"
#include "line_self_test.h"
#include <ti/driverlib/dl_timerg.h>

static uint8_t key_pressed(GPIO_Regs *port, uint32_t pin)
{
    static uint8_t lock_k3, lock_k4;
    uint8_t *lock = (pin == K3_PIN) ? &lock_k3 : &lock_k4;
    uint8_t down = (DL_GPIO_readPins(port, pin) == 0U);
    if (down && !*lock) { *lock = 1U; return 1U; }
    if (!down) *lock = 0U;
    return 0U;
}

static void show_status(void)
{
    static LineSelfTestState old_state = (LineSelfTestState)255;
    static LineSelfTestFault old_fault = (LineSelfTestFault)255;
    LineSelfTestState state = LineSelfTest_GetState();
    LineSelfTestFault fault = LineSelfTest_GetFault();
    if (state == old_state && fault == old_fault) return;
    old_state = state; old_fault = fault;
    LCD_clear_L(0, 1);
    display_6_8_string(0, 1, LineSelfTest_IsRunning() ? "RUNNING" : "MOTOR SAFE OFF");
    display_6_8_string(0, 2, "STATE:");
    display_6_8_number(48, 2, (unsigned int)state);
    display_6_8_string(0, 3, "FAULT:");
    display_6_8_number(48, 3, (unsigned int)fault);
    display_6_8_string(0, 5, "K4 START  K3 STOP");
}

static void start_countdown(void)
{
    int n;
    LineSelfTest_Stop();
    for (n = 3; n >= 1; --n) {
        LCD_clear_L(0, 1);
        display_6_8_string(0, 2, "START IN");
        display_6_8_number(60, 2, (unsigned int)n);
        hal_delay_ms(1000);
    }
    LineSelfTest_Start();
}

int main(void)
{
    SYSCFG_DL_init();
    hal_delay_ms(150);
    oled_init();
    hal_Encoder_Init();
    DL_TimerG_startCounter(PWM_1_INST);
    LineSelfTest_Init();
    display_6_8_string(0, 0, "LINE SELF TEST");
    TIMG0_Init();
    TIMG6_Init();

    for (;;) {
        if (key_pressed(K3_PORT, K3_PIN)) LineSelfTest_Stop();
        if (key_pressed(K4_PORT, K4_PIN) && !LineSelfTest_IsRunning()) start_countdown();
        show_status();
        hal_delay_ms(10);
    }
}

void TIMG6_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(TIMER_1_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    gray_12data_read();
}

void TIMG0_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(TIMER_0_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    LineSelfTest_Tick10ms();
}
