#include "ti_msp_dl_config.h"
#include "drv_oled.h"
#include "hal_delay.h"
#include "hal_encode.h"
#include "hal_key.h"
#include "hal_timer.h"
#include "vision_gimbal_self_test.h"
#include "vision_protocol.h"
#include "gimbal_servo.h"
#include <ti/driverlib/dl_timerg.h>

static uint8_t key_edge(GPIO_Regs *port, uint32_t pin, uint8_t *lock)
{
    uint8_t down = (DL_GPIO_readPins(port, pin) == 0U);
    if (down && !*lock) { *lock = 1U; return 1U; }
    if (!down) *lock = 0U;
    return 0U;
}

static void display_status(void)
{
    VisionTarget t = VisionProtocol_GetTarget();
    LCD_clear_L(0, 0);
    display_6_8_string(0, 0, "VISION GIMBAL TEST");
    display_6_8_string(0, 1, "STATE:");
    display_6_8_number(48, 1, (unsigned int)VisionGimbal_GetState());
    display_6_8_string(0, 2, "TARGET:");
    display_6_8_number(54, 2, (unsigned int)t.valid);
    display_6_8_string(0, 3, "X/Y:");
    display_6_8_number(36, 3, (unsigned int)(t.x < 0 ? 0 : t.x));
    display_6_8_number(78, 3, (unsigned int)(t.y < 0 ? 0 : t.y));
    display_6_8_string(0, 4, "GOOD/BAD:");
    display_6_8_number(60, 4, (unsigned int)VisionProtocol_GetGoodFrames());
    display_6_8_number(102, 4, (unsigned int)VisionProtocol_GetBadFrames());
    display_6_8_string(0, 6, "K4 START K3 STOP");
}

int main(void)
{
    static uint8_t k3_lock, k4_lock;
    uint8_t display_div = 0U;
    SYSCFG_DL_init();
    /* Root SysConfig keeps UART2 at 9600 for the 2022 JDY-31 target.
       This independent target switches only its runtime instance to 115200. */
    DL_UART_disable(VOFA_UART_INST);
    DL_UART_setOversampling(VOFA_UART_INST, DL_UART_OVERSAMPLING_RATE_16X);
    DL_UART_setBaudRateDivisor(VOFA_UART_INST, 2U, 11U);
    DL_UART_enable(VOFA_UART_INST);
    NVIC_ClearPendingIRQ(VOFA_UART_INST_INT_IRQN);
    NVIC_EnableIRQ(VOFA_UART_INST_INT_IRQN);
    hal_delay_ms(100U);
    oled_init();
    hal_Encoder_Init();
    DL_TimerG_startCounter(PWM_1_INST);
    VisionGimbal_Init();
    TIMG0_Init();
    for (;;) {
        if (key_edge(K3_PORT, K3_PIN, &k3_lock)) VisionGimbal_Stop();
        if (key_edge(K4_PORT, K4_PIN, &k4_lock) && !VisionGimbal_IsRunning()) VisionGimbal_Start();
        if (++display_div >= 10U) { display_div = 0U; display_status(); }
        hal_delay_ms(10U);
    }
}

void UART2_IRQHandler(void)
{
    switch (DL_UART_getPendingInterrupt(VOFA_UART_INST)) {
    case DL_UART_IIDX_RX:
        while (!DL_UART_isRXFIFOEmpty(VOFA_UART_INST))
            VisionProtocol_RxByte((uint8_t)DL_UART_receiveData(VOFA_UART_INST));
        break;
    default: break;
    }
}

void TIMG0_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(TIMER_0_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    VisionGimbal_Tick10ms();
}
