#ifndef _MT_FLAG_H
#define _MT_FLAG_H

#include "stdint.h"

typedef struct//���ڴ�Ÿ��ֲ����Ľṹ�壬����Ĳ���������д�����������ӵģ���Ҫ�õ�ʲô�ˣ������������?
{
	uint8_t  Send1_Step;//���̲���
	uint8_t  Send2_Step;//���̲���
	signed char  Send3_Step;//���̲���
	uint8_t  Send4_Step;//���̲���
}Param_InitTypeDef;

typedef struct//���ڴ�Ÿ��ֱ�־λ�Ľṹ��? ���� ѭ�� �뻷 ���� ���� ���?���� ���� �ϰ���3����״̬�� ���?
{
	uint8_t Start_Car;//��ʼ����

	uint8_t Stop_Car;
	
	uint8_t Start_duty_1;
	uint8_t Success_duty_1;
	
	uint8_t Start_duty2_1;
	uint8_t Success_duty2_1;	

	uint8_t Start_duty2_2;
	uint8_t Success_duty2_2;	

	uint8_t Start_duty2_3;
	uint8_t Success_duty2_3;	

	uint8_t Start_duty2_4;
	uint8_t Success_duty2_4;	

	uint8_t Start_duty2_5;
	uint8_t Success_duty2_5;	
	
	uint8_t Start_duty2_6;
	uint8_t Success_duty2_6;	

	uint8_t Start_duty2_7;
	uint8_t Success_duty2_7;
	
	uint8_t Start_duty3_0;
	uint8_t Success_duty3_0;	

	uint8_t Start_duty3_1;
	uint8_t Success_duty3_1;	

	uint8_t Start_duty3_2;
	uint8_t Success_duty3_2;	

	uint8_t Start_duty3_3;
	uint8_t Success_duty3_3;	

	uint8_t Start_duty3_7;
	uint8_t Success_duty3_7;	

	uint8_t Start_duty3_4;
	uint8_t Success_duty3_4;	

	uint8_t Start_duty3_5;
	uint8_t Success_duty3_5;	
	
	uint8_t Start_duty3_6;
	uint8_t Success_duty3_6;	
	
	uint8_t Start_duty3_8;
	uint8_t Success_duty3_8;	
	
	uint8_t Start_duty3_9;
	uint8_t Success_duty3_9;	

	uint8_t Start_duty4_0;
	uint8_t Success_duty4_0;

	uint8_t Start_duty4_1;
	uint8_t Success_duty4_1;

	uint8_t Start_duty4_2;
	uint8_t Success_duty4_2;

	uint8_t Start_duty4_3;
	uint8_t Success_duty4_3;

	uint8_t Start_duty4_4;
	uint8_t Success_duty4_4;

	uint8_t Start_duty4_5;
	uint8_t Success_duty4_5;

	uint8_t Start_duty4_6;
	uint8_t Success_duty4_6;
	uint8_t gray_worse;
	
	uint8_t yaw_loss;
	uint8_t yaw_loss_ahead;
	
	uint8_t beep_on;
	uint8_t park_on;       /* parking/stop indication: 3 beeps at the final stop */
	uint8_t task_start;
	uint8_t angle_loss;	
}Flag_InitTypeDef;

extern Param_InitTypeDef Param;//������Ҫ�õĲ����ṹ��
extern Flag_InitTypeDef  Flag;//������Ҫ�õı�־λ�ṹ��
void Flag_Init(void);
#endif
