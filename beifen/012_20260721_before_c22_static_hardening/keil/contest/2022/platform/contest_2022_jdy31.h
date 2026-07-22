#ifndef CONTEST_2022_JDY31_H
#define CONTEST_2022_JDY31_H

#include "contest_2022.h"

void Contest2022_JDY31Init(Contest2022 *contest);
bool Contest2022_JDY31Send(const uint8_t *data, size_t length);
void JDY31_RxByteFromISR(uint8_t byte);
void JDY31_Process(void);
uint32_t JDY31_DroppedBytes(void);

#endif
