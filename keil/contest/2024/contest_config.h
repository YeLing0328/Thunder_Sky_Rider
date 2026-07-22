#ifndef CONTEST_2024_CONFIG_H
#define CONTEST_2024_CONFIG_H

/* 2024 module manifest selected by the Car-2024 Keil target. */

#ifndef CONTEST_YEAR
#error "CONTEST_YEAR must be defined by the selected Keil target"
#endif

#if (CONTEST_YEAR != 2024)
#error "Car-2024 must be built with CONTEST_YEAR=2024"
#endif

/* Hardware modules */
#define CONFIG_USE_GRAY          1
#define CONFIG_USE_IMU660RA      1
#define CONFIG_USE_JY62          1
#define CONFIG_USE_OLED          1
#define CONFIG_USE_MOTOR         1
#define CONFIG_USE_ENCODER       1
#define CONFIG_USE_KEYS          1
#define CONFIG_USE_BEEP_LED      1
#define CONFIG_USE_AT24C02       1
#define CONFIG_USE_DEBUG_UART    1
#define CONFIG_USE_BLUETOOTH     0  /* UART1 Bluetooth init is disabled. */

/* Software modules */
#define CONFIG_USE_MENU          1
#define CONFIG_USE_SCHEDULER     1
#define CONFIG_USE_STATE_MACHINE 1
#define CONFIG_USE_VOFA          1

/* Algorithm modules */
#define CONFIG_USE_PID           1
#define CONFIG_USE_MOVE_FILTER   1
#define CONFIG_USE_IMU_FILTER    1

#endif
