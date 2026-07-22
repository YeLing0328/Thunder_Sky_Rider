/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G350X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G350X

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__) || defined(__clang__) || defined(__ARMCC_VERSION)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#else
#define SYSCONFIG_WEAK
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)



#define CPUCLK_FREQ                                                     80000000



/* Defines for PWM_0 */
#define PWM_0_INST                                                         TIMA0
#define PWM_0_INST_IRQHandler                                   TIMA0_IRQHandler
#define PWM_0_INST_INT_IRQN                                     (TIMA0_INT_IRQn)
#define PWM_0_INST_CLK_FREQ                                               125000
/* GPIO defines for channel 0 */
#define GPIO_PWM_0_C0_PORT                                                 GPIOB
#define GPIO_PWM_0_C0_PIN                                         DL_GPIO_PIN_14
#define GPIO_PWM_0_C0_IOMUX                                      (IOMUX_PINCM31)
#define GPIO_PWM_0_C0_IOMUX_FUNC                     IOMUX_PINCM31_PF_TIMA0_CCP0
#define GPIO_PWM_0_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_PWM_0_C1_PORT                                                 GPIOA
#define GPIO_PWM_0_C1_PIN                                          DL_GPIO_PIN_7
#define GPIO_PWM_0_C1_IOMUX                                      (IOMUX_PINCM14)
#define GPIO_PWM_0_C1_IOMUX_FUNC                     IOMUX_PINCM14_PF_TIMA0_CCP1
#define GPIO_PWM_0_C1_IDX                                    DL_TIMER_CC_1_INDEX
/* PWM_0 CH2(PA3,LR) / CH3(PA4,RR) released - moved to PWM_1 (TIMG8) below */

/* Defines for PWM_1 (TIMG8): LR=CH0(PB10), RR=CH1(PB7) - moved off PA3/PA4 */
#define PWM_1_INST                                                         TIMG8
#define PWM_1_INST_CLK_FREQ                                               125000
/* GPIO defines for channel 0 (LR motor) */
#define GPIO_PWM_1_C0_PORT                                                 GPIOB
#define GPIO_PWM_1_C0_PIN                                         DL_GPIO_PIN_10
#define GPIO_PWM_1_C0_IOMUX                                      (IOMUX_PINCM27)
#define GPIO_PWM_1_C0_IOMUX_FUNC                     IOMUX_PINCM27_PF_TIMG8_CCP0
#define GPIO_PWM_1_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 (RR motor) */
#define GPIO_PWM_1_C1_PORT                                                 GPIOB
#define GPIO_PWM_1_C1_PIN                                          DL_GPIO_PIN_7
#define GPIO_PWM_1_C1_IOMUX                                      (IOMUX_PINCM24)
#define GPIO_PWM_1_C1_IOMUX_FUNC                     IOMUX_PINCM24_PF_TIMG8_CCP1
#define GPIO_PWM_1_C1_IDX                                    DL_TIMER_CC_1_INDEX



/* Defines for TIMER_0 */
#define TIMER_0_INST                                                     (TIMG0)
#define TIMER_0_INST_IRQHandler                                 TIMG0_IRQHandler
#define TIMER_0_INST_INT_IRQN                                   (TIMG0_INT_IRQn)
#define TIMER_0_INST_LOAD_VALUE                                          (1562U)
/* Defines for TIMER_1 */
#define TIMER_1_INST                                                     (TIMG6)
#define TIMER_1_INST_IRQHandler                                 TIMG6_IRQHandler
#define TIMER_1_INST_INT_IRQN                                   (TIMG6_INT_IRQn)
#define TIMER_1_INST_LOAD_VALUE                                          (1562U)
/* Defines for TIMER_2 */
#define TIMER_2_INST                                                     (TIMG7)
#define TIMER_2_INST_IRQHandler                                 TIMG7_IRQHandler
#define TIMER_2_INST_INT_IRQN                                   (TIMG7_INT_IRQn)
#define TIMER_2_INST_LOAD_VALUE                                          (3124U)



/* UART_1 (UART0 on PA10/PA11) removed: PA10/PA11 repurposed as LR encoder (ECA/ECB) */
/* UART_2 (UART3 on PB2/PB3) removed: PB2/PB3 repurposed as TB6612 DIN1/DIN2 (RR motor) */



/* SPI_0 (hardware SPI1 OLED on PA16/PA17/PB15) removed: OLED switched to software I2C on PA16(SCL)/PA17(SDA) */
/* Defines for SPI_FOR_IMU */
#define SPI_FOR_IMU_INST                                                   SPI0
#define SPI_FOR_IMU_INST_IRQHandler                             SPI0_IRQHandler
#define SPI_FOR_IMU_INST_INT_IRQN                                 SPI0_INT_IRQn
#define GPIO_SPI_FOR_IMU_PICO_PORT                                        GPIOA
#define GPIO_SPI_FOR_IMU_PICO_PIN                                 DL_GPIO_PIN_9
#define GPIO_SPI_FOR_IMU_IOMUX_PICO                             (IOMUX_PINCM20)
#define GPIO_SPI_FOR_IMU_IOMUX_PICO_FUNC             IOMUX_PINCM20_PF_SPI0_PICO
#define GPIO_SPI_FOR_IMU_POCI_PORT                                        GPIOA
#define GPIO_SPI_FOR_IMU_POCI_PIN                                DL_GPIO_PIN_13
#define GPIO_SPI_FOR_IMU_IOMUX_POCI                             (IOMUX_PINCM35)
#define GPIO_SPI_FOR_IMU_IOMUX_POCI_FUNC             IOMUX_PINCM35_PF_SPI0_POCI
/* GPIO configuration for SPI_FOR_IMU */
#define GPIO_SPI_FOR_IMU_SCLK_PORT                                        GPIOA
#define GPIO_SPI_FOR_IMU_SCLK_PIN                                DL_GPIO_PIN_12
#define GPIO_SPI_FOR_IMU_IOMUX_SCLK                             (IOMUX_PINCM34)
#define GPIO_SPI_FOR_IMU_IOMUX_SCLK_FUNC             IOMUX_PINCM34_PF_SPI0_SCLK
#define GPIO_SPI_FOR_IMU_CS0_PORT                                         GPIOA
#define GPIO_SPI_FOR_IMU_CS0_PIN                                  DL_GPIO_PIN_2
#define GPIO_SPI_FOR_IMU_IOMUX_CS0                               (IOMUX_PINCM7)
#define GPIO_SPI_FOR_IMU_IOMUX_CS0_FUNC                IOMUX_PINCM7_PF_SPI0_CS0



/* Port definition for Pin Group RGB_Blue */
#define RGB_Blue_PORT                                                    (GPIOB)

/* Defines for PIN_22: GPIOB.22 with pinCMx 50 on package pin 21 */
#define RGB_Blue_PIN_22_PIN                                     (DL_GPIO_PIN_22)
#define RGB_Blue_PIN_22_IOMUX                                    (IOMUX_PINCM50)
/* Port definition for Pin Group RGB_Red */
#define RGB_Red_PORT                                                     (GPIOB)

/* Defines for PIN_26: GPIOB.26 with pinCMx 57 on package pin 28 */
#define RGB_Red_PIN_26_PIN                                      (DL_GPIO_PIN_26)
#define RGB_Red_PIN_26_IOMUX                                     (IOMUX_PINCM57)
/* Port definition for Pin Group RGB_GREEN */
#define RGB_GREEN_PORT                                                   (GPIOB)

/* Defines for PIN_27: GPIOB.27 with pinCMx 58 on package pin 29 */
#define RGB_GREEN_PIN_27_PIN                                    (DL_GPIO_PIN_27)
#define RGB_GREEN_PIN_27_IOMUX                                   (IOMUX_PINCM58)
/* Port definition for Pin Group GPIO_Key_up */
#define GPIO_Key_up_PORT                                                 (GPIOB)

/* Defines for PIN_13: GPIOB.13 with pinCMx 30 on package pin 1 */
#define GPIO_Key_up_PIN_13_PIN                                  (DL_GPIO_PIN_13)
#define GPIO_Key_up_PIN_13_IOMUX                                 (IOMUX_PINCM30)
/* Port definition for Pin Group GPIO_Key_down */
#define GPIO_Key_down_PORT                                               (GPIOB)

/* Defines for PIN_19: GPIOB.19 with pinCMx 45 on package pin 16 */
#define GPIO_Key_down_PIN_19_PIN                                (DL_GPIO_PIN_19)
#define GPIO_Key_down_PIN_19_IOMUX                               (IOMUX_PINCM45)
/* Port definition for Pin Group GPIO_Key_left */
#define GPIO_Key_left_PORT                                               (GPIOB)

/* Defines for PIN_23: GPIOB.23 with pinCMx 51 on package pin 22 */
#define GPIO_Key_left_PIN_23_PIN                                (DL_GPIO_PIN_23)
#define GPIO_Key_left_PIN_23_IOMUX                               (IOMUX_PINCM51)
/* Port definition for Pin Group GPIO_Key_right */
#define GPIO_Key_right_PORT                                              (GPIOB)

/* Defines for PIN_18: GPIOB.18 with pinCMx 44 on package pin 15 */
#define GPIO_Key_right_PIN_18_PIN                               (DL_GPIO_PIN_18)
#define GPIO_Key_right_PIN_18_IOMUX                              (IOMUX_PINCM44)
/* Port definition for Pin Group GPIO_Key_medium */
#define GPIO_Key_medium_PORT                                             (GPIOB)

/* Defines for PIN_24: GPIOB.24 with pinCMx 52 on package pin 23 */
#define GPIO_Key_medium_PIN_24_PIN                              (DL_GPIO_PIN_24)
#define GPIO_Key_medium_PIN_24_IOMUX                             (IOMUX_PINCM52)
/* Port definition for Pin Group GPIO_Beep */
#define GPIO_Beep_PORT                                                   (GPIOA)

/* Defines for BPIN_27: GPIOA.27 with pinCMx 60 on package pin 31 */
#define GPIO_Beep_BPIN_27_PIN                                   (DL_GPIO_PIN_27)
#define GPIO_Beep_BPIN_27_IOMUX                                  (IOMUX_PINCM60)
/* Port definition for Pin Group SPI_FOR_IMU_CS */
#define SPI_FOR_IMU_CS_PORT                                              (GPIOA)

/* Defines for PIN_8: GPIOA.8 with pinCMx 19 on package pin 54 */
#define SPI_FOR_IMU_CS_PIN_8_PIN                                 (DL_GPIO_PIN_8)
#define SPI_FOR_IMU_CS_PIN_8_IOMUX                               (IOMUX_PINCM19)
/* Port definition for Pin Group OLED_I2C (software I2C) */
#define OLED_I2C_PORT                                                    (GPIOA)

/* Defines for SCL: GPIOA.16 with pinCMx 38 on package pin 9 */
#define OLED_I2C_SCL_PIN                                        (DL_GPIO_PIN_16)
#define OLED_I2C_SCL_IOMUX                                      (IOMUX_PINCM38)
/* Defines for SDA: GPIOA.17 with pinCMx 39 on package pin 10 */
#define OLED_I2C_SDA_PIN                                        (DL_GPIO_PIN_17)
#define OLED_I2C_SDA_IOMUX                                      (IOMUX_PINCM39)
/* Port definition for Pin Group GPIO_EXIT */
#define GPIO_EXIT_PORT                                                   (GPIOA)

/* RF encoder PA29/PA30 released - moved to GPIO_EXITB PB8/PB9 */
// pins affected by this interrupt request:["PIN_5","PIN_6","PIN_10","PIN_11"]
#define GPIO_EXIT_INT_IRQN                                      (GPIOA_INT_IRQn)
#define GPIO_EXIT_INT_IIDX                      (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
/* PIN_5 remapped: PA5(dead) -> GPIOA.29 (pinCMx 4) : LF encoder A */
#define GPIO_EXIT_PIN_5_IIDX                                 (DL_GPIO_IIDX_DIO29)
#define GPIO_EXIT_PIN_5_PIN                                      (DL_GPIO_PIN_5)
#define GPIO_EXIT_PIN_5_IOMUX                                    (IOMUX_PINCM4)
/* PIN_6 remapped: PA6(dead) -> GPIOA.30 (pinCMx 5) : LF encoder B */
#define GPIO_EXIT_PIN_6_IIDX                                 (DL_GPIO_IIDX_DIO30)
#define GPIO_EXIT_PIN_6_PIN                                      (DL_GPIO_PIN_6)
#define GPIO_EXIT_PIN_6_IOMUX                                    (IOMUX_PINCM5)
/* Defines for PIN_10: GPIOA.10 with pinCMx 21 (ECA - LR encoder A) */
#define GPIO_EXIT_PIN_10_IIDX                               (DL_GPIO_IIDX_DIO10)
#define GPIO_EXIT_PIN_10_PIN                                    (DL_GPIO_PIN_10)
#define GPIO_EXIT_PIN_10_IOMUX                                   (IOMUX_PINCM21)
/* Defines for PIN_11: GPIOA.11 with pinCMx 22 (ECB - LR encoder B) */
#define GPIO_EXIT_PIN_11_IIDX                               (DL_GPIO_IIDX_DIO11)
#define GPIO_EXIT_PIN_11_PIN                                    (DL_GPIO_PIN_11)
#define GPIO_EXIT_PIN_11_IOMUX                                   (IOMUX_PINCM22)
/* Port definition for Pin Group GPIO_EXITB (RR encoder + RF encoder on GPIOB) */
#define GPIO_EXITB_PORT                                                  (GPIOB)
/* pins affected by this interrupt request:["PIN_11","PIN_12","PIN_8","PIN_9"] */
#define GPIO_EXITB_INT_IRQN                                     (GPIOB_INT_IRQn)
#define GPIO_EXITB_INT_IIDX                     (DL_INTERRUPT_GROUP1_IIDX_GPIOB)
/* Defines for PIN_8: GPIOB.8 with pinCMx 25 (RF encoder A - moved off PA29) */
#define GPIO_EXITB_PIN_8_IIDX                                (DL_GPIO_IIDX_DIO8)
#define GPIO_EXITB_PIN_8_PIN                                     (DL_GPIO_PIN_8)
#define GPIO_EXITB_PIN_8_IOMUX                                   (IOMUX_PINCM25)
/* Defines for PIN_9: GPIOB.9 with pinCMx 26 (RF encoder B - moved off PA30) */
#define GPIO_EXITB_PIN_9_IIDX                                (DL_GPIO_IIDX_DIO9)
#define GPIO_EXITB_PIN_9_PIN                                     (DL_GPIO_PIN_9)
#define GPIO_EXITB_PIN_9_IOMUX                                   (IOMUX_PINCM26)
/* Defines for PIN_11: GPIOB.11 with pinCMx 28 on package pin 63 (EDA - RR encoder A) */
#define GPIO_EXITB_PIN_11_IIDX                              (DL_GPIO_IIDX_DIO11)
#define GPIO_EXITB_PIN_11_PIN                                   (DL_GPIO_PIN_11)
#define GPIO_EXITB_PIN_11_IOMUX                                  (IOMUX_PINCM28)
/* Defines for PIN_12: GPIOB.12 with pinCMx 29 on package pin 64 (EDB - RR encoder B) */
#define GPIO_EXITB_PIN_12_IIDX                              (DL_GPIO_IIDX_DIO12)
#define GPIO_EXITB_PIN_12_PIN                                   (DL_GPIO_PIN_12)
#define GPIO_EXITB_PIN_12_IOMUX                                  (IOMUX_PINCM29)
/* Port definition for Pin Group GPIO_TB6612 */
#define GPIO_TB6612_PORT                                                 (GPIOA)

/* Defines for TB6612_PIN_24: GPIOA.24 with pinCMx 54 on package pin 25 */
#define GPIO_TB6612_TB6612_PIN_24_PIN                           (DL_GPIO_PIN_24)
#define GPIO_TB6612_TB6612_PIN_24_IOMUX                          (IOMUX_PINCM54)
/* Defines for TB6612_PIN_25: GPIOA.25 with pinCMx 55 on package pin 26 */
#define GPIO_TB6612_TB6612_PIN_25_PIN                           (DL_GPIO_PIN_25)
#define GPIO_TB6612_TB6612_PIN_25_IOMUX                          (IOMUX_PINCM55)
/* RF DIN2: GPIOA.31 with pinCMx 6 (moved off PA22) */
#define GPIO_TB6612_RF_DIN2_PIN                                 (DL_GPIO_PIN_31)
#define GPIO_TB6612_RF_DIN2_IOMUX                                 (IOMUX_PINCM6)
/* RF DIN1: GPIOB.25 with pinCMx 56 (moved off PA26) */
#define GPIO_TB6612_RF_DIN1_PORT                                         (GPIOB)
#define GPIO_TB6612_RF_DIN1_PIN                                 (DL_GPIO_PIN_25)
#define GPIO_TB6612_RF_DIN1_IOMUX                                (IOMUX_PINCM56)
/* Port definition for Pin Group GPIO_TB6612B (C/D motors on GPIOB) */
#define GPIO_TB6612B_PORT                                                (GPIOB)

/* Defines for TB6612_PIN_0: GPIOB.0 with pinCMx 12 on package pin 47 (CIN1 - LR dir1) */
#define GPIO_TB6612B_TB6612_PIN_0_PIN                            (DL_GPIO_PIN_0)
#define GPIO_TB6612B_TB6612_PIN_0_IOMUX                          (IOMUX_PINCM12)
/* Defines for TB6612_PIN_1: GPIOB.1 with pinCMx 13 on package pin 48 (CIN2 - LR dir2) */
#define GPIO_TB6612B_TB6612_PIN_1_PIN                            (DL_GPIO_PIN_1)
#define GPIO_TB6612B_TB6612_PIN_1_IOMUX                          (IOMUX_PINCM13)
/* Defines for TB6612_PIN_2: GPIOB.2 with pinCMx 15 on package pin 50 (DIN1 - RR dir1) */
#define GPIO_TB6612B_TB6612_PIN_2_PIN                            (DL_GPIO_PIN_2)
#define GPIO_TB6612B_TB6612_PIN_2_IOMUX                          (IOMUX_PINCM15)
/* Defines for TB6612_PIN_3: GPIOB.3 with pinCMx 16 on package pin 51 (DIN2 - RR dir2) */
#define GPIO_TB6612B_TB6612_PIN_3_PIN                            (DL_GPIO_PIN_3)
#define GPIO_TB6612B_TB6612_PIN_3_IOMUX                          (IOMUX_PINCM16)
/* Port definition for Pin Group GPIO_GREY6 */
#define GPIO_GREY6_PORT                                                  (GPIOB)

/* Defines for GREY_PIN_5: GPIOB.5 with pinCMx 18 on package pin 53 */
#define GPIO_GREY6_GREY_PIN_5_PIN                                (DL_GPIO_PIN_5)
#define GPIO_GREY6_GREY_PIN_5_IOMUX                              (IOMUX_PINCM18)
/* Defines for GREY_PIN_6: GPIOB.6 with pinCMx 23 on package pin 58 */
#define GPIO_GREY6_GREY_PIN_6_PIN                                (DL_GPIO_PIN_6)
#define GPIO_GREY6_GREY_PIN_6_IOMUX                              (IOMUX_PINCM23)
/* Defines for GREY_PIN_4: GPIOB.4 with pinCMx 17 on package pin 52 */
#define GPIO_GREY6_GREY_PIN_4_PIN                                (DL_GPIO_PIN_4)
#define GPIO_GREY6_GREY_PIN_4_IOMUX                              (IOMUX_PINCM17)
/* Port definition for Pin Group GPIO */
#define GPIO_PORT                                                        (GPIOA)

/* Defines for SCL: GPIOA.0 with pinCMx 1 on package pin 33 */
#define GPIO_SCL_PIN                                             (DL_GPIO_PIN_0)
#define GPIO_SCL_IOMUX                                            (IOMUX_PINCM1)
/* Defines for SDA: GPIOA.1 with pinCMx 2 on package pin 34 */
#define GPIO_SDA_PIN                                             (DL_GPIO_PIN_1)
#define GPIO_SDA_IOMUX                                            (IOMUX_PINCM2)
/* Defines for GPIO_GREYD_A15: GPIOA.15 with pinCMx 37 on package pin 8 */
#define GPIO_GREYD_GPIO_GREYD_A15_PORT                                   (GPIOA)
#define GPIO_GREYD_GPIO_GREYD_A15_PIN                           (DL_GPIO_PIN_15)
#define GPIO_GREYD_GPIO_GREYD_A15_IOMUX                          (IOMUX_PINCM37)
/* Defines for GPIO_GREYD_A28: GPIOA.28 with pinCMx 3 on package pin 35 */
#define GPIO_GREYD_GPIO_GREYD_A28_PORT                                   (GPIOA)
#define GPIO_GREYD_GPIO_GREYD_A28_PIN                           (DL_GPIO_PIN_28)
#define GPIO_GREYD_GPIO_GREYD_A28_IOMUX                           (IOMUX_PINCM3)
/* Defines for GPIO_GREYD_B21: GPIOB.21 with pinCMx 49 on package pin 20 */
#define GPIO_GREYD_GPIO_GREYD_B21_PORT                                   (GPIOB)
#define GPIO_GREYD_GPIO_GREYD_B21_PIN                           (DL_GPIO_PIN_21)
#define GPIO_GREYD_GPIO_GREYD_B21_IOMUX                          (IOMUX_PINCM49)

/* VOFA µ÷ÊÔ´®¿Ú: UART2 TX = PB15 (pinCMx 32), Ê±ÖÓ MFCLK(4MHz), 9600 8N1 */
#define VOFA_UART_INST                                                  (UART2)
#define VOFA_UART_INST_IRQHandler                              UART2_IRQHandler
#define VOFA_UART_INST_INT_IRQN                                  UART2_INT_IRQn
#define GPIO_VOFA_UART_TX_IOMUX                                  (IOMUX_PINCM32)
#define GPIO_VOFA_UART_TX_IOMUX_FUNC               (IOMUX_PINCM32_PF_UART2_TX)
#define GPIO_VOFA_UART_RX_IOMUX                                  (IOMUX_PINCM33)
#define GPIO_VOFA_UART_RX_IOMUX_FUNC               (IOMUX_PINCM33_PF_UART2_RX)

/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_VOFA_UART_init(void);
void SYSCFG_DL_PWM_0_init(void);
void SYSCFG_DL_PWM_1_init(void);
void SYSCFG_DL_TIMER_0_init(void);
void SYSCFG_DL_TIMER_1_init(void);
void SYSCFG_DL_TIMER_2_init(void);
void SYSCFG_DL_SPI_FOR_IMU_init(void);

void SYSCFG_DL_SYSTICK_init(void);

bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
