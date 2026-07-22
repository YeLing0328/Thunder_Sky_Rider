/*******************************************************************************
  * @����      �� wangming
  * @wechat    :DeepCoderMing
  * @qq      �� 3201935299
  * @����      �� 2025��05��01��
  * @��Ȩ����  �� �����ο�ѧϰ��δ��������ֹ����
********************************************************************************/
#include "mt_flag.h"
#include "hal_encode.h"
#include "mt_test.h"
#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
#include "2024DS_Duty.h"
#endif
Param_InitTypeDef Param;//������Ҫ�õĲ����ṹ��
Flag_InitTypeDef  Flag;//������Ҫ�õı�־λ�ṹ�� 
extern float	speed_integral[WHEEL_NUM],speed_output[WHEEL_NUM];
#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
extern float position_output;
extern float yaw_out[2];
#endif
void Flag_Init(void)
{
	  Param.Send1_Step =0;
		Param.Send2_Step =0;
	  Param.Send3_Step =-1;
		Param.Send4_Step =0;
	
		Flag.Start_Car  = 0;
		Flag.Stop_Car = 0;
		Flag.Start_Car= 0;//��ʼ����
		Flag.Stop_Car= 0;
		
		Flag.Start_duty_1= 0;
		Flag.Success_duty_1= 0;

		Flag.Start_duty2_1= 0;
		Flag.Success_duty2_1= 0;	

		Flag.Start_duty2_2= 0;
		Flag.Success_duty2_2= 0;	

		Flag.Start_duty2_3= 0;
		Flag.Success_duty2_3= 0;	
		Flag.Start_duty2_4= 0;
		Flag.Success_duty2_4= 0;	

		Flag.Start_duty2_5= 0;
		Flag.Success_duty2_5= 0;	

		Flag.Start_duty2_6= 0;
		Flag.Success_duty2_6= 0;	
		
		Flag.Start_duty2_7= 0;
		Flag.Success_duty2_7= 0;	
		
		Flag.Start_duty3_0= 0;
		Flag.Success_duty3_0= 0;
		
		Flag.Start_duty3_1= 0;
		Flag.Success_duty3_1= 0;	

		Flag.Start_duty3_2= 0;
		Flag.Success_duty3_2= 0;	

		Flag.Start_duty3_3= 0;
		Flag.Success_duty3_3= 0;	
		
		Flag.Start_duty3_4= 0;
		Flag.Success_duty3_4= 0;	

		Flag.Start_duty3_5= 0;
		Flag.Success_duty3_5= 0;
		
		Flag.Start_duty3_6= 0;
		Flag.Success_duty3_6= 0;
		
		Flag.Start_duty3_7= 0;
		Flag.Success_duty3_7= 0;	

		Flag.Start_duty3_8= 0;
		Flag.Success_duty3_8= 0;	
		
		Flag.Start_duty3_9= 0;
		Flag.Success_duty3_9= 0;	

		Flag.Start_duty4_0= 0;
		Flag.Success_duty4_0= 0;

		Flag.Start_duty4_1= 0;
		Flag.Success_duty4_1= 0;

		Flag.Start_duty4_2= 0;
		Flag.Success_duty4_2= 0;

		Flag.Start_duty4_3= 0;
		Flag.Success_duty4_3= 0;

		Flag.Start_duty4_4= 0;
		Flag.Success_duty4_4= 0;

		Flag.Start_duty4_5= 0;
		Flag.Success_duty4_5= 0;

		Flag.Start_duty4_6= 0;
		Flag.Success_duty4_6= 0;
		
		Flag.gray_worse= 0;
		//Flag.beep_on	= 0;
		Flag.task_start= 0;
		Flag.park_on = 0;
		Flag.angle_loss = 0;
		Flag.yaw_loss = 0;
		Flag.yaw_loss_ahead = 0;
#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
		num_of_turn = 0;
		mode4_lap_count = 0;
#endif
		gray_cnt = 0;
		TaskStage_Reset();
		{
			uint8_t i;
			for (i = 0; i < WHEEL_NUM; i++) {
				speed_integral[i] = 0.0f;
				speed_output[i] = 0.0f;
			}
		}
#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
		position_output = 0;
		yaw_out[0] = 0;
#endif
//		point_actual[0] = point_A[0];
//		point_actual[1] = point_A[1];
}
