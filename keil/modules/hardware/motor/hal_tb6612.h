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
 *     LR: BIN1=PB6  BIN2=PB7   PWM=PB10/TIMG8_CCP0
 *     RR: AIN1=PB8  AIN2=PB9   PWM=PB11/TIMG8_CCP1
 *
 *   Ϊ����ԭ���ִ���(mt_test.c ֱ���� AIN1_OUT/BIN1_OUT ������ͣ��)��
 *   ����ѷ���갴"����"���塪��һ����ͬʱ���Ƹò�ǰ�������֣�
 *     AIN1_OUT/AIN2_OUT = �Ҳ�(RF + RR) ����
 *     BIN1_OUT/BIN2_OUT = ���(LF + LR) ����
 *   ���� AIN/BIN ȫ�����㼴�����ĸ���һ��ֹͣ(IN1=IN2=0 �� TB6612 ֹͣ)��
 *   ��ĳ����ת���෴������������������ߣ����ڴ˽����� set/clear ���ɡ�
 */

/* �Ҳ�(RF + RR) */
#define AIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_8)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_8)) )
#define AIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_9)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_9)) )

/* ���(LF + LR) */
#define BIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_6)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_6)) )
#define BIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(GPIOB,DL_GPIO_PIN_7)) \
                           : (DL_GPIO_clearPins(GPIOB,DL_GPIO_PIN_7)) )


/* 2WD + caster: AIN(right) drives only RR(PB8/PB9); BIN(left) drives only LR(PB6/PB7).
 * Front dir pins LF(PA24/PA25) and RF(PB25/PA31) are no longer driven -> free for reuse. */
#endif
