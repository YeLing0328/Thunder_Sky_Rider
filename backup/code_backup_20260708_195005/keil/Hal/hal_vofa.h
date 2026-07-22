//
// Created by fazhehy on 2024/3/17.
//

#ifndef VOFA_H
#define VOFA_H

#include "stdint.h"

#define VOFA_FLOAT_NUM   10

void vofa_add_data(float data);
void vofa_send();

/* FireWater text frame ("v0,v1,...,vn-1\n", ASCII, 2-decimal fixed point) over the
 * live VOFA UART (UART2/PB15, 115200 8N1, TX-only). VOFA+ -> protocol "FireWater". */
void vofa_send_firewater(const float *vals, uint8_t n);

#endif //VOFA_H
