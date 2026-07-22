#include "mt_test.h"
#include "mt_control_math.h"
#include "hal_encode.h"
#include "hal_math.h"
#include "hal_tb6612.h"
#include "hal_jy62.h"
#include "hal_gray.h"
#include "hal_pid.h"
#include "hal_uart.h"
#include "mt_flag.h"
#include "mt_motor_test.h"
#include "vehicle_speed_control.h"
#include "user_interrupt.h"
#include "hal_led.h"
#include "2024DS_Duty.h"
#include "imu_filter.h"
#include "math.h"
#include "hal_beep.h"
#include "app.h"
#include "ti_msp_dl_config.h"
#include <ti/driverlib/dl_timera.h>
#include <ti/driverlib/dl_timerg.h>

/* The 2024 menu owns this value; storage lives in the control layer so the
   2022 target does not need to link the 2024 menu implementation. */
int task_num = 0;

#include "mt_wheel_pid.inc"

void ctrl_params_init(void)
{
	pid_control_init(&seektrack_ctrl[0],	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
										turn_kp_default1,	//�Ҷ�ѭ��ת��PID����
										turn_ki_default1,	//�Ҷ�ѭ��ת����ֲ���?
										turn_kd_default1,	//�Ҷ�ѭ��ת��΢�ֲ���
										20,
										0,
										500,
										1,
										0,0,
										6);
}

float turn_kp	=	3.9f ;	//�Ҷ�ѭ��ת��PID����
float turn_ki	=	0.0f;	//�Ҷ�ѭ��ת����ֲ���?
float turn_kd	=	5.2f;	//�Ҷ�ѭ��ת��΢�ֲ���

float turn_kp_L	=	2.f	;	//�Ҷ�ѭ��ת��PID����
float turn_ki_L	=	0.0f		;	//�Ҷ�ѭ��ת����ֲ���?
float turn_kd_L	=	0.6f	;	//�Ҷ�ѭ��ת��΢�ֲ���
//turn_ctrl_pwm = output  (-500,500)
float turn_theta = 0.5f;

#include "mt_gray_legacy.inc"

float cam_turn_kp	=		0.f ;	//�Ҷ�ѭ��ת��PID����
float cam_turn_ki	=		0.0f	;	//�Ҷ�ѭ��ת����ֲ���?
float cam_turn_kd	=		0.0f;	//�Ҷ�ѭ��ת��΢�ֲ���
void openmv_openmv_duty_run(float *output)
{
	pid_control_init(&seektrack_ctrl[1],	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
										cam_turn_kp,	//�Ҷ�ѭ��ת��PID����
										cam_turn_ki,	//�Ҷ�ѭ��ת����ֲ���?
										cam_turn_kd,	//�Ҷ�ѭ��ת��΢�ֲ���
										10,
										0,
										50,
										1,
										0,0,
										6);
	

	turn_output_last=turn_output;

	seektrack_ctrl[1].expect=0;	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	seektrack_ctrl[1].feedback=error_openmv;	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	pid_control_run(&seektrack_ctrl[1]);	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	turn_output=seektrack_ctrl[1].output;


//	if(turn_output<0) turn_output-=steer_deadzone;

	turn_output=Xianfu_float(turn_output,50);	//ת�����������ϴ����?
	
	*output=0.75f*turn_output+0.25f*turn_output_last;	//ת�����������ϴ����?
}
void openmv_duty_run(void)
{
	openmv_openmv_duty_run(&turn_ctrl_pwm);
	v_target_l = speed_setup+turn_ctrl_pwm;	//���Ҳ�Ŀ���ٶȣ���λcm/s
	v_target_r = speed_setup-turn_ctrl_pwm;	//ת�����������?
	speed_control();	//���������ٶȻ�
}

void sdk_duty_run(float *a,float *b)
{
#if defined(CONTEST_YEAR) && (CONTEST_YEAR == 2022)
	(void)a;
	(void)b;
#else
	float x1 = a[0],y1 = a[1], x2 = b[0],y2 = b[1];
	float detla_x = (x2-x1);
	float leng = sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
	

	gray_turn_control_200hz(&turn_ctrl_pwm);	//ת�����������?
	
	if(task_num == 4) 
	{
		speed_setup = pos_auto_track(speed_adjust);
		//speed_setup = pos_auto_track(15);
	}
	else
		speed_setup = 20;
	

	v_target_l = speed_setup+turn_ctrl_pwm;	//���Ҳ�Ŀ���ٶȣ���λcm/s
	v_target_r = speed_setup-turn_ctrl_pwm;	//ת�����������?
#endif

}


#include "mt_motor_output.inc"

#define distance 25
uint16_t gray_cnt = 0;

float tar_theta_limit = 15.0f,sleep_time = 30.f;
static uint8_t Start_duty3_3_cnt = 0;
float yaw_angle = 0;

#include "mt_task_stage_2024.inc"

