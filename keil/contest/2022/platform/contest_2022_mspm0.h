#ifndef CONTEST_2022_MSPM0_H
#define CONTEST_2022_MSPM0_H

#include "contest_2022.h"

/* Bind the common 2022 state machine to the existing MSPM0 car modules. */
Contest2022Platform Contest2022_Mspm0Platform(void);
void Contest2022_Mspm0Bind(Contest2022 *contest);

/* Call once every 10 ms before Contest2022_Tick(). */
void Contest2022_Mspm0Tick10ms(void);

/* Call from the existing UART2_IRQHandler RX branch. */
void Contest2022_JDY31RxByteFromISR(uint8_t byte);

/* Call in the 10 ms task to decode complete JDY-31 frames. */
void Contest2022_JDY31Process(void);

/* Implement in the selected TOF driver. Default weak implementation fails safe. */
bool Contest2022_TofReadMm(uint16_t *distance_mm);

#endif
