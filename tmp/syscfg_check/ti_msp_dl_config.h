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
#define CONFIG_MSPM0G3507

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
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
/* Defines for SYSPLL_ERR_01 Workaround */
/* Represent 1.000 as 1000 */
#define FLOAT_TO_INT_SCALE                                               (1000U)
#define FCC_EXPECTED_RATIO                                                  2500
#define FCC_UPPER_BOUND                       (FCC_EXPECTED_RATIO * (1 + 0.003))
#define FCC_LOWER_BOUND                       (FCC_EXPECTED_RATIO * (1 - 0.003))

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);


/* Defines for PWM_1 */
#define PWM_1_INST                                                         TIMG8
#define PWM_1_INST_IRQHandler                                   TIMG8_IRQHandler
#define PWM_1_INST_INT_IRQN                                     (TIMG8_INT_IRQn)
#define PWM_1_INST_CLK_FREQ                                                62500
/* GPIO defines for channel 0 */
#define GPIO_PWM_1_C0_PORT                                                 GPIOB
#define GPIO_PWM_1_C0_PIN                                         DL_GPIO_PIN_10
#define GPIO_PWM_1_C0_IOMUX                                      (IOMUX_PINCM27)
#define GPIO_PWM_1_C0_IOMUX_FUNC                     IOMUX_PINCM27_PF_TIMG8_CCP0
#define GPIO_PWM_1_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_PWM_1_C1_PORT                                                 GPIOB
#define GPIO_PWM_1_C1_PIN                                         DL_GPIO_PIN_11
#define GPIO_PWM_1_C1_IOMUX                                      (IOMUX_PINCM28)
#define GPIO_PWM_1_C1_IOMUX_FUNC                     IOMUX_PINCM28_PF_TIMG8_CCP1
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



/* Defines for VOFA_UART */
#define VOFA_UART_INST                                                     UART2
#define VOFA_UART_INST_FREQUENCY                                        40000000
#define VOFA_UART_INST_IRQHandler                               UART2_IRQHandler
#define VOFA_UART_INST_INT_IRQN                                   UART2_INT_IRQn
#define GPIO_VOFA_UART_RX_PORT                                             GPIOB
#define GPIO_VOFA_UART_TX_PORT                                             GPIOB
#define GPIO_VOFA_UART_RX_PIN                                     DL_GPIO_PIN_16
#define GPIO_VOFA_UART_TX_PIN                                     DL_GPIO_PIN_15
#define GPIO_VOFA_UART_IOMUX_RX                                  (IOMUX_PINCM33)
#define GPIO_VOFA_UART_IOMUX_TX                                  (IOMUX_PINCM32)
#define GPIO_VOFA_UART_IOMUX_RX_FUNC                   IOMUX_PINCM33_PF_UART2_RX
#define GPIO_VOFA_UART_IOMUX_TX_FUNC                   IOMUX_PINCM32_PF_UART2_TX
#define VOFA_UART_BAUD_RATE                                               (9600)
#define VOFA_UART_IBRD_40_MHZ_9600_BAUD                                    (260)
#define VOFA_UART_FBRD_40_MHZ_9600_BAUD                                     (27)




/* Defines for SPI_FOR_IMU */
#define SPI_FOR_IMU_INST                                                   SPI0
#define SPI_FOR_IMU_INST_IRQHandler                             SPI0_IRQHandler
#define SPI_FOR_IMU_INST_INT_IRQN                                 SPI0_INT_IRQn
#define GPIO_SPI_FOR_IMU_PICO_PORT                                        GPIOA
#define GPIO_SPI_FOR_IMU_PICO_PIN                                DL_GPIO_PIN_14
#define GPIO_SPI_FOR_IMU_IOMUX_PICO                             (IOMUX_PINCM36)
#define GPIO_SPI_FOR_IMU_IOMUX_PICO_FUNC             IOMUX_PINCM36_PF_SPI0_PICO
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



/* Defines for GRAY_ADC */
#define GRAY_ADC_INST                                                       ADC0
#define GRAY_ADC_INST_IRQHandler                                 ADC0_IRQHandler
#define GRAY_ADC_INST_INT_IRQN                                   (ADC0_INT_IRQn)
#define GRAY_ADC_ADCMEM_0                                     DL_ADC12_MEM_IDX_0
#define GRAY_ADC_ADCMEM_0_REF                    DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define GRAY_ADC_ADCMEM_0_REF_VOLTAGE_V                                      3.3
#define GPIO_GRAY_ADC_C3_PORT                                              GPIOA
#define GPIO_GRAY_ADC_C3_PIN                                      DL_GPIO_PIN_24
#define GPIO_GRAY_ADC_IOMUX_C3                                   (IOMUX_PINCM54)
#define GPIO_GRAY_ADC_IOMUX_C3_FUNC               (IOMUX_PINCM54_PF_UNCONNECTED)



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

/* Defines for PIN_19: GPIOB.19 with pinCMx 45 on package pin 16 */
#define GPIO_Key_up_PIN_19_PIN                                  (DL_GPIO_PIN_19)
#define GPIO_Key_up_PIN_19_IOMUX                                 (IOMUX_PINCM45)
/* Port definition for Pin Group GPIO_Key_down */
#define GPIO_Key_down_PORT                                               (GPIOA)

/* Defines for PIN_21: GPIOA.21 with pinCMx 46 on package pin 17 */
#define GPIO_Key_down_PIN_21_PIN                                (DL_GPIO_PIN_21)
#define GPIO_Key_down_PIN_21_IOMUX                               (IOMUX_PINCM46)
/* Port definition for Pin Group GPIO_Key_left */
#define GPIO_Key_left_PORT                                               (GPIOB)

/* Defines for PIN_17: GPIOB.17 with pinCMx 43 on package pin 14 */
#define GPIO_Key_left_PIN_17_PIN                                (DL_GPIO_PIN_17)
#define GPIO_Key_left_PIN_17_IOMUX                               (IOMUX_PINCM43)
/* Port definition for Pin Group GPIO_Key_right */
#define GPIO_Key_right_PORT                                              (GPIOB)

/* Defines for PIN_18: GPIOB.18 with pinCMx 44 on package pin 15 */
#define GPIO_Key_right_PIN_18_PIN                               (DL_GPIO_PIN_18)
#define GPIO_Key_right_PIN_18_IOMUX                              (IOMUX_PINCM44)
/* Port definition for Pin Group GPIO_Beep */
#define GPIO_Beep_PORT                                                   (GPIOA)

/* Defines for BPIN_27: GPIOA.27 with pinCMx 60 on package pin 31 */
#define GPIO_Beep_BPIN_27_PIN                                   (DL_GPIO_PIN_27)
#define GPIO_Beep_BPIN_27_IOMUX                                  (IOMUX_PINCM60)
/* Port definition for Pin Group SPI_FOR_IMU_CS */
#define SPI_FOR_IMU_CS_PORT                                              (GPIOB)

/* Defines for PIN_14: GPIOB.14 with pinCMx 31 on package pin 2 */
#define SPI_FOR_IMU_CS_PIN_14_PIN                               (DL_GPIO_PIN_14)
#define SPI_FOR_IMU_CS_PIN_14_IOMUX                              (IOMUX_PINCM31)
/* Port definition for Pin Group OLED_I2C */
#define OLED_I2C_PORT                                                    (GPIOA)

/* Defines for SCL: GPIOA.16 with pinCMx 38 on package pin 9 */
#define OLED_I2C_SCL_PIN                                        (DL_GPIO_PIN_16)
#define OLED_I2C_SCL_IOMUX                                       (IOMUX_PINCM38)
/* Defines for SDA: GPIOA.17 with pinCMx 39 on package pin 10 */
#define OLED_I2C_SDA_PIN                                        (DL_GPIO_PIN_17)
#define OLED_I2C_SDA_IOMUX                                       (IOMUX_PINCM39)
/* Port definition for Pin Group GPIO_EXIT */
#define GPIO_EXIT_PORT                                                   (GPIOA)

/* Defines for PIN_10: GPIOA.10 with pinCMx 21 on package pin 56 */
// groups represented: ["GPIO_RR_ENC","GPIO_EXIT"]
// pins affected: ["ENC_B","PIN_10","PIN_11"]
#define GPIO_MULTIPLE_GPIOA_INT_IRQN                            (GPIOA_INT_IRQn)
#define GPIO_MULTIPLE_GPIOA_INT_IIDX            (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define GPIO_EXIT_PIN_10_IIDX                               (DL_GPIO_IIDX_DIO10)
#define GPIO_EXIT_PIN_10_PIN                                    (DL_GPIO_PIN_10)
#define GPIO_EXIT_PIN_10_IOMUX                                   (IOMUX_PINCM21)
/* Defines for PIN_11: GPIOA.11 with pinCMx 22 on package pin 57 */
#define GPIO_EXIT_PIN_11_IIDX                               (DL_GPIO_IIDX_DIO11)
#define GPIO_EXIT_PIN_11_PIN                                    (DL_GPIO_PIN_11)
#define GPIO_EXIT_PIN_11_IOMUX                                   (IOMUX_PINCM22)
/* Port definition for Pin Group GPIO_TB6612B */
#define GPIO_TB6612B_PORT                                                (GPIOB)

/* Defines for TB6612_PIN_6: GPIOB.6 with pinCMx 23 on package pin 58 */
#define GPIO_TB6612B_TB6612_PIN_6_PIN                            (DL_GPIO_PIN_6)
#define GPIO_TB6612B_TB6612_PIN_6_IOMUX                          (IOMUX_PINCM23)
/* Defines for TB6612_PIN_7: GPIOB.7 with pinCMx 24 on package pin 59 */
#define GPIO_TB6612B_TB6612_PIN_7_PIN                            (DL_GPIO_PIN_7)
#define GPIO_TB6612B_TB6612_PIN_7_IOMUX                          (IOMUX_PINCM24)
/* Defines for TB6612_PIN_8: GPIOB.8 with pinCMx 25 on package pin 60 */
#define GPIO_TB6612B_TB6612_PIN_8_PIN                            (DL_GPIO_PIN_8)
#define GPIO_TB6612B_TB6612_PIN_8_IOMUX                          (IOMUX_PINCM25)
/* Defines for TB6612_PIN_9: GPIOB.9 with pinCMx 26 on package pin 61 */
#define GPIO_TB6612B_TB6612_PIN_9_PIN                            (DL_GPIO_PIN_9)
#define GPIO_TB6612B_TB6612_PIN_9_IOMUX                          (IOMUX_PINCM26)
/* Defines for ADDR0: GPIOA.23 with pinCMx 53 on package pin 24 */
#define GPIO_GANWEI_ADDR0_PORT                                           (GPIOA)
#define GPIO_GANWEI_ADDR0_PIN                                   (DL_GPIO_PIN_23)
#define GPIO_GANWEI_ADDR0_IOMUX                                  (IOMUX_PINCM53)
/* Defines for ADDR1: GPIOB.24 with pinCMx 52 on package pin 23 */
#define GPIO_GANWEI_ADDR1_PORT                                           (GPIOB)
#define GPIO_GANWEI_ADDR1_PIN                                   (DL_GPIO_PIN_24)
#define GPIO_GANWEI_ADDR1_IOMUX                                  (IOMUX_PINCM52)
/* Defines for ADDR2: GPIOB.23 with pinCMx 51 on package pin 22 */
#define GPIO_GANWEI_ADDR2_PORT                                           (GPIOB)
#define GPIO_GANWEI_ADDR2_PIN                                   (DL_GPIO_PIN_23)
#define GPIO_GANWEI_ADDR2_IOMUX                                  (IOMUX_PINCM51)
/* Defines for ENC_A: GPIOB.20 with pinCMx 48 on package pin 19 */
#define GPIO_RR_ENC_ENC_A_PORT                                           (GPIOB)
// pins affected by this interrupt request:["ENC_A"]
#define GPIO_RR_ENC_GPIOB_INT_IRQN                              (GPIOB_INT_IRQn)
#define GPIO_RR_ENC_GPIOB_INT_IIDX              (DL_INTERRUPT_GROUP1_IIDX_GPIOB)
#define GPIO_RR_ENC_ENC_A_IIDX                              (DL_GPIO_IIDX_DIO20)
#define GPIO_RR_ENC_ENC_A_PIN                                   (DL_GPIO_PIN_20)
#define GPIO_RR_ENC_ENC_A_IOMUX                                  (IOMUX_PINCM48)
/* Defines for ENC_B: GPIOA.22 with pinCMx 47 on package pin 18 */
#define GPIO_RR_ENC_ENC_B_PORT                                           (GPIOA)
#define GPIO_RR_ENC_ENC_B_IIDX                              (DL_GPIO_IIDX_DIO22)
#define GPIO_RR_ENC_ENC_B_PIN                                   (DL_GPIO_PIN_22)
#define GPIO_RR_ENC_ENC_B_IOMUX                                  (IOMUX_PINCM47)




/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);
void SYSCFG_DL_PWM_1_init(void);
void SYSCFG_DL_TIMER_0_init(void);
void SYSCFG_DL_TIMER_1_init(void);
void SYSCFG_DL_TIMER_2_init(void);
void SYSCFG_DL_VOFA_UART_init(void);
void SYSCFG_DL_SPI_FOR_IMU_init(void);
void SYSCFG_DL_GRAY_ADC_init(void);

void SYSCFG_DL_SYSTICK_init(void);

bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
