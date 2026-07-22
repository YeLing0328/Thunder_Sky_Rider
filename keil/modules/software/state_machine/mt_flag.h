#ifndef _MT_FLAG_H
#define _MT_FLAG_H

#include "stdint.h"

typedef struct//锟斤拷锟节达拷鸥锟斤拷植锟斤拷锟斤拷慕峁癸拷澹拷锟斤拷锟侥诧拷锟斤拷锟斤拷锟斤拷锟斤拷写锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟接的ｏ拷锟斤拷要锟矫碉拷什么锟剿ｏ拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟?
{
	uint8_t  Send1_Step;//锟斤拷锟教诧拷锟斤拷
	uint8_t  Send2_Step;//锟斤拷锟教诧拷锟斤拷
	signed char  Send3_Step;//锟斤拷锟教诧拷锟斤拷
	uint8_t  Send4_Step;//锟斤拷锟教诧拷锟斤拷
}Param_InitTypeDef;

typedef struct//锟斤拷锟节达拷鸥锟斤拷直锟街疚伙拷慕峁癸拷锟? 锟斤拷锟斤拷 循锟斤拷 锟诫环 锟斤拷锟斤拷 锟斤拷锟斤拷 锟斤拷锟?锟斤拷锟斤拷 锟斤拷锟斤拷 锟较帮拷锟斤拷3锟斤拷锟斤拷状态锟斤拷 锟斤拷锟?
{
	uint8_t Start_Car;//锟斤拷始锟斤拷锟斤拷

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

extern Param_InitTypeDef Param;//锟斤拷锟斤拷锟斤拷要锟矫的诧拷锟斤拷锟结构锟斤拷
extern Flag_InitTypeDef  Flag;//锟斤拷锟斤拷锟斤拷要锟矫的憋拷志位锟结构锟斤拷
void Flag_Init(void);
#endif
