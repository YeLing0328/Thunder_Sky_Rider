#ifndef _HAL_TB6612_H
#define _HAL_TB6612_H

#include "stdint.h"
void Motor_Foreward_Left(uint16_t PWM_Hight);
void Motor_Backward_Left(uint16_t PWM_Hight);
void Motor_Foreward_Right(uint16_t PWM_Hight);
void Motor_Backward_Right(uint16_t PWM_Hight);


/*
 * ���� TB6612 �������
 *   ���ŷ���(�����ű�)��
 *     LF: AIN1=PA24 AIN2=PA25  PWM=CH0(PB14)
 *     RF: BIN1=PA26 BIN2=PA22  PWM=CH1(PA7)
 *     LR: CIN1=PB0  CIN2=PB1   PWM=CH2(PA3)
 *     RR: DIN1=PB2  DIN2=PB3   PWM=CH3(PA4)
 *
 *   Ϊ����ԭ���ִ���(mt_test.c ֱ���� AIN1_OUT/BIN1_OUT ������ͣ��)��
 *   ����ѷ���갴"����"���塪��һ����ͬʱ���Ƹò�ǰ�������֣�
 *     AIN1_OUT/AIN2_OUT = �Ҳ�(RF + RR) ����
 *     BIN1_OUT/BIN2_OUT = ���(LF + LR) ����
 *   ���� AIN/BIN ȫ�����㼴�����ĸ���һ��ֹͣ(IN1=IN2=0 �� TB6612 ֹͣ)��
 *   ��ĳ����ת���෴������������������ߣ����ڴ˽����� set/clear ���ɡ�
 */

/* �Ҳ�(RF + RR) */
#define AIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_2)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_2)) )
#define AIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_3)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_3)) )

/* ���(LF + LR) */
#define BIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_0)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_0)) )
#define BIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_1)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_1)) )


/* 2WD + caster: AIN(right) drives only RR(PB2/PB3); BIN(left) drives only LR(PB0/PB1).
 * Front dir pins LF(PA24/PA25) and RF(PB25/PA31) are no longer driven -> free for reuse. */
#endif
