#include "mt_test.h"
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

static float speed_error[WHEEL_NUM];
static float speed_expect[2]={speed_expect_default,speed_expect_default};
static float speed_feedback[WHEEL_NUM];
static float speed_error_last[WHEEL_NUM];
//static float position_kp = position_kp_default,position_ki = position_ki_default,position_kd = position_kd_default;

//float speed_kp_l=0.5f,speed_ki_l=0.12f,speed_kd=speed_kd_default;
//float speed_kp_r=0.64f,speed_ki_r=0.15f;
float speed_kp_l=0.30f,speed_ki_l=0.06f,speed_kd=speed_kd_default;
float speed_kp_r=0.30f,speed_ki_r=0.06f;

float position_kp = 6.0;
float position_ki = 0;
float position_kd = 0.3;

float yaw_kp = 0.6;
float yaw_ki = 0;
float yaw_kd = 0.5;

//float speed_kp_l=1.1f,speed_ki_l=0.2f;
//float speed_kp_r=0.9f,speed_ki_r=0.23f;
//float speed_kp=speed_kp_default,speed_ki=speed_ki_default,speed_kd=speed_kd_default;
static float position_error[2]={0,0},position_feedback[2]={0,0},position_output[2]={0,0},yaw_out[2]={0,0};	//λ�û����������������
static float yaw_feedback = 0,yaw_error = 0,yaw = 0,target_yaw = 0;	//ƫ���ǻ�����������Ŀ���?

float v_target_l=0,v_target_r=0;	//���Ҳ�Ŀ���ٶȣ���λcm/s
float p_target_l=100,p_target_r=100;
float	speed_integral[WHEEL_NUM]={0},speed_output[WHEEL_NUM]={0};
float left_pwm,right_pwm;	//���Ҳ�ƽ��PWM���?

float turn_output=0,turn_output_last=0;	//ת�����������ϴ����?
controller seektrack_ctrl[2];	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
float turn_ctrl_pwm=0;	//ת�����������?

float	turn_scale=0.06;	//ת���������ϵ��?
float speed_setup = 70,speed_adjust = 35;	//ѭ�������ٶȺ��ٶȵ�����
float yaw_target=0;
/* �ɰ��ٶȻ���λ�û��ͽǶȻ����Դ��� */
//void speed_control(void)
//{
//	speed_error[0]=v_target_l-speed_feedback[0];
//	speed_error[0]=Xianfu_float(speed_error[0],speed_err_max);
//	speed_integral[0]+=speed_ki_l*speed_error[0];
//	speed_integral[0]=Xianfu_float(speed_integral[0],speed_integral_max);
//	speed_output[0]=speed_integral[0]+speed_kp_l*speed_error[0];
//	speed_output[0]=Xianfu_float(speed_output[0],speed_ctrl_output_max);		
//}
#define SPEED_OUTPUT_STEP_MIN 0.10f
#define SPEED_OUTPUT_STEP_MAX 3.0f   /* per-tick PWM ramp limit; lower = less overshoot & current spike on turns */
#define SPEED_PWM_DEADZONE 3.0f  /* large-wheel low-speed compensation */
#define MOTOR_SPEED_SCALE 1.0f        /* competition mode: use real target speed */
#define MOTOR_LEFT_OUTPUT_SCALE 1.00f  /* neutral trim: let speed PID balance LR */
#define MOTOR_RIGHT_OUTPUT_SCALE 0.92f /* trim: right wheel was faster on A-B straight */

float add_limit[WHEEL_NUM] = {0};
float speed_theta = 0;

static float Speed_AbsFloat(float value)
{
	return (value >= 0.0f) ? value : -value;
}

static float Speed_LimitFloat(float value, float low, float high)
{
	if (value < low) {
		return low;
	}
	if (value > high) {
		return high;
	}
	return value;
}

static void speed_control_one(uint8_t wheel, float target, float kp, float ki)
{
	static uint16_t no_feedback_ticks[WHEEL_NUM];
	const float feedback_loss_target = 3.0f;
	const float feedback_loss_speed = 0.5f;
	const uint16_t feedback_loss_limit = 40U;
	const float feedback_loss_output = 25.0f;

	speed_feedback[wheel] = wheel_speed_cmps[wheel];
	if ((Speed_AbsFloat(target) >= feedback_loss_target) &&
		(Speed_AbsFloat(speed_feedback[wheel]) < feedback_loss_speed)) {
		if (no_feedback_ticks[wheel] < 0xFFFFU) {
			no_feedback_ticks[wheel]++;
		}
	} else {
		no_feedback_ticks[wheel] = 0U;
	}
	speed_error[wheel] = target - speed_feedback[wheel];
	speed_error[wheel] = Speed_LimitFloat(speed_error[wheel], -speed_err_max, speed_err_max);

	speed_integral[wheel] += ki * speed_error[wheel];
	speed_integral[wheel] = Speed_LimitFloat(speed_integral[wheel], -speed_integral_max, speed_integral_max);
	/* Encoder disconnect safety: do not let the integral drive a wheel to full PWM
	 * when a non-zero target has no measured feedback. */
	if (no_feedback_ticks[wheel] >= feedback_loss_limit) {
		speed_integral[wheel] = 0.0f;
		speed_output[wheel] = Speed_LimitFloat(speed_output[wheel],
			-(float)feedback_loss_output, feedback_loss_output);
	}
	add_limit[wheel] = ki * speed_error[wheel] + kp * (speed_error[wheel] - speed_error_last[wheel]);
	add_limit[wheel] = Speed_LimitFloat(add_limit[wheel], -SPEED_OUTPUT_STEP_MAX, SPEED_OUTPUT_STEP_MAX);

	if (Speed_AbsFloat(add_limit[wheel]) > SPEED_OUTPUT_STEP_MIN) {
		speed_output[wheel] += add_limit[wheel];
	}

	speed_output[wheel] = Speed_LimitFloat(speed_output[wheel], -(float)motor_max_default, (float)motor_max_default);
	if (no_feedback_ticks[wheel] >= feedback_loss_limit) {
		speed_output[wheel] = Speed_LimitFloat(speed_output[wheel],
			-(float)feedback_loss_output, feedback_loss_output);
	}

	if((target > 0.0f) && (speed_output[wheel] < 0.0f)) {
		speed_output[wheel] = 0.0f;
		speed_integral[wheel] = 0.0f;
	} else if((target < 0.0f) && (speed_output[wheel] > 0.0f)) {
		speed_output[wheel] = 0.0f;
		speed_integral[wheel] = 0.0f;
	}

	speed_error_last[wheel] = speed_error[wheel];
}

void speed_control(void)
{
	/* 2WD + caster: front wheels removed; run only rear (LR/RR) speed PID */
	speed_control_one(WHEEL_LR, v_target_l * MOTOR_SPEED_SCALE, speed_kp_l, speed_ki_l);
	speed_control_one(WHEEL_RR, v_target_r * MOTOR_SPEED_SCALE, speed_kp_r, speed_ki_r);
}
void position_control(void)	//λ�û�����
{
	static float err_l,err_last_l,err_r,err_last_r,err_sum_l,err_sum_r;
	
	position_feedback[0] = distance_l;
	err_l = position_error[0] = p_target_l- position_feedback[0];
	
	if(ABS(err_l) < 0.8)
	{
		position_output[0] = 0;
	}
	else
	{	
		err_sum_l  += err_l;
		err_sum_l = Xianfu_float(err_sum_l,60);	//�����޷�
		position_output[0] = position_kp*err_l + position_ki*err_sum_l + position_kd*(err_l-err_last_l);	//�����޷�
		if(ABS(err_l)<4 && ABS(err_l)>0.8)
		{
			position_output[0] =  (position_output[0]/ABS(position_output[0]))*10 + position_output[0];
		}		
		err_last_l = err_l;
		
		position_output[0] = Xianfu_float(position_output[0],30);	//λ�û�����޷�?
	}
		v_target_l = position_output[0];

	
	position_feedback[1] = distance_r;
	err_r = position_error[1] = p_target_r- position_feedback[1];
	if(ABS(err_r) < 0.8)
	{
		position_output[1] = 0;
	}
	else
	{
		err_sum_r  += err_r;
		err_sum_r = Xianfu_float(err_sum_r,60);	//�����޷�
		position_output[1] = position_kp*err_r + position_ki*err_sum_r + position_kd*(err_r - err_last_r);	//�����޷�
		if(ABS(err_r)<4 && ABS(err_r)>0.8)
		{
			position_output[1] =  (position_output[1]/ABS(position_output[1]))*10 + position_output[1];
		}
		err_last_r = err_r;
		position_output[1] = Xianfu_float(position_output[1],30);	//λ�û�����޷�?
	}
		v_target_r = position_output[1];

}


void Yaw_control(float target)
{
	static float err,err_last,err_sum;
	yaw_feedback  = angle.z;
  err = target - yaw_feedback;	
	if(err >= 180)
	{
		err = err - 360; 
	}
	else if(err <= (-180))
	{
		err = err + 360; 		
	}
	if(ABS(err)<2)
	{
		yaw_out[1] = 0;
		yaw_out[0] = 0;
	}
	else
	{
		err_sum += err;
		err_sum = Xianfu_float(err_sum,400);
		yaw_out[0] = yaw_kp*err + yaw_ki*err_sum + yaw_kd*(err - err_last);  
		if(ABS(err)<5 && ABS(err)>1)
		{
			yaw_out[0] = (yaw_out[0]/ABS(yaw_out[0]))*10 + yaw_out[0];
		}
		yaw_out[0] = -Xianfu_float(yaw_out[0],60);
		yaw_out[1] = -yaw_out[0];
	  err_last = err;		
	}
	
	v_target_l = yaw_out[0];
	v_target_r = yaw_out[1];
}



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

#define GRAY_2WD_LEGACY_KP             3.2f
#define GRAY_2WD_LEGACY_KD             0.10f
#define GRAY_2WD_LEGACY_FILTER_ALPHA   0.18f
#define GRAY_2WD_LEGACY_LIMIT         12.0f
#define GRAY_2WD_LEGACY_STEP           1.1f
#define GRAY_2WD_CENTER_DEADBAND       0.20f   /* 8ch: bit4/bit5 straddle center */
#define GRAY_2WD_POSITION_DEADBAND     0.12f

/* 8ch array: centered means either of the two middle sensors sees the line. */
static uint8_t Gray_CenterOn(void)
{
	return (gray_state.gray.bit4 || gray_state.gray.bit5) ? 1U : 0U;
}

/* 8-channel line position, bit1..bit8 = left..right. */
static uint8_t Gray_DistancePosition2WD(float *position)
{
	float   sum = 0.0f;
	uint8_t cnt = 0;

	if(gray_state.gray.bit1) { sum += -3.5f; cnt++; }
	if(gray_state.gray.bit2) { sum += -2.5f; cnt++; }
	if(gray_state.gray.bit3) { sum += -1.5f; cnt++; }
	if(gray_state.gray.bit4) { sum += -0.5f; cnt++; }
	if(gray_state.gray.bit5) { sum +=  0.5f; cnt++; }
	if(gray_state.gray.bit6) { sum +=  1.5f; cnt++; }
	if(gray_state.gray.bit7) { sum +=  2.5f; cnt++; }
	if(gray_state.gray.bit8) { sum +=  3.5f; cnt++; }

	if(cnt == 0U) {
		return 0U;
	}

	*position = sum / (float)cnt;
	return 1U;
}
void gray_turn_control_200hz(float *output)//200HZ=5ms
{
	static float pos_filt_2wd = 0.0f;
	static float pos_last_2wd = 0.0f;
	static float steer_last_2wd = 0.0f;
	float pos_2wd;
	float steer_2wd;
	float delta_2wd;

	if(Gray_DistancePosition2WD(&pos_2wd) == 0U) {
		pos_2wd = pos_last_2wd;
	}
	if(Gray_CenterOn() && Speed_AbsFloat(pos_2wd) <= GRAY_2WD_CENTER_DEADBAND) {
		pos_2wd = 0.0f;
	} else if(Speed_AbsFloat(pos_2wd) <= GRAY_2WD_POSITION_DEADBAND) {
		pos_2wd = 0.0f;
	}

	pos_filt_2wd += GRAY_2WD_LEGACY_FILTER_ALPHA * (pos_2wd - pos_filt_2wd);
	steer_2wd = GRAY_2WD_LEGACY_KP * pos_filt_2wd + GRAY_2WD_LEGACY_KD * (pos_filt_2wd - pos_last_2wd);
	pos_last_2wd = pos_filt_2wd;
	steer_2wd = Xianfu_float(steer_2wd, GRAY_2WD_LEGACY_LIMIT);

	delta_2wd = steer_2wd - steer_last_2wd;
	delta_2wd = Xianfu_float(delta_2wd, GRAY_2WD_LEGACY_STEP);
	steer_last_2wd += delta_2wd;

	turn_output = steer_last_2wd;
	*output = turn_output;
	return;

	float kp,kd;
	
	
	if(task_num < 4)
	{
			kp = turn_kp_L;
			kd = turn_kd_L;			

	}
	else
	{
			
			kp = turn_kp;
			kd = turn_kd;	
	}
		float a = 1 + turn_theta * ABS(gray_status)/15;
		kp *= a;

	
		pid_control_init(&seektrack_ctrl[0],	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
										kp,
										0,
										kd,
										10,
										0,
										90,
										1,
										0,0,
										6);

	turn_output_last=turn_output;

	seektrack_ctrl[0].expect=0;	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	seektrack_ctrl[0].feedback=-gray_status;	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	pid_control_run(&seektrack_ctrl[0]);	//ѭ����������0Ϊ�Ҷȣ�1ΪOpenMV
	turn_output=seektrack_ctrl[0].output;


//	if(turn_output<0) turn_output-=steer_deadzone;

	turn_output=Xianfu_float(turn_output,70);	//ת�����������ϴ����?
	
	*output=0.75f*turn_output+0.25f*turn_output_last;	//ת�����������ϴ����?
}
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


static float Speed_OutputWithDeadzone(float output)
{
	if (output > 0.0f) {
		output += SPEED_PWM_DEADZONE;
	} else if (output < 0.0f) {
		output -= SPEED_PWM_DEADZONE;
	}
	return Speed_LimitFloat(output, -(float)motor_max_default, (float)motor_max_default);
}

static uint16_t Speed_OutputToCompare(float output)
{
	float pwm = Speed_AbsFloat(output);

	if (pwm > 99.0f) {
		pwm = 99.0f;
	}
	return (uint16_t)(99U - (uint16_t)pwm);
}

static void Speed_StopAllMotors(void)
{
	AIN1_OUT(0);
	AIN2_OUT(0);
	BIN1_OUT(0);
	BIN2_OUT(0);

	/* 2WD + caster: only LR/RR exist; stop only rear channels */
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_0_INDEX);
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, 99U, DL_TIMER_CC_1_INDEX);
}

void nmotor_output(void)
{
	uint8_t i;
	float lr_pwm;
	float rr_pwm;

	if(Flag.Start_Car == 1)
	{
		/* 2WD + caster: only LR/RR driven; LF/RF removed */
		lr_pwm = Speed_OutputWithDeadzone(speed_output[WHEEL_LR]) * MOTOR_LEFT_OUTPUT_SCALE;
		rr_pwm = Speed_OutputWithDeadzone(speed_output[WHEEL_RR]) * MOTOR_RIGHT_OUTPUT_SCALE;

		left_pwm = lr_pwm;
		right_pwm = rr_pwm;

		/* Physical wiring: MotorC/BIN/CC0 = left wheel, MotorD/AIN/CC1 = right wheel. */
		if(left_pwm >= 0.0f) {
			BIN1_OUT(1);
			BIN2_OUT(0);
		} else {
			BIN1_OUT(0);
			BIN2_OUT(1);
		}

		if(right_pwm >= 0.0f) {
			AIN1_OUT(1);
			AIN2_OUT(0);
		} else {
			AIN1_OUT(0);
			AIN2_OUT(1);
		}

		DL_TimerG_setCaptureCompareValue(PWM_1_INST, Speed_OutputToCompare(lr_pwm), DL_TIMER_CC_0_INDEX);
		DL_TimerG_setCaptureCompareValue(PWM_1_INST, Speed_OutputToCompare(rr_pwm), DL_TIMER_CC_1_INDEX);
	}
	else
	{
		for (i = 0; i < WHEEL_NUM; i++) {
			speed_output[i] = 0.0f;
			speed_error_last[i] = 0.0f;
		}
		left_pwm = 0.0f;
		right_pwm = 0.0f;
		Speed_StopAllMotors();
	}
}
#define distance 25
uint16_t gray_cnt = 0;

float tar_theta_limit = 15.0f,sleep_time = 30.f;
static uint8_t Start_duty3_3_cnt = 0;
float yaw_angle = 0;

#define TASK_MODE2_STRAIGHT_SPEED_CMPS  20.0f
#define TASK_MODE2_YAW_CORR_SCALE        0.60f
#define TASK_MODE2_YAW_CORR_LIMIT_CMPS   3.0f
#define TASK_MODE2_C_EXIT_TARGET_DEG   193.0f
#define TASK_MODE2_C_EXIT_YAW_TOL_DEG    4.0f
#define TASK_MODE2_C_EXIT_YAW_STABLE_TICKS 8U
#define TASK_MODE2_C_EXIT_YAW_KP_CMPS    0.25f
#define TASK_MODE2_C_EXIT_TURN_MIN_CMPS  6.0f
#define TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS 14.0f
#define TASK_MODE2_C_EXIT_TURN_TIMEOUT_TICKS 260U
#define TASK_MODE2_CD_RIGHT_TURN_ENTER_COUNT 5U
#define TASK_MODE2_CD_RIGHT_TURN_EXIT_COUNT  3U
#define TASK_MODE2_CD_RIGHT_TURN_CMPS        8.0f
#define TASK_MODE2_TURN_FORWARD_BIAS_CMPS   12.0f
#define TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS 220U
#define TASK_MODE2_D_WAIT_TICKS             45U

/* 2024����1/2/3����������ֱ�ߺͰ�Բ�������������У�ģʽ3������ת45�ȡ� */
#define TASK_STRAIGHT_SPEED_CMPS        20.0f   //ֱ���ٶ�cm/s(ģʽ1/2,Խ��Խ��)
#define TASK_POINT_WAIT_TICKS           30U   //����ͣ��ʱ��(��,200��=1��)
#define TASK_LINE_STOP_CONFIRM_TICKS      3U   //�Ҷ��е��ߵ�ȷ������(��һ�������󴥷�)
#define TASK_GRAY_ACTIVE_MASK         0x00FFU   /* Ganwei 8ch line sensors: bit1..bit8 (state bits 0..7) */
/* [opt4] Mode3 start orientation: the rules let you choose the start direction per test, so
   place the car at A already facing C and skip the unreliable startup pivot.
   1 = skip (place facing C); 0 = keep the original ~35deg gyro turn.
   Mode4 (task_num==4) ALWAYS keeps the turn - it needs to re-aim at C between its 4 laps. */
#define MODE3_SKIP_START_TURN            1
#define TASK_MODE3_START_TURN_REAL_DEG   34.0f   //ģʽ3��ת�Ƕ�(��),Ҫת���ٸ����?
#define TASK_MODE3_MID_TURN_REAL_DEG     34.0f   /* mid-turn: 35deg LEFT (re-aim B->D) */
#define TASK_MODE3_START_TURN_DEG        (TASK_MODE3_START_TURN_REAL_DEG * MODE3_GYRO_DISPLAY_SCALE)   //�Զ���(=���нǶ�x��������),�����ֵ�
#define TASK_MODE3_START_TURN_TOL_DEG     4.0f   //��ת��λ�ݲ�(��),ԽСԽ׼������ͣ����
#define TASK_MODE3_TURN_STABLE_TICKS       30U   //ת��ԭ����һ�ȵĵȴ�����
#define TASK_MODE3_TURN_LEFT_CMPS        32.0f   //��ת-������cm/s(��=ǰ��;�����Ҹ�=������ת)
#define TASK_MODE3_TURN_RIGHT_CMPS      -24.0f   //��ת-������(��=��ת;��СԽ��תԽ�����Խ��?
#define TASK_MODE3_TURN_TIMEOUT_TICKS    300U   /* safety: turn max ~3s(10ms/tick); never spin forever if gyro misreads */   //��ת��ʱ����(����ʧ��Ҳ����һֱת;200��=1��)
#define TASK_MODE3_MID_TURN_DEG          (TASK_MODE3_MID_TURN_REAL_DEG * MODE3_GYRO_DISPLAY_SCALE)   //�Զ���,�����ֵ�
#define TASK_MODE3_MID_TURN_LEFT_CMPS     14.0f   //��;ת-������(��=��ת;������=������ת)
#define TASK_MODE3_MID_TURN_RIGHT_CMPS    40.0f   //��;ת-������(��=ǰ��)
#define TASK_MODE3_MID_TURN_TIMEOUT_TICKS 390U   /* [opt5] was 390: give the bigger 80deg mid-turn time to finish before timing out */
#define TASK_MODE3_STRAIGHT_TIMEOUT_TICKS 1000U   /* [opt5] was 380(=1.9s/57cm): the A->C & B->D diagonals are ~128cm(=4.3s@30cm/s), so 380 cut the straight off at 57cm and it never reached the next point */
#define TASK_MODE3_DIAG_DISTANCE_CM      115.0f   /* [opt5] diagonal is ~128cm -> if no arc line is caught by 120cm we're at the vertex: end the straight and let the entry-turn hunt the arc there */
#define TASK_MODE3_DIAG_SPEED_CMPS        24.0f   /* Mode3 diagonal speed: lower = more time to react when gray sees the arc */
#define TASK_MODE3_DIAG_ARC_CONFIRM_TICKS   2U    /* handoff debounce: the wide 12-ch array must see the arc this many 5ms ticks before the diagonal hands off (rejects a stray pixel) */
#define TASK_MODE3_ENTRY_MIN_TICKS          0U
#define TASK_MODE3_ENTRY_CONFIRM_TICKS      3U
#define TASK_MODE3_ENTRY_TIMEOUT_TICKS    300U
#define TASK_MODE3_ENTRY_LEFT_L_CMPS      10.0f
#define TASK_MODE3_ENTRY_LEFT_R_CMPS      36.0f
#define TASK_MODE3_ENTRY_RIGHT_L_CMPS     36.0f
#define TASK_MODE3_ENTRY_RIGHT_R_CMPS     10.0f
#define TASK_MODE3_ENTRY_CENTER_SPEED_CMPS 13.0f
#define TASK_MODE3_ENTRY_SETTLE_TICKS     0U     /* no stop: start the entry turn as soon as the diagonal sees the line */
#define TASK_MODE3_LEFT_STEER_GAIN        1.6f   /* 1st LEFT arc: raise if it drifts out and cannot pull left */
#define TASK_MODE3_RIGHT_STEER_GAIN       1.0f   /* 2nd RIGHT arc: raise only if right pull-back is weak */
#define TASK_MODE3_LINE_FOLLOW_MIN_TICKS 160U
#define TASK_MODE3_ARC_MIN_TURN_DEG     120.0f   /* [opt7] gyro turn that must accumulate before "line lost" may end the arc. The semicircle is a ~180deg turn; the gyro is immune to wheel slip / inner-wheel reverse (which made the old odometry "distance" guard under-read, so the car overshot the vertex). Prevents premature exit AND fires right at B/A. */
#define TASK_MODE3_LINE_LOST_TICKS        30U    /* [opt7] 150ms all-sensors-lost to confirm exit (was 50=250ms). Lower = crisper stop/turn at the vertex; the turn-angle guard above already blocks false early exits */
#define TASK_MODE3_LINE_LOST_FALLBACK_TICKS 120U /* fallback: if the ~180deg arc-turn guard hasn't been met yet but all 12 sensors stay dark this long (~0.6s), end the arc anyway so it can never hang */
#define TASK_M1_YAW_DEADBAND_DEG          2.0f
#define TASK_M1_YAW_FILTER_MAX_DEG       15.0f
#define TASK_M1_YAW_JUMP_MAX_DEG          6.0f
#define TASK_M1_YAW_FILTER_ALPHA          0.25f
#define TASK_M1_YAW_KP_CMPS               0.45f
#define TASK_M1_YAW_CORR_LIMIT_CMPS       3.0f

/* ===== Mode-3 line-follow params: fully separate from Mode 2 (tune freely, no Mode2 impact) ===== */
/* Steering (used by Gray_LineSteer_M3); seeded from the stable Mode2 numbers. */
#define TASK_MODE3_ARC_KP              4.0f    /* steer gain per position unit */
#define TASK_MODE3_ARC_KD              0.10f   /* derivative damping on filtered position */
#define TASK_MODE3_ARC_FILTER_ALPHA    0.40f  /* position low-pass 0..1 */
#define TASK_MODE3_ARC_STEER_STEP      4.0f   /* per-tick steer slew limit (cm/s) */
#define TASK_MODE3_ARC_LIMIT          26.0f   /* max |steer| (cm/s) */
#define TASK_MODE3_ARC_DEADBAND        0.0f  /* |pos| below this -> 0 */
#define TASK_MODE3_ARC_CENTER_DEADBAND 0.15f  /* center sensor hit + |pos| below this -> 0 */
#define TASK_MODE3_ARC_SIGN_LEFT     (-1.0f)  /* C->B left set has inverted slope -> negate to steer TOWARD the line. Flip to +1 if it tracks backward. */
#define TASK_MODE3_ARC_SIGN_RIGHT     (1.0f)  /* D->A right set is standard slope */
/* Follower (used by TaskStage_RunMode3Arc). */
#define TASK_MODE3_ARC_SPEED          13.0f   /* arc forward speed (cm/s) */
#define TASK_MODE3_ARC_MIN_CMPS        5.0f   /* per-wheel clamp low */
#define TASK_MODE3_ARC_MAX_CMPS       36.0f   /* per-wheel clamp high */
#define TASK_MODE3_ARC_MIN_SPEED_CMPS 9.0f   /* base-speed floor when steering hard */
#define TASK_MODE3_ARC_SPEED_STEP      0.35f  /* base-speed slew per tick */
#define TASK_MODE3_ARC_TARGET_STEP     3.0f  /* per-wheel target slew per tick */
/* Diagonal A->C / B->D (Mode1/2 yaw-hold method, Mode-3 knobs). */
#define TASK_MODE3_DIAG_YAW_SCALE      0.70f  /* scale on TaskStage_Mode1YawCorrection() output */
#define TASK_MODE3_DIAG_YAW_LIMIT      6.0f   /* clamp on the scaled yaw correction (cm/s) */
#define TASK_MODE3_DIAG_MIN_TICKS     100U    /* ignore the arc for the first ~0.5s of the diagonal */
/* Mid-turn aim (B->D) by ABSOLUTE heading off the run-start ref (mode3_ac_yaw = A->C heading),
   so it is repeatable run-to-run instead of a fixed angle from the variable C->B arc exit. */
#define TASK_MODE3_BD_TARGET_OFFSET_DEG 247.0f /* CALIBRATE: target B->D heading = mode3_ac_yaw + this. Bigger = aim more toward the turn side. If it over/under-rotates, adjust; try negative if it spins the long way. */
#define TASK_MODE3_BD_TURN_SIGN        (1.0f)  /* flip to -1 if the mid-turn rotates the WRONG way (gyro sign) */
/* B->D straight holds the SAME absolute heading with a gentle (Mode2-like) gain so it does NOT sway
   after the mid-turn. Separate from the A->C diagonal knobs (TASK_MODE3_DIAG_YAW_*). */
#define TASK_MODE3_BD_YAW_SCALE        0.55f  /* B->D heading-hold strength (lower = gentler/less sway) */
#define TASK_MODE3_BD_YAW_LIMIT        4.0f   /* B->D heading-hold max correction (cm/s) */
/* Arc "catch" phase: first ticks after entering an arc run at a low speed so the follower can pivot
   ONTO the line instead of slicing straight across it (fixes "scans line then drives out"). */
#define TASK_MODE3_ARC_CATCH_SPEED    5.0f   /* low speed while catching the arc (cm/s) */
#define TASK_MODE3_ARC_CATCH_TICKS      40U   /* keep the catch speed this many 5ms ticks (~0.2s); 0 = off */

#define TASK_MODE4_TOTAL_LAPS             4U     /* 模式4总圈数，到这个圈数后停车 */
#define MODE4_SKIP_START_TURN             1      /* 1=第一次启动不先转向，只锁定当前车头方向作为A->C方向 */
#define TASK_MODE4_GYRO_DISPLAY_SCALE     1.0f   /* 陀螺仪角度换算比例，正常不用改 */
#define TASK_MODE4_START_TURN_REAL_DEG   34.0f   /* 备用起步转向角度，MODE4_SKIP_START_TURN=0时才会用 */
#define TASK_MODE4_MID_TURN_REAL_DEG     34.0f   /* 备用中间转向角度，目前中间转向主要用绝对角度 */
#define TASK_MODE4_START_TURN_DEG        (TASK_MODE4_START_TURN_REAL_DEG * TASK_MODE4_GYRO_DISPLAY_SCALE) /* 起步转向目标角度 */
#define TASK_MODE4_START_TURN_TOL_DEG     2.0f   /* 回到A后重新对准初始方向的允许误差，越小越准但越慢 */
#define TASK_MODE4_TURN_STABLE_TICKS      20U    /* 备用起步转向到位后的稳定等待，跳过起步转向时不用 */
#define TASK_MODE4_TURN_LEFT_CMPS        32.0f   /* 备用起步转向左轮速度，跳过起步转向时不用 */
#define TASK_MODE4_TURN_RIGHT_CMPS      -24.0f   /* 备用起步转向右轮速度，跳过起步转向时不用 */
#define TASK_MODE4_TURN_TIMEOUT_TICKS    300U    /* 备用起步转向超时保护 */
#define TASK_MODE4_REAIM_TARGET_OFFSET_DEG 1.0f  /* 回A后下一圈A->C方向补偿角。若下一圈整体往右偏，先�?2.0f；若更偏就改-2.0f */
#define TASK_MODE4_REAIM_LEFT_CMPS       12.0f   /* 跑完一圈回到A后，转回初始A->C方向时的左轮速度，偏航冲过头就降�?*/
#define TASK_MODE4_REAIM_RIGHT_CMPS      32.0f   /* 跑完一圈回到A后，转回初始A->C方向时的右轮速度，偏航冲过头就降�?*/
#define TASK_MODE4_REAIM_TURN_SIGN       (1.0f)  /* 回A后回正方向符号，转反就改�?1.0f */
#define TASK_MODE4_REAIM_TIMEOUT_TICKS   390U    /* 回A后回正方向的超时保护 */
#define TASK_MODE4_MID_TURN_DEG          (TASK_MODE4_MID_TURN_REAL_DEG * TASK_MODE4_GYRO_DISPLAY_SCALE) /* 备用中间转向目标角度 */
#define TASK_MODE4_MID_TURN_LEFT_CMPS    14.0f   /* B点中间转向时的左轮速度 */
#define TASK_MODE4_MID_TURN_RIGHT_CMPS   40.0f   /* B点中间转向时的右轮速度 */
#define TASK_MODE4_MID_TURN_TIMEOUT_TICKS 390U   /* B点中间转向超时保�?*/
#define TASK_MODE4_DIAG_SPEED_CMPS       24.0f   /* A->C和B->D斜线直行速度，越大越快但越容易扫过线 */
#define TASK_MODE4_DIAG_DISTANCE_CM     115.0f   /* 斜线没扫到线时的距离兜底，防止一直直�?*/
#define TASK_MODE4_STRAIGHT_TIMEOUT_TICKS 1000U  /* 斜线没扫到线时的时间兜底 */
#define TASK_MODE4_DIAG_MIN_TICKS       100U     /* 斜线开始后多少拍内忽略灰度线，防止刚出发误触发 */
#define TASK_MODE4_DIAG_ARC_CONFIRM_TICKS 2U     /* 斜线扫到线后需要连续确认的拍数，越大越抗干扰但反应更慢 */
#define TASK_MODE4_DIAG_YAW_SCALE         0.70f  /* A->C斜线航向修正强度，越大越用力修正 */
#define TASK_MODE4_DIAG_YAW_LIMIT         6.0f   /* A->C斜线航向修正最大差�?*/
#define TASK_MODE4_BD_TARGET_OFFSET_DEG 247.0f   /* B->D方向相对初始A->C方向的目标角度偏�?*/
#define TASK_MODE4_BD_TURN_SIGN          (1.0f)  /* B点中间转向方向符号，转反就改�?1.0f */
#define TASK_MODE4_BD_YAW_SCALE           0.55f  /* B->D斜线航向修正强度 */
#define TASK_MODE4_BD_YAW_LIMIT           4.0f   /* B->D斜线航向修正最大差�?*/
#define TASK_MODE4_ENTRY_MIN_TICKS        0U     /* 扫到线后入弧阶段最少运行拍�?*/
#define TASK_MODE4_ENTRY_CONFIRM_TICKS    3U     /* 入弧时中心灰度确认拍数，越大越稳但交接更�?*/
#define TASK_MODE4_ENTRY_TIMEOUT_TICKS  300U     /* 入弧阶段超时保护，防止找不到中心线卡�?*/
#define TASK_MODE4_ENTRY_LEFT_L_CMPS     10.0f   /* A->C扫到C线后的入左弧左轮速度，想踩线后更慢就先降这里 */
#define TASK_MODE4_ENTRY_LEFT_R_CMPS     30.0f   /* A->C扫到C线后的入左弧右轮速度，右轮越大入左弧越�?*/
#define TASK_MODE4_ENTRY_RIGHT_L_CMPS    30.0f   /* B->D扫到D线后的入右弧左轮速度，左轮越大入右弧越�?*/
#define TASK_MODE4_ENTRY_RIGHT_R_CMPS    10.0f   /* B->D扫到D线后的入右弧右轮速度，想踩线后更慢就先降这里 */
#define TASK_MODE4_ENTRY_CENTER_SPEED_CMPS 13.0f /* 入弧阶段已经看到线时的基础循迹速度 */
#define TASK_MODE4_ENTRY_SETTLE_TICKS    0U      /* 入弧前停车等待拍数，0表示不停顿直接衔�?*/
#define TASK_MODE4_LEFT_STEER_GAIN       1.6f    /* 左半圆拉线增益，出左弧外侧就加大，抖动就减小 */
#define TASK_MODE4_RIGHT_STEER_GAIN      1.0f    /* 右半圆拉线增益，出右弧外侧就加大，抖动就减小 */
#define TASK_MODE4_LINE_CENTER_ARM_TICKS 3U      /* 循迹中中心灰度确认拍数，确认后才允许用丢线结束弧�?*/
#define TASK_MODE4_LINE_FOLLOW_MIN_TICKS 160U    /* 循迹最少运行拍数，太小会提前结束，太大可能过点 */
#define TASK_MODE4_ARC_MIN_TURN_DEG    120.0f    /* 半圆循迹至少转过的角度，防止刚丢线就结束 */
#define TASK_MODE4_LINE_LOST_TICKS       30U     /* 满足转角后连续丢线多少拍认为到达B/A�?*/
#define TASK_MODE4_LINE_LOST_FALLBACK_TICKS 120U /* 转角不足时的长丢线兜底，防止卡死 */
#define TASK_MODE4_ARC_KP                3.8f    /* 循迹比例增益：左右晃先降低，贴线不够再小幅加 */
#define TASK_MODE4_ARC_KD                0.18f   /* 循迹阻尼：左右晃就加大，能压住来回摆 */
#define TASK_MODE4_ARC_FILTER_ALPHA      0.35f   /* 灰度位置滤波：越小越平滑，速度高时建议低一�?*/
#define TASK_MODE4_ARC_STEER_STEP        2.5f    /* 每拍转向变化限幅：越小越丝滑，过小会跟线�?*/
#define TASK_MODE4_ARC_LIMIT            26.0f    /* 循迹最大转向差�?*/
#define TASK_MODE4_ARC_DEADBAND          0.15f   /* 普通偏差死区：太大会漂出去才修，太小会追噪�?*/
#define TASK_MODE4_ARC_CENTER_DEADBAND   0.55f   /* 中心灰度死区：中心传感器压线时不要左右乱�?*/
#define TASK_MODE4_ARC_SIGN_LEFT       (-1.0f)   /* 左半圆循迹方向符号，越走越偏就改�?.0f */
#define TASK_MODE4_ARC_SIGN_RIGHT        1.0f    /* 右半圆循迹方向符号，越走越偏就改�?1.0f */
#define TASK_MODE4_ARC_SPEED            15.0f    /* 半圆循迹正常基础速度，想整圈更快主要加这�?*/
#define TASK_MODE4_ARC_MIN_CMPS          5.0f    /* 循迹单轮最低速度限制 */
#define TASK_MODE4_ARC_MAX_CMPS         36.0f    /* 循迹单轮最高速度限制 */
#define TASK_MODE4_ARC_MIN_SPEED_CMPS   10.0f    /* 转向很大时允许降到的最低基础速度 */
#define TASK_MODE4_ARC_SPEED_STEP        0.35f   /* 循迹基础速度每拍变化量，越小加减速越�?*/
#define TASK_MODE4_ARC_TARGET_STEP       2.5f    /* 左右轮目标速度每拍变化量：越小越丝�?*/
#define TASK_MODE4_ARC_CATCH_SPEED       2.0f    /* 正式进入半圆循迹后的低速咬线速度，扫到线后冲出去就降这里或加长时�?*/
#define TASK_MODE4_ARC_CATCH_TICKS       40U     /* 低速咬线持续拍数，40拍约0.2秒，扫线后不稳就加大 */
#define TASK_MODE4_YAW_DEADBAND_DEG      2.0f    /* 直线航向误差死区，小误差不修�?*/
#define TASK_MODE4_YAW_FILTER_MAX_DEG   15.0f    /* 航向异常大跳变过滤阈�?*/
#define TASK_MODE4_YAW_JUMP_MAX_DEG      6.0f    /* 单次航向跳变过滤阈�?*/
#define TASK_MODE4_YAW_FILTER_ALPHA      0.25f   /* 航向误差滤波系数，越小越平滑 */
#define TASK_MODE4_YAW_KP_CMPS           1.2f    /* 直线航向修正比例，越大修正越�?*/
#define TASK_MODE4_YAW_CORR_LIMIT_CMPS   8.0f    /* 直线航向修正总限�?*/

#define TASK_STAGE_M1_AB                1U
#define TASK_STAGE_M2_AB                2U
#define TASK_STAGE_M2_WAIT_B            3U
#define TASK_STAGE_M2_BC_ARC            4U
#define TASK_STAGE_M2_C_PULLBACK        5U
#define TASK_STAGE_M2_CD                6U
#define TASK_STAGE_M2_WAIT_D            7U
#define TASK_STAGE_M2_DA_ARC            8U
#define TASK_STAGE_M3_START_TURN        9U
#define TASK_STAGE_M3_AC_STRAIGHT      10U
#define TASK_STAGE_M3_CB_LINE          11U
#define TASK_STAGE_M3_MID_TURN         12U
#define TASK_STAGE_M3_BD_STRAIGHT      13U
#define TASK_STAGE_M3_DA_LINE          14U
#define TASK_STAGE_M3_ENTRY_LEFT       15U
#define TASK_STAGE_M3_ENTRY_RIGHT      16U
#define TASK_STAGE_M4_START_TURN       17U
#define TASK_STAGE_M4_AC_STRAIGHT      18U
#define TASK_STAGE_M4_ENTRY_LEFT       19U
#define TASK_STAGE_M4_CB_LINE          20U
#define TASK_STAGE_M4_MID_TURN         21U
#define TASK_STAGE_M4_BD_STRAIGHT      22U
#define TASK_STAGE_M4_DA_LINE          23U

static uint8_t task_stage_id = 0;
static uint16_t task_stage_wait_ticks = 0;
static uint16_t task_stage_line_ticks = 0;
static uint16_t task_stage_lost_ticks = 0;
static float task_stage_start_distance = 0.0f;
static float task_stage_start_yaw = 0.0f;
static uint16_t task_stage_turn_ticks = 0;
volatile uint8_t mode3_straight_found_line = 0;
volatile uint8_t mode4_straight_found_line = 0;
static float task_m1_yaw_filtered = 0.0f;
static float task_m1_yaw_last_valid = 0.0f;
static uint8_t task_m1_yaw_valid = 0;
static float task_m4_yaw_filtered = 0.0f;
static float task_m4_yaw_last_valid = 0.0f;
static uint8_t task_m4_yaw_valid = 0;
static float mode2_start_yaw = 0.0f;
static uint8_t mode2_start_yaw_valid = 0;
static uint8_t mode2_cd_right_turn_active = 0;

void TaskStage_Reset(void)
{
	 task_stage_id = 0;
	 task_stage_wait_ticks = 0;
	 task_stage_line_ticks = 0;
	 task_stage_lost_ticks = 0;
	 task_stage_start_distance = distance_inter;
	 task_stage_start_yaw = angle.z;
		task_stage_turn_ticks = 0;
	 mode4_straight_found_line = 0;
	 task_m4_yaw_filtered = 0.0f;
	 task_m4_yaw_last_valid = 0.0f;
	 task_m4_yaw_valid = 0;
	 mode2_start_yaw = 0.0f;
	 mode2_start_yaw_valid = 0;
	 mode2_cd_right_turn_active = 0;
}

static void TaskStage_Begin(uint8_t id)
{
	if (task_stage_id != id) {
		task_stage_id = id;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
		task_stage_start_distance = distance_inter;
		task_stage_start_yaw = angle.z;
		task_stage_turn_ticks = 0;
		gray_cnt = 0;
	}
}

static float TaskStage_Distance(void)
{
	return Speed_AbsFloat(distance_inter - task_stage_start_distance);
}

static float TaskStage_AngleDelta(float now_yaw, float start_yaw)
{
	float delta = now_yaw - start_yaw;

	while(delta > 180.0f) {
		delta -= 360.0f;
	}
	while(delta < -180.0f) {
		delta += 360.0f;
	}
	return delta;
}

static void TaskStage_StopTargets(void)
{
	v_target_l = 0.0f;
	v_target_r = 0.0f;
	speed_setup = 0.0f;
}

/* ������·�Ҷ�ͬʱΪ����ʱ����Ϊֱ�߶������յ���ߡ�?*/
/* TaskStage_TwoAdjacentGrayOn removed: no longer needed. */

/* �𲽺��Ⱥ���һС�ξ��룬�ٶ��յ����������ȷ�ϣ���ֹ�󴥷���?*/
/* TaskStage_LineStopDetected removed: the straight now ends on the gray-line handover. */

static uint8_t TaskStage_GrayLineLost(void)
{
	return ((gray_state.state & TASK_GRAY_ACTIVE_MASK) == 0U) ? 1U : 0U;
}

/* ÿ���ؼ������ʱͳһͣ����������������ʾ��?*/
static void TaskStage_FinishPoint(uint8_t *start_flag, uint8_t *success_flag)
{
	TaskStage_StopTargets();
	Flag.Start_Car = 0;
	Flag.beep_on = 1;
	hal_BeepON();
	RGB_Blue_open();
	*start_flag = 0;
	*success_flag = 1;
	task_stage_id = 0;
	task_stage_wait_ticks = 0;
	task_stage_line_ticks = 0;
	task_stage_lost_ticks = 0;
}

static void TaskStage_FinishHandoff(uint8_t *start_flag, uint8_t *success_flag)
{
	*start_flag = 0;
	*success_flag = 1;
	task_stage_id = 0;
	task_stage_wait_ticks = 0;
	task_stage_line_ticks = 0;
	task_stage_lost_ticks = 0;
}

static void TaskStage_FinishStopHandoff(uint8_t *start_flag, uint8_t *success_flag)
{
	TaskStage_StopTargets();
	Flag.Start_Car = 0;
	*start_flag = 0;
	*success_flag = 1;
	task_stage_id = 0;
	task_stage_wait_ticks = 0;
	task_stage_line_ticks = 0;
	task_stage_lost_ticks = 0;
}

static void TaskStage_RunMode3StartTurn(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float turned_angle;

#if MODE3_SKIP_START_TURN
	/* [opt4] Mode3 only: car is placed at A already facing C, so skip the startup pivot -
	   lock the current heading as the A->C reference and advance immediately. Mode4 keeps it. */
	if(task_num == 3) {
		TaskStage_Begin(id);
		mode3_ac_yaw = angle.z;
		Start_duty3_3_cnt = Num2;
		gray_cnt = 0;
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
		return;
	}
#endif

	TaskStage_Begin(id);
	turned_angle = Speed_AbsFloat(TaskStage_AngleDelta(angle.z, task_stage_start_yaw));
	/* ʵ�⳵����ת45��ʱ��OLED�Ƕ�Լ�仯90�ȣ�������������ʾ�Ƕ��ж��� */
	L = TASK_MODE3_START_TURN_DEG - turned_angle;
	if(L < 0.0f) {
		L = 0.0f;
	}

	if(turned_angle < (TASK_MODE3_START_TURN_DEG - TASK_MODE3_START_TURN_TOL_DEG) && task_stage_turn_ticks < TASK_MODE3_TURN_TIMEOUT_TICKS) {
		task_stage_wait_ticks = 0;
		Flag.Start_Car = 1;
		v_target_l = TASK_MODE3_TURN_LEFT_CMPS;
		v_target_r = TASK_MODE3_TURN_RIGHT_CMPS;
		task_stage_turn_ticks++;
	} else {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		task_stage_wait_ticks++;
		if(task_stage_wait_ticks >= TASK_MODE3_TURN_STABLE_TICKS) {
			Start_duty3_3_cnt = Num2;
			mode3_ac_yaw = angle.z;   /* lock heading after the 45deg startup turn */
			gray_cnt = 0;
			*start_flag = 0;
			*success_flag = 1;
			task_stage_id = 0;
			task_stage_wait_ticks = 0;
			task_stage_line_ticks = 0;
			task_stage_lost_ticks = 0;
		}
	}
}

static void TaskStage_RunMode3MidTurn(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float target_yaw;
	float yaw_error;

	TaskStage_Begin(id);
	/* Aim B->D at an ABSOLUTE heading locked off the run start (mode3_ac_yaw), NOT a fixed angle from
	   the variable C->B arc exit -> repeatable. Turn the short way toward it; BD_TURN_SIGN fixes the
	   physical direction if the gyro sign is inverted. */
	target_yaw = mode3_ac_yaw + TASK_MODE3_BD_TARGET_OFFSET_DEG;
	yaw_error = TaskStage_AngleDelta(target_yaw, angle.z);
	L = Speed_AbsFloat(yaw_error);

	if(Speed_AbsFloat(yaw_error) > TASK_MODE3_START_TURN_TOL_DEG &&
	   task_stage_turn_ticks < TASK_MODE3_MID_TURN_TIMEOUT_TICKS) {
		Flag.Start_Car = 1;
		/* turn toward the target; direction by error sign (BD_TURN_SIGN flips it if the gyro is inverted).
		   No stabilize-wait below -> once within tolerance we hand straight off, so it can't hunt turn/stop. */
		if((yaw_error * TASK_MODE3_BD_TURN_SIGN) >= 0.0f) {
			v_target_l = TASK_MODE3_MID_TURN_LEFT_CMPS;
			v_target_r = TASK_MODE3_MID_TURN_RIGHT_CMPS;
		} else {
			v_target_l = TASK_MODE3_MID_TURN_RIGHT_CMPS;
			v_target_r = TASK_MODE3_MID_TURN_LEFT_CMPS;
		}
		task_stage_turn_ticks++;
	} else {
		/* reached (within tol) or timeout -> hand off; the B->D straight holds this same heading. */
		Start_duty3_3_cnt = Num2;
		gray_cnt = 0;
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
	}
}
/* ---- Mode 1/2 motion: open-space straight + gray line-follow, fully sensor-driven.
   No fixed distance anywhere: the straight ends on the arc line (>=2 adjacent sensors)
   or a 4s timeout; the line-follow ends when the line leaves all sensors. ---- */
/* NOTE: TIMG0 runs at 5ms/tick (200 ticks = 1 second), NOT 10ms as the old comment said. */
#define TASK_STRAIGHT_MIN_TICKS     100U    /* ignore the arc line for the first ~0.5s (clear the start) */
#define TASK_STRAIGHT_TIMEOUT_TICKS 400U    /* protection: ~4s then end the straight */
#define TASK_LINE_FOLLOW_SPEED      24.0f   /* arc line-follow forward speed (cm/s) */
#define TASK_LINE_FOLLOW_KP          1.0f   /* steer gain per sensor-position unit; FLIP SIGN if it leaves the line */
#define TASK_LINE_FOLLOW_LIMIT      16.7f   /* max steer (cm/s) */
#define TASK_LINE_FOLLOW_MIN_TICKS   40U    /* ignore "line lost" for the first ~0.2s after entering */
#define TASK_LINE_FOLLOW_LOST_TICKS  24U    /* line gone ~120ms (~3 complete 8ch frames) -> arc finished */
#define TASK_LINE_ALIGN_AFTER_TICKS 600U    /* ~3s into the ~4s arc (200 ticks/s) -> start the exit-align turn */
#define TASK_LINE_ALIGN_BIAS        6.7f   /* exit-align: left += bias, right -= bias (turn right to square up to the exit line) */

#undef TASK_LINE_FOLLOW_SPEED
#undef TASK_LINE_FOLLOW_KP
#undef TASK_LINE_FOLLOW_LIMIT
#define TASK_LINE_FOLLOW_SPEED      20.0f
#define TASK_LINE_FOLLOW_KP          2.4f   /* stronger edge correction: I1/I8 must pull the car back */
#define TASK_LINE_FOLLOW_LIMIT      12.0f   /* allow near-pivot differential at the outer sensors */
#define TASK_2WD_LINE_KD             0.30f  /* derivative damping; subtracted in Gray_LineSteer */
#define TASK_2WD_LINE_FILTER_ALPHA   0.22f  /* faster response when the line moves to I1/I8 */
#define TASK_2WD_LINE_STEER_STEP     0.9f   /* build corrective differential before the line is lost */
#define TASK_2WD_LINE_DEADBAND       0.12f
#define TASK_2WD_LINE_CENTER_DEADBAND 0.35f /* suppress small corrections near the center pair */
#define TASK_2WD_LINE_MIN_CMPS       5.0f
#define TASK_2WD_LINE_MAX_CMPS      36.0f
#define TASK_MODE2_RIGHT_STEER_GAIN   1.00f  /* keep full edge correction in both directions */
#define TASK_MODE2_LEFT_STEER_GAIN    1.00f
#define TASK_MODE2_ARC_ENTRY_TICKS      50U  /* first 0.25s: hold the known arc direction */
#define TASK_MODE2_ARC_ENTRY_STEER     2.0f  /* minimum entry steering magnitude (cm/s) */
#define TASK_MODE2_ARC_FEEDFORWARD     3.0f  /* stronger inward bias keeps the car on the semicircle */
#define TASK_MODE2_LINE_MIN_SPEED_CMPS 10.0f  /* slow down more at I1/I8 so steering can recover */
#define TASK_MODE2_LINE_SPEED_STEP_CMPS 0.35f
#define TASK_MODE2_LINE_TARGET_STEP_CMPS 0.50f
/* outer wheel must build speed quickly enough to hold the arc */
#define TASK_MODE3_LINE_CENTER_ARM_TICKS 3U

/* ===== Three-loop line-follow cascade =====
 * outer: gray position -> target yaw rate (deg/s)
 * middle: IMU yaw rate PI -> differential wheel-speed command (cm/s)
 * inner: existing left/right wheel speed PI -> PWM
 */
#define TASK_RATE_LOOP_DT_S                 0.005f
#define TASK_MODE2_RATE_PER_OUTER          12.0f
#define TASK_MODE2_RATE_TARGET_LIMIT      150.0f
#define TASK_MODE2_RATE_KP                  0.080f
#define TASK_MODE2_RATE_KI                  0.0025f
#define TASK_MODE2_RATE_OUTPUT_LIMIT       TASK_LINE_FOLLOW_LIMIT
#define TASK_MODE3_RATE_PER_OUTER          10.0f
#define TASK_MODE3_RATE_TARGET_LIMIT      240.0f
#define TASK_MODE3_RATE_KP                  0.090f
#define TASK_MODE3_RATE_KI                  0.0030f
#define TASK_MODE3_RATE_OUTPUT_LIMIT       TASK_MODE3_ARC_LIMIT
#define TASK_MODE4_RATE_PER_OUTER          10.0f
#define TASK_MODE4_RATE_TARGET_LIMIT      240.0f
#define TASK_MODE4_RATE_KP                  0.090f
#define TASK_MODE4_RATE_KI                  0.0030f
#define TASK_MODE4_RATE_OUTPUT_LIMIT       TASK_MODE4_ARC_LIMIT
#define TASK_RATE_FEEDBACK_FILTER_ALPHA     0.35f

typedef struct {
	float feedback_filt;
	float integral;
} TaskRateLoopState;

static TaskRateLoopState task_rate_loop_m2;
static TaskRateLoopState task_rate_loop_m3;
static TaskRateLoopState task_rate_loop_m4;
float line_rate_target_dps = 0.0f;
float line_rate_feedback_dps = 0.0f;
float line_rate_output_cmps = 0.0f;

static void TaskStage_ResetLineRateLoop(uint8_t profile)
{
	TaskRateLoopState *state = &task_rate_loop_m2;
	if(profile == 3U) { state = &task_rate_loop_m3; }
	else if(profile == 4U) { state = &task_rate_loop_m4; }
	state->feedback_filt = imu.deg_s.z;
	state->integral = 0.0f;
	line_rate_target_dps = 0.0f;
	line_rate_feedback_dps = imu.deg_s.z;
	line_rate_output_cmps = 0.0f;
}

static float TaskStage_LineRateLoop(float outer_command, uint8_t profile, uint8_t reset)
{
	TaskRateLoopState *state;
	float rate_per_outer;
	float target_limit;
	float kp;
	float ki;
	float output_limit;
	float error;
	float output;

	if(profile == 3U) {
		state = &task_rate_loop_m3;
		rate_per_outer = TASK_MODE3_RATE_PER_OUTER;
		target_limit = TASK_MODE3_RATE_TARGET_LIMIT;
		kp = TASK_MODE3_RATE_KP;
		ki = TASK_MODE3_RATE_KI;
		output_limit = TASK_MODE3_RATE_OUTPUT_LIMIT;
	} else if(profile == 4U) {
		state = &task_rate_loop_m4;
		rate_per_outer = TASK_MODE4_RATE_PER_OUTER;
		target_limit = TASK_MODE4_RATE_TARGET_LIMIT;
		kp = TASK_MODE4_RATE_KP;
		ki = TASK_MODE4_RATE_KI;
		output_limit = TASK_MODE4_RATE_OUTPUT_LIMIT;
	} else {
		state = &task_rate_loop_m2;
		rate_per_outer = TASK_MODE2_RATE_PER_OUTER;
		target_limit = TASK_MODE2_RATE_TARGET_LIMIT;
		kp = TASK_MODE2_RATE_KP;
		ki = TASK_MODE2_RATE_KI;
		output_limit = TASK_MODE2_RATE_OUTPUT_LIMIT;
	}

	if(reset) {
		state->feedback_filt = imu.deg_s.z;
		state->integral = 0.0f;
	}

	state->feedback_filt += TASK_RATE_FEEDBACK_FILTER_ALPHA *
		(imu.deg_s.z - state->feedback_filt);
	line_rate_target_dps = Xianfu_float(outer_command * rate_per_outer, target_limit);
	line_rate_feedback_dps = state->feedback_filt;
	error = line_rate_target_dps - line_rate_feedback_dps;
	state->integral += ki * error;
	state->integral = Xianfu_float(state->integral, output_limit);
	output = kp * error + state->integral;
	output = Xianfu_float(output, output_limit);
	line_rate_output_cmps = output;

	(void)TASK_RATE_LOOP_DT_S; /* documents the fixed 5ms controller period */
	return output;
}

/* >=2 ADJACENT sensors on at once: the perpendicular arc line crossing the array. */
static uint8_t Gray_TwoAdjacentOn(void)
{
	uint16_t s = (uint16_t)(gray_state.state & TASK_GRAY_ACTIVE_MASK);
	return ((s & (uint16_t)(s >> 1)) != 0U) ? 1U : 0U;
}

static uint8_t Gray_AnyActiveOn(void)
{
	return ((gray_state.state & TASK_GRAY_ACTIVE_MASK) != 0U) ? 1U : 0U;
}

static uint8_t Gray_ActiveCount(void)
{
	uint16_t s = (uint16_t)(gray_state.state & TASK_GRAY_ACTIVE_MASK);
	uint8_t count = 0;

	while(s != 0U) {
		if((s & 1U) != 0U) {
			count++;
		}
		s >>= 1;
	}

	return count;
}

static uint8_t Gray_LineReadyForFollow(void)
{
	uint16_t s = (uint16_t)(gray_state.state & TASK_GRAY_ACTIVE_MASK);
	uint16_t center = (uint16_t)((1U << 3) | (1U << 4));  /* bit4/bit5 center pair */
	return (((s & center) != 0U) || Gray_TwoAdjacentOn()) ? 1U : 0U;
}

/* 2WD caster line follow: 8 sensors, bit4/bit5 are the center pair. */
static float Gray_LineSteer(void)
{
	static float pos_filt_2wd = 0.0f;
	static float pos_last_2wd = 0.0f;
	static float steer_last_2wd = 0.0f;
	float pos_2wd;
	float steer_2wd;
	float delta_2wd;

	if(Gray_DistancePosition2WD(&pos_2wd) == 0U) {
		pos_2wd = pos_last_2wd;
	}
	if(Gray_CenterOn() && Speed_AbsFloat(pos_2wd) <= TASK_2WD_LINE_CENTER_DEADBAND) {
		pos_2wd = 0.0f;
	} else if(Speed_AbsFloat(pos_2wd) <= TASK_2WD_LINE_DEADBAND) {
		pos_2wd = 0.0f;
	}

	if(task_stage_turn_ticks <= 1U) {
		pos_filt_2wd = pos_2wd;
		pos_last_2wd = pos_2wd;
		steer_last_2wd = 0.0f;
	} else {
		pos_filt_2wd += TASK_2WD_LINE_FILTER_ALPHA * (pos_2wd - pos_filt_2wd);
	}
	/* Subtract the position derivative so a fast sensor-side change opposes,
	   rather than reinforces, the current steering movement. */
	steer_2wd = TASK_LINE_FOLLOW_KP * pos_filt_2wd - TASK_2WD_LINE_KD * (pos_filt_2wd - pos_last_2wd);
	pos_last_2wd = pos_filt_2wd;
	steer_2wd = Xianfu_float(steer_2wd, TASK_LINE_FOLLOW_LIMIT);

	delta_2wd = steer_2wd - steer_last_2wd;
	delta_2wd = Xianfu_float(delta_2wd, TASK_2WD_LINE_STEER_STEP);
	steer_last_2wd += delta_2wd;

	return steer_last_2wd;
}

/* ===== Mode-3 line position + steer: own weights/params, separate from Mode 2 ===== */
/* Physical bit1..bit8 = left..right. Two direction-specific weight sets. */
static const float gray_w_m3_left[8]  = {  3.5f,  2.5f,  1.5f,  0.5f, -0.5f, -1.5f, -2.5f, -3.5f }; /* C->B left arc  */
static const float gray_w_m3_right[8] = { -3.5f, -2.5f, -1.5f, -0.5f,  0.5f,  1.5f,  2.5f,  3.5f }; /* D->A right arc */

static uint8_t Gray_DistancePosition_M3(float *position, uint8_t right_arc)
{
	const float *w = right_arc ? gray_w_m3_right : gray_w_m3_left;
	float   sum = 0.0f;
	uint8_t cnt = 0;

	if(gray_state.gray.bit1)  { sum += w[0];  cnt++; }
	if(gray_state.gray.bit2)  { sum += w[1];  cnt++; }
	if(gray_state.gray.bit3)  { sum += w[2];  cnt++; }
	if(gray_state.gray.bit4)  { sum += w[3];  cnt++; }
	if(gray_state.gray.bit5)  { sum += w[4];  cnt++; }
	if(gray_state.gray.bit6)  { sum += w[5];  cnt++; }
	if(gray_state.gray.bit7)  { sum += w[6];  cnt++; }
	if(gray_state.gray.bit8)  { sum += w[7];  cnt++; }
	

	if(cnt == 0U) {
		return 0U;
	}
	*position = sum / (float)cnt;
	return 1U;
}

/* Mode-3 2WD line steer: like Gray_LineSteer() but on the Mode-3 weight set + Mode-3 constants.
   right_arc selects the weight set; the left set has inverted slope so it is negated (SIGN_LEFT)
   to always steer TOWARD the line. Output sign: >0 turns right, <0 turns left. */
static float Gray_LineSteer_M3(uint8_t right_arc)
{
	static float pos_filt_m3 = 0.0f;
	static float pos_last_m3 = 0.0f;
	static float steer_last_m3 = 0.0f;
	float pos_m3;
	float steer_m3;
	float delta_m3;

	if(Gray_DistancePosition_M3(&pos_m3, right_arc) == 0U) {
		pos_m3 = pos_last_m3;
	}
	pos_m3 *= right_arc ? TASK_MODE3_ARC_SIGN_RIGHT : TASK_MODE3_ARC_SIGN_LEFT;

	if(Gray_CenterOn() && Speed_AbsFloat(pos_m3) <= TASK_MODE3_ARC_CENTER_DEADBAND) {
		pos_m3 = 0.0f;
	} else if(Speed_AbsFloat(pos_m3) <= TASK_MODE3_ARC_DEADBAND) {
		pos_m3 = 0.0f;
	}

	if(task_stage_turn_ticks <= 1U) {
		pos_filt_m3 = pos_m3;
		pos_last_m3 = pos_m3;
		steer_last_m3 = 0.0f;
	} else {
		pos_filt_m3 += TASK_MODE3_ARC_FILTER_ALPHA * (pos_m3 - pos_filt_m3);
	}
	steer_m3 = TASK_MODE3_ARC_KP * pos_filt_m3 + TASK_MODE3_ARC_KD * (pos_filt_m3 - pos_last_m3);
	pos_last_m3 = pos_filt_m3;
	steer_m3 = Xianfu_float(steer_m3, TASK_MODE3_ARC_LIMIT);

	delta_m3 = steer_m3 - steer_last_m3;
	delta_m3 = Xianfu_float(delta_m3, TASK_MODE3_ARC_STEER_STEP);
	steer_last_m3 += delta_m3;

	return steer_last_m3;
}

static const float gray_w_m4_left[8]  = {  3.5f,  2.5f,  1.5f,  0.5f, -0.5f, -1.5f, -2.5f, -3.5f };
static const float gray_w_m4_right[8] = { -3.5f, -2.5f, -1.5f, -0.5f,  0.5f,  1.5f,  2.5f,  3.5f };

static uint8_t Gray_DistancePosition_M4(float *position, uint8_t right_arc)
{
	const float *w = right_arc ? gray_w_m4_right : gray_w_m4_left;
	float sum = 0.0f;
	uint8_t cnt = 0;

	if(gray_state.gray.bit1)  { sum += w[0];  cnt++; }
	if(gray_state.gray.bit2)  { sum += w[1];  cnt++; }
	if(gray_state.gray.bit3)  { sum += w[2];  cnt++; }
	if(gray_state.gray.bit4)  { sum += w[3];  cnt++; }
	if(gray_state.gray.bit5)  { sum += w[4];  cnt++; }
	if(gray_state.gray.bit6)  { sum += w[5];  cnt++; }
	if(gray_state.gray.bit7)  { sum += w[6];  cnt++; }
	if(gray_state.gray.bit8)  { sum += w[7];  cnt++; }
	

	if(cnt == 0U) {
		return 0U;
	}
	*position = sum / (float)cnt;
	return 1U;
}

static float Gray_LineSteer_M4(uint8_t right_arc)
{
	static float pos_filt_m4 = 0.0f;
	static float pos_last_m4 = 0.0f;
	static float steer_last_m4 = 0.0f;
	float pos_m4;
	float steer_m4;
	float delta_m4;

	if(Gray_DistancePosition_M4(&pos_m4, right_arc) == 0U) {
		pos_m4 = pos_last_m4;
	}
	pos_m4 *= right_arc ? TASK_MODE4_ARC_SIGN_RIGHT : TASK_MODE4_ARC_SIGN_LEFT;

	if(Gray_CenterOn() && Speed_AbsFloat(pos_m4) <= TASK_MODE4_ARC_CENTER_DEADBAND) {
		pos_m4 = 0.0f;
	} else if(Speed_AbsFloat(pos_m4) <= TASK_MODE4_ARC_DEADBAND) {
		pos_m4 = 0.0f;
	}

	if(task_stage_turn_ticks <= 1U) {
		pos_filt_m4 = pos_m4;
		pos_last_m4 = pos_m4;
		steer_last_m4 = 0.0f;
	} else {
		pos_filt_m4 += TASK_MODE4_ARC_FILTER_ALPHA * (pos_m4 - pos_filt_m4);
	}
	steer_m4 = TASK_MODE4_ARC_KP * pos_filt_m4 + TASK_MODE4_ARC_KD * (pos_filt_m4 - pos_last_m4);
	pos_last_m4 = pos_filt_m4;
	steer_m4 = Xianfu_float(steer_m4, TASK_MODE4_ARC_LIMIT);

	delta_m4 = steer_m4 - steer_last_m4;
	delta_m4 = Xianfu_float(delta_m4, TASK_MODE4_ARC_STEER_STEP);
	steer_last_m4 += delta_m4;

	return steer_last_m4;
}

static float TaskStage_RampFloat(float now_value, float target_value, float step_limit)
{
	float delta = target_value - now_value;
	delta = Speed_LimitFloat(delta, -step_limit, step_limit);
	return now_value + delta;
}

static void TaskStage_SetLineTargets(float base_speed, float steer)
{
	float left = base_speed + steer;
	float right = base_speed - steer;

	if(left > TASK_2WD_LINE_MAX_CMPS) {
		left = TASK_2WD_LINE_MAX_CMPS;
	} else if(left < TASK_2WD_LINE_MIN_CMPS) {
		left = TASK_2WD_LINE_MIN_CMPS;
	}

	if(right > TASK_2WD_LINE_MAX_CMPS) {
		right = TASK_2WD_LINE_MAX_CMPS;
	} else if(right < TASK_2WD_LINE_MIN_CMPS) {
		right = TASK_2WD_LINE_MIN_CMPS;
	}

	v_target_l = left;
	v_target_r = right;
}

static void TaskStage_SetMode4LineTargets(float base_speed, float steer)
{
	float left = base_speed + steer;
	float right = base_speed - steer;

	if(left > TASK_MODE4_ARC_MAX_CMPS) {
		left = TASK_MODE4_ARC_MAX_CMPS;
	} else if(left < TASK_MODE4_ARC_MIN_CMPS) {
		left = TASK_MODE4_ARC_MIN_CMPS;
	}

	if(right > TASK_MODE4_ARC_MAX_CMPS) {
		right = TASK_MODE4_ARC_MAX_CMPS;
	} else if(right < TASK_MODE4_ARC_MIN_CMPS) {
		right = TASK_MODE4_ARC_MIN_CMPS;
	}

	v_target_l = left;
	v_target_r = right;
}

static void TaskStage_RunMode2CdRightTurn(uint8_t *start_flag, uint8_t *success_flag)
{
	uint8_t active_count;

	active_count = Gray_ActiveCount();
	if(active_count <= TASK_MODE2_CD_RIGHT_TURN_EXIT_COUNT ||
	   task_stage_wait_ticks >= TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS) {
		mode2_cd_right_turn_active = 0;
		TaskStage_FinishStopHandoff(start_flag, success_flag);
		return;
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_MODE2_TURN_FORWARD_BIAS_CMPS;
	v_target_l = TASK_MODE2_TURN_FORWARD_BIAS_CMPS + TASK_MODE2_CD_RIGHT_TURN_CMPS;
	v_target_r = TASK_MODE2_TURN_FORWARD_BIAS_CMPS;
	if(task_stage_wait_ticks < TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS) {
		task_stage_wait_ticks++;
	}
}

static float TaskStage_Mode1YawCorrection(void)
{
	float raw_error;
	float raw_jump;
	float correction;

	raw_error = TaskStage_AngleDelta(angle.z, task_stage_start_yaw);
	if(Speed_AbsFloat(raw_error) > TASK_M1_YAW_FILTER_MAX_DEG) {
		raw_error = task_m1_yaw_filtered;
	} else if(task_m1_yaw_valid) {
		raw_jump = TaskStage_AngleDelta(raw_error, task_m1_yaw_last_valid);
		if(Speed_AbsFloat(raw_jump) > TASK_M1_YAW_JUMP_MAX_DEG) {
			raw_error = task_m1_yaw_filtered;
		} else {
			task_m1_yaw_last_valid = raw_error;
			task_m1_yaw_filtered += TASK_M1_YAW_FILTER_ALPHA * (raw_error - task_m1_yaw_filtered);
		}
	} else {
		task_m1_yaw_valid = 1;
		task_m1_yaw_last_valid = raw_error;
		task_m1_yaw_filtered = raw_error;
	}

	if(Speed_AbsFloat(task_m1_yaw_filtered) <= TASK_M1_YAW_DEADBAND_DEG) {
		return 0.0f;
	}

	correction = -TASK_M1_YAW_KP_CMPS * task_m1_yaw_filtered;
	return Xianfu_float(correction, TASK_M1_YAW_CORR_LIMIT_CMPS);
}

static float TaskStage_Mode4YawCorrection(float corr_limit)
{
	float raw_error;
	float raw_jump;
	float correction;

	raw_error = TaskStage_AngleDelta(angle.z, task_stage_start_yaw);
	if(Speed_AbsFloat(raw_error) > TASK_MODE4_YAW_FILTER_MAX_DEG) {
		raw_error = task_m4_yaw_filtered;
	} else if(task_m4_yaw_valid) {
		raw_jump = TaskStage_AngleDelta(raw_error, task_m4_yaw_last_valid);
		if(Speed_AbsFloat(raw_jump) > TASK_MODE4_YAW_JUMP_MAX_DEG) {
			raw_error = task_m4_yaw_filtered;
		} else {
			task_m4_yaw_last_valid = raw_error;
			task_m4_yaw_filtered += TASK_MODE4_YAW_FILTER_ALPHA * (raw_error - task_m4_yaw_filtered);
		}
	} else {
		task_m4_yaw_valid = 1;
		task_m4_yaw_last_valid = raw_error;
		task_m4_yaw_filtered = raw_error;
	}

	if(Speed_AbsFloat(task_m4_yaw_filtered) <= TASK_MODE4_YAW_DEADBAND_DEG) {
		return 0.0f;
	}

	correction = TASK_MODE4_YAW_KP_CMPS * task_m4_yaw_filtered;
	return Xianfu_float(correction, corr_limit);
}

static void TaskStage_RunMode1Straight(uint8_t id,
							 uint8_t *start_flag, uint8_t *success_flag)
{
	float yaw_correction;

	TaskStage_Begin(id);
	if(task_stage_turn_ticks == 0U) {
		task_m1_yaw_filtered = 0.0f;
		task_m1_yaw_last_valid = 0.0f;
		task_m1_yaw_valid = 0;
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_STRAIGHT_SPEED_CMPS;
	yaw_correction = TaskStage_Mode1YawCorrection();
	v_target_l = TASK_STRAIGHT_SPEED_CMPS + yaw_correction;
	v_target_r = TASK_STRAIGHT_SPEED_CMPS - yaw_correction;

	task_stage_turn_ticks++;

	if ((task_stage_turn_ticks >= TASK_STRAIGHT_MIN_TICKS && Gray_TwoAdjacentOn()) ||
		(task_stage_turn_ticks >= TASK_STRAIGHT_TIMEOUT_TICKS)) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

static void TaskStage_RunMode2Straight(uint8_t id,
							 uint8_t *start_flag, uint8_t *success_flag)
{
	float yaw_correction;
	uint8_t active_count;

	TaskStage_Begin(id);
	if(task_stage_turn_ticks == 0U) {
		task_m1_yaw_filtered = 0.0f;
		task_m1_yaw_last_valid = 0.0f;
		task_m1_yaw_valid = 0;
		if(id == TASK_STAGE_M2_AB) {
			mode2_start_yaw = angle.z;
			mode2_start_yaw_valid = 1;
		}
		if(id == TASK_STAGE_M2_CD) {
			mode2_cd_right_turn_active = 0;
		}
	}

	if(id == TASK_STAGE_M2_CD && mode2_cd_right_turn_active) {
		TaskStage_RunMode2CdRightTurn(start_flag, success_flag);
		return;
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_MODE2_STRAIGHT_SPEED_CMPS;
	if(id == TASK_STAGE_M2_CD) {
		yaw_correction = 0.0f;
	} else {
		yaw_correction = TaskStage_Mode1YawCorrection() * TASK_MODE2_YAW_CORR_SCALE;
		yaw_correction = Xianfu_float(yaw_correction, TASK_MODE2_YAW_CORR_LIMIT_CMPS);
	}
	v_target_l = TASK_MODE2_STRAIGHT_SPEED_CMPS + yaw_correction;
	v_target_r = TASK_MODE2_STRAIGHT_SPEED_CMPS - yaw_correction;
	if(v_target_r < 0.0f) {
		v_target_r = 0.0f;
	}

	task_stage_turn_ticks++;

	if(id == TASK_STAGE_M2_CD) {
		active_count = Gray_ActiveCount();
		if(active_count >= TASK_MODE2_CD_RIGHT_TURN_ENTER_COUNT) {
			mode2_cd_right_turn_active = 1;
			task_stage_wait_ticks = 0;
			TaskStage_StopTargets();
			Flag.Start_Car = 0;
			return;
		}
	}

	if(task_stage_turn_ticks >= TASK_STRAIGHT_MIN_TICKS && Gray_LineReadyForFollow()) {
		if(task_stage_line_ticks < TASK_LINE_STOP_CONFIRM_TICKS) {
			task_stage_line_ticks++;
		}
	} else {
		task_stage_line_ticks = 0;
	}

	if(task_stage_line_ticks >= TASK_LINE_STOP_CONFIRM_TICKS ||
	   task_stage_turn_ticks >= TASK_STRAIGHT_TIMEOUT_TICKS) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

static void TaskStage_RunMode3Straight(uint8_t id,
							 uint8_t *start_flag, uint8_t *success_flag)
{
	float corr;
	uint8_t arc_seen;

	TaskStage_Begin(id);
	if(task_stage_turn_ticks == 0U) {
		mode3_straight_found_line = 0;
		task_m1_yaw_filtered = 0.0f;     /* reset IMU heading-hold filter */
		task_m1_yaw_last_valid = 0.0f;
		task_m1_yaw_valid = 0;
		task_stage_line_ticks = 0;       /* arc-detect debounce counter */
		/* B->D: hold the ABSOLUTE B->D heading (= the mid-turn target), not the slightly-off post-turn
		   heading, so the straight settles onto the exact aim and does not sway. A->C keeps its start heading. */
		if(id == TASK_STAGE_M3_BD_STRAIGHT) {
			task_stage_start_yaw = mode3_ac_yaw + TASK_MODE3_BD_TARGET_OFFSET_DEG;
		}
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_MODE3_DIAG_SPEED_CMPS;
	/* Hold the locked heading with the Mode1/2 filtered corrector. B->D uses a gentler (Mode2-like)
	   gain so it does NOT sway after the arc; A->C uses its own strength knob. */
	if(id == TASK_STAGE_M3_BD_STRAIGHT) {
		corr = TaskStage_Mode1YawCorrection() * TASK_MODE3_BD_YAW_SCALE;
		corr = Xianfu_float(corr, TASK_MODE3_BD_YAW_LIMIT);
	} else {
		corr = TaskStage_Mode1YawCorrection() * TASK_MODE3_DIAG_YAW_SCALE;
		corr = Xianfu_float(corr, TASK_MODE3_DIAG_YAW_LIMIT);
	}
	v_target_l = TASK_MODE3_DIAG_SPEED_CMPS + corr;
	v_target_r = TASK_MODE3_DIAG_SPEED_CMPS - corr;

	task_stage_turn_ticks++;
	/* Handoff detect: the wide 12-ch array catches the arc. Debounce a few ticks so a single
	   stray pixel can't trigger; do NOT brake here or the car overshoots off the line. */
	if(task_stage_turn_ticks >= TASK_MODE3_DIAG_MIN_TICKS && Gray_LineReadyForFollow()) {  /* same trigger as Mode2, Mode-3 params */
		if(task_stage_line_ticks < TASK_MODE3_DIAG_ARC_CONFIRM_TICKS) {
			task_stage_line_ticks++;
		}
	} else {
		task_stage_line_ticks = 0;
	}
	arc_seen = (task_stage_line_ticks >= TASK_MODE3_DIAG_ARC_CONFIRM_TICKS) ? 1U : 0U;

	if (arc_seen) {
		mode3_straight_found_line = 1;
		Flag.Start_Car = 1;
		if(id == TASK_STAGE_M3_AC_STRAIGHT) {
			speed_setup = TASK_MODE3_ENTRY_LEFT_R_CMPS;
			v_target_l = TASK_MODE3_ENTRY_LEFT_L_CMPS;
			v_target_r = TASK_MODE3_ENTRY_LEFT_R_CMPS;
		} else {
			speed_setup = TASK_MODE3_ENTRY_RIGHT_L_CMPS;
			v_target_l = TASK_MODE3_ENTRY_RIGHT_L_CMPS;
			v_target_r = TASK_MODE3_ENTRY_RIGHT_R_CMPS;
		}
		/* point passed (C or D): light+sound, hand off WITHOUT stopping (keep the momentum into the arc) */
		Flag.beep_on = 1;
		hal_BeepON();
		RGB_Blue_open();
		TaskStage_FinishHandoff(start_flag, success_flag);
	} else if (TaskStage_Distance() >= TASK_MODE3_DIAG_DISTANCE_CM ||
			   task_stage_turn_ticks >= TASK_MODE3_STRAIGHT_TIMEOUT_TICKS) {
		/* [opt5] drove the full ~128cm diagonal without catching the line -> we're at the next
		   vertex; end the straight (FinishPoint beeps). found_line stays 0, so the entry-turn hunts the arc. */
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

static void TaskStage_RunMode3Entry(uint8_t id,
							 uint8_t *start_flag, uint8_t *success_flag,
							 uint8_t turn_left)
{
	float steer;
	uint8_t line_seen;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;

	if(task_stage_turn_ticks <= TASK_MODE3_ENTRY_SETTLE_TICKS) {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		task_stage_line_ticks = 0;
		return;
	}

	Flag.Start_Car = 1;
	line_seen = Gray_AnyActiveOn();
	if(line_seen) {
		speed_setup = TASK_MODE3_ENTRY_CENTER_SPEED_CMPS;
		steer = Gray_LineSteer_M3(turn_left ? 0U : 1U);   /* align onto the arc with the Mode-3 weight set */
		if(turn_left && steer < 0.0f) {
			steer *= TASK_MODE3_LEFT_STEER_GAIN;
		} else if((turn_left == 0U) && steer > 0.0f) {
			steer *= TASK_MODE3_RIGHT_STEER_GAIN;
		}
		TaskStage_SetLineTargets(TASK_MODE3_ENTRY_CENTER_SPEED_CMPS, steer);
	} else if(turn_left) {
		speed_setup = TASK_MODE3_ENTRY_LEFT_R_CMPS;
		v_target_l = TASK_MODE3_ENTRY_LEFT_L_CMPS;
		v_target_r = TASK_MODE3_ENTRY_LEFT_R_CMPS;
	} else {
		speed_setup = TASK_MODE3_ENTRY_RIGHT_L_CMPS;
		v_target_l = TASK_MODE3_ENTRY_RIGHT_L_CMPS;
		v_target_r = TASK_MODE3_ENTRY_RIGHT_R_CMPS;
	}

	/* Hand off only when bit7 is centered. */
	if(Gray_CenterOn()) {
		if(task_stage_line_ticks < TASK_MODE3_ENTRY_CONFIRM_TICKS) {
			task_stage_line_ticks++;
		}
	} else {
		task_stage_line_ticks = 0;
	}

	if(task_stage_line_ticks >= TASK_MODE3_ENTRY_CONFIRM_TICKS) {
		TaskStage_FinishHandoff(start_flag, success_flag);
	} else if(task_stage_turn_ticks >= TASK_MODE3_ENTRY_TIMEOUT_TICKS) {
		task_stage_turn_ticks = TASK_MODE3_ENTRY_SETTLE_TICKS + TASK_MODE3_ENTRY_MIN_TICKS;
		task_stage_line_ticks = 0;
	}
}

/* Gray line-follow (no fixed route): the middle two sensors hold the line, the outer
   sensors steer it back. ENDS when the line disappears from all sensors (exiting the
   semicircle). Used for BOTH semicircles in Mode 2. */
static void TaskStage_RunLineFollow(uint8_t id, uint8_t *start_flag, uint8_t *success_flag,
									uint8_t right_arc)
{
	static float last_line_target_l = TASK_LINE_FOLLOW_SPEED;
	static float last_line_target_r = TASK_LINE_FOLLOW_SPEED;
	static float line_base_speed = TASK_LINE_FOLLOW_SPEED;
	float steer;
	float steer_abs;
	float slow_ratio;
	float base_cmd;
	float cmd_l;
	float cmd_r;
	float entry_steer;
	uint8_t line_lost;
	uint8_t mode3_center_arm;
	uint8_t line_finish_enabled;
	uint8_t arc_turn_ok;
	uint16_t lost_min_ticks;
	uint16_t lost_confirm_ticks;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;
	if(task_stage_turn_ticks <= 1U) {
		last_line_target_l = TASK_LINE_FOLLOW_SPEED;
		last_line_target_r = TASK_LINE_FOLLOW_SPEED;
		line_base_speed = TASK_LINE_FOLLOW_SPEED;
		task_stage_line_ticks = 0;
		TaskStage_ResetLineRateLoop(2U);
	}

	Flag.Start_Car = 1;
	speed_setup = line_base_speed;
	line_lost = TaskStage_GrayLineLost();
	mode3_center_arm = (id == TASK_STAGE_M3_CB_LINE || id == TASK_STAGE_M3_DA_LINE) ? 1U : 0U;
	/* mode-3 arc exit guard: only let "all 12 dark" end the arc once the car has swept most of the
	   ~180deg semicircle (gyro), so a mid-arc gap can't exit early and the finish lands on the vertex
	   B/A. If the guard isn't met yet, a much longer all-dark window still ends it (fallback, no hang). */
	arc_turn_ok = 1U;
	if(mode3_center_arm) {
		float arc_turned = Speed_AbsFloat(TaskStage_AngleDelta(angle.z, task_stage_start_yaw));
		arc_turn_ok = (arc_turned >= TASK_MODE3_ARC_MIN_TURN_DEG) ? 1U : 0U;
	}
	line_finish_enabled = (mode3_center_arm == 0U || task_stage_line_ticks >= TASK_MODE3_LINE_CENTER_ARM_TICKS) ? 1U : 0U;
	lost_min_ticks = mode3_center_arm ? TASK_MODE3_LINE_FOLLOW_MIN_TICKS : TASK_LINE_FOLLOW_MIN_TICKS;
	lost_confirm_ticks = mode3_center_arm ? (arc_turn_ok ? TASK_MODE3_LINE_LOST_TICKS : TASK_MODE3_LINE_LOST_FALLBACK_TICKS) : TASK_LINE_FOLLOW_LOST_TICKS;

	if(line_lost) {
		/* A short all-white interval usually means the array crossed an arc gap or
		   moved just outside the line. Keep the last valid curve command while the
		   lost-line debounce runs; returning both wheels toward the same speed here
		   straightens the car, makes the miss worse, and can start a false head-scan. */
		v_target_l = last_line_target_l;
		v_target_r = last_line_target_r;
		if(task_stage_turn_ticks >= lost_min_ticks && line_finish_enabled) {
			if(task_stage_lost_ticks < lost_confirm_ticks) {
				task_stage_lost_ticks++;
			}
		} else {
			task_stage_lost_ticks = 0;
		}
	} else {
		steer = Gray_LineSteer();
		/* Mode 2 knows the direction of each semicircle. During the short entry
		   window, reject a first-hit correction that points out of the arc and
		   keep a small inward steer until the sensor array has settled on line. */
		if(task_stage_turn_ticks <= TASK_MODE2_ARC_ENTRY_TICKS) {
			entry_steer = TASK_MODE2_ARC_ENTRY_STEER *
						  (float)(TASK_MODE2_ARC_ENTRY_TICKS + 1U - task_stage_turn_ticks) /
						  (float)TASK_MODE2_ARC_ENTRY_TICKS;
			if(right_arc) {
				if(steer < entry_steer) {
					steer = entry_steer;
				}
			} else if(steer > -entry_steer) {
				steer = -entry_steer;
			}
		} else {
			/* Feed-forward is only needed while the line is centered and the
			   feedback is not asking the car to recover toward the outside.
			   Unconditionally adding inward steer masks the opposite correction
			   after an overshoot and drives the car farther onto the inner white. */
			if(Gray_CenterOn()) {
				if(right_arc && steer >= 0.0f) {
					steer += TASK_MODE2_ARC_FEEDFORWARD;
				} else if((right_arc == 0U) && steer <= 0.0f) {
					steer -= TASK_MODE2_ARC_FEEDFORWARD;
				}
			}
		}
		if(steer > 0.0f) {
			steer *= TASK_MODE2_RIGHT_STEER_GAIN;
		} else if(steer < 0.0f) {
			steer *= TASK_MODE2_LEFT_STEER_GAIN;
		}
		steer = Xianfu_float(steer, TASK_LINE_FOLLOW_LIMIT);
		/* Middle loop: gray outer command -> target yaw rate -> IMU rate PI output. */
		steer = TaskStage_LineRateLoop(steer, 2U,
			(task_stage_turn_ticks <= 1U) ? 1U : 0U);
		steer_abs = Speed_AbsFloat(steer);
		slow_ratio = steer_abs / TASK_LINE_FOLLOW_LIMIT;
		if(slow_ratio > 1.0f) {
			slow_ratio = 1.0f;
		}
		if(task_stage_turn_ticks <= TASK_MODE2_ARC_ENTRY_TICKS) {
			/* Do not produce the visible speed dip immediately after first seeing line. */
			base_cmd = TASK_LINE_FOLLOW_SPEED;
		} else {
			base_cmd = TASK_LINE_FOLLOW_SPEED -
					   (TASK_LINE_FOLLOW_SPEED - TASK_MODE2_LINE_MIN_SPEED_CMPS) * slow_ratio;
		}
		line_base_speed = TaskStage_RampFloat(line_base_speed, base_cmd, TASK_MODE2_LINE_SPEED_STEP_CMPS);
		speed_setup = line_base_speed;

		TaskStage_SetLineTargets(line_base_speed, steer);
		cmd_l = v_target_l;
		cmd_r = v_target_r;
		v_target_l = TaskStage_RampFloat(last_line_target_l, cmd_l, TASK_MODE2_LINE_TARGET_STEP_CMPS);
		v_target_r = TaskStage_RampFloat(last_line_target_r, cmd_r, TASK_MODE2_LINE_TARGET_STEP_CMPS);
		last_line_target_l = v_target_l;
		last_line_target_r = v_target_r;
		if(mode3_center_arm) {
			if(Gray_CenterOn()) {
				if(task_stage_line_ticks < TASK_MODE3_LINE_CENTER_ARM_TICKS) {
					task_stage_line_ticks++;
				}
			} else if(task_stage_line_ticks < TASK_MODE3_LINE_CENTER_ARM_TICKS) {
				task_stage_line_ticks = 0;
			}
		}
		task_stage_lost_ticks = 0;
	}

	if (task_stage_lost_ticks >= lost_confirm_ticks) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

/* Mode-3 arc follower: same proven structure as TaskStage_RunLineFollow (Mode2) but on the
   Mode-3 weight set / steering / speed constants, so Mode-3 tuning never touches Mode 2.
   right_arc: 0 = C->B (left arc), 1 = D->A (right arc). */
static void TaskStage_RunMode3Arc(uint8_t id, uint8_t *start_flag, uint8_t *success_flag, uint8_t right_arc)
{
	static float last_l = TASK_MODE3_ARC_SPEED;
	static float last_r = TASK_MODE3_ARC_SPEED;
	static float base_speed = TASK_MODE3_ARC_SPEED;
	float steer;
	float steer_abs;
	float slow_ratio;
	float base_cmd;
	float left;
	float right;
	float arc_turned;
	uint8_t line_lost;
	uint8_t arc_turn_ok;
	uint8_t finish_enabled;
	uint16_t confirm_ticks;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;
	if(task_stage_turn_ticks <= 1U) {
		last_l = TASK_MODE3_ARC_CATCH_SPEED;       /* start slow to catch the arc */
		last_r = TASK_MODE3_ARC_CATCH_SPEED;
		base_speed = TASK_MODE3_ARC_CATCH_SPEED;
		task_stage_line_ticks = 0;
		TaskStage_ResetLineRateLoop(3U);
	}

	Flag.Start_Car = 1;
	speed_setup = base_speed;
	line_lost = TaskStage_GrayLineLost();

	/* arc-exit gyro guard: only end on all-12-dark after ~180deg of sweep; the longer fallback
	   window still ends it if the guard is never met, so it can never hang. */
	arc_turned = Speed_AbsFloat(TaskStage_AngleDelta(angle.z, task_stage_start_yaw));
	arc_turn_ok = (arc_turned >= TASK_MODE3_ARC_MIN_TURN_DEG) ? 1U : 0U;
	finish_enabled = (task_stage_line_ticks >= TASK_MODE3_LINE_CENTER_ARM_TICKS) ? 1U : 0U;
	confirm_ticks = arc_turn_ok ? TASK_MODE3_LINE_LOST_TICKS : TASK_MODE3_LINE_LOST_FALLBACK_TICKS;

	if(line_lost) {
		v_target_l = TaskStage_RampFloat(last_l, base_speed, TASK_MODE3_ARC_TARGET_STEP);
		v_target_r = TaskStage_RampFloat(last_r, base_speed, TASK_MODE3_ARC_TARGET_STEP);
		last_l = v_target_l;
		last_r = v_target_r;
		if(task_stage_turn_ticks >= TASK_MODE3_LINE_FOLLOW_MIN_TICKS && finish_enabled) {
			if(task_stage_lost_ticks < confirm_ticks) {
				task_stage_lost_ticks++;
			}
		} else {
			task_stage_lost_ticks = 0;
		}
	} else {
		steer = Gray_LineSteer_M3(right_arc);
		if(right_arc == 0U) {
			if(steer < 0.0f) { steer *= TASK_MODE3_LEFT_STEER_GAIN; }
		} else {
			if(steer > 0.0f) { steer *= TASK_MODE3_RIGHT_STEER_GAIN; }
		}
		steer = TaskStage_LineRateLoop(steer, 3U,
			(task_stage_turn_ticks <= 1U) ? 1U : 0U);
		steer_abs = Speed_AbsFloat(steer);
		slow_ratio = steer_abs / TASK_MODE3_ARC_LIMIT;
		if(slow_ratio > 1.0f) { slow_ratio = 1.0f; }
		base_cmd = TASK_MODE3_ARC_SPEED - (TASK_MODE3_ARC_SPEED - TASK_MODE3_ARC_MIN_SPEED_CMPS) * slow_ratio;
		base_speed = TaskStage_RampFloat(base_speed, base_cmd, TASK_MODE3_ARC_SPEED_STEP);
		if(task_stage_turn_ticks <= TASK_MODE3_ARC_CATCH_TICKS && base_speed > TASK_MODE3_ARC_CATCH_SPEED) {
			base_speed = TASK_MODE3_ARC_CATCH_SPEED;   /* hold the catch speed until the car is on the arc */
		}
		speed_setup = base_speed;

		left  = base_speed + steer;
		right = base_speed - steer;
		if(left  > TASK_MODE3_ARC_MAX_CMPS) { left  = TASK_MODE3_ARC_MAX_CMPS; } else if(left  < TASK_MODE3_ARC_MIN_CMPS) { left  = TASK_MODE3_ARC_MIN_CMPS; }
		if(right > TASK_MODE3_ARC_MAX_CMPS) { right = TASK_MODE3_ARC_MAX_CMPS; } else if(right < TASK_MODE3_ARC_MIN_CMPS) { right = TASK_MODE3_ARC_MIN_CMPS; }
		v_target_l = TaskStage_RampFloat(last_l, left,  TASK_MODE3_ARC_TARGET_STEP);
		v_target_r = TaskStage_RampFloat(last_r, right, TASK_MODE3_ARC_TARGET_STEP);
		last_l = v_target_l;
		last_r = v_target_r;

		if(Gray_CenterOn()) {
			if(task_stage_line_ticks < TASK_MODE3_LINE_CENTER_ARM_TICKS) {
				task_stage_line_ticks++;
			}
		}
		task_stage_lost_ticks = 0;
	}

	if(task_stage_lost_ticks >= confirm_ticks) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

static void TaskStage_RunMode4StartTurn(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float turned_angle;
	float target_yaw;
	float yaw_error;

#if MODE4_SKIP_START_TURN
	TaskStage_Begin(id);
	if((uint8_t)mode4_lap_count == 0U) {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		mode4_ac_yaw = angle.z;
		L = 0.0f;
		gray_cnt = 0;
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
		return;
	}

	target_yaw = mode4_ac_yaw + TASK_MODE4_REAIM_TARGET_OFFSET_DEG;
	yaw_error = TaskStage_AngleDelta(target_yaw, angle.z);
	L = Speed_AbsFloat(yaw_error);
	if(L > TASK_MODE4_START_TURN_TOL_DEG &&
	   task_stage_turn_ticks < TASK_MODE4_REAIM_TIMEOUT_TICKS) {
		task_stage_wait_ticks = 0;
		Flag.Start_Car = 1;
		if((yaw_error * TASK_MODE4_REAIM_TURN_SIGN) >= 0.0f) {
			v_target_l = TASK_MODE4_REAIM_LEFT_CMPS;
			v_target_r = TASK_MODE4_REAIM_RIGHT_CMPS;
		} else {
			v_target_l = TASK_MODE4_REAIM_RIGHT_CMPS;
			v_target_r = TASK_MODE4_REAIM_LEFT_CMPS;
		}
		task_stage_turn_ticks++;
	} else {
		gray_cnt = 0;
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
	}
	return;
#endif

	TaskStage_Begin(id);
	turned_angle = Speed_AbsFloat(TaskStage_AngleDelta(angle.z, task_stage_start_yaw));
	L = TASK_MODE4_START_TURN_DEG - turned_angle;
	if(L < 0.0f) {
		L = 0.0f;
	}

	if(turned_angle < (TASK_MODE4_START_TURN_DEG - TASK_MODE4_START_TURN_TOL_DEG) &&
	   task_stage_turn_ticks < TASK_MODE4_TURN_TIMEOUT_TICKS) {
		task_stage_wait_ticks = 0;
		Flag.Start_Car = 1;
		v_target_l = TASK_MODE4_TURN_LEFT_CMPS;
		v_target_r = TASK_MODE4_TURN_RIGHT_CMPS;
		task_stage_turn_ticks++;
	} else {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		task_stage_wait_ticks++;
		if(task_stage_wait_ticks >= TASK_MODE4_TURN_STABLE_TICKS) {
			mode4_ac_yaw = angle.z;
			gray_cnt = 0;
			*start_flag = 0;
			*success_flag = 1;
			task_stage_id = 0;
			task_stage_wait_ticks = 0;
			task_stage_line_ticks = 0;
			task_stage_lost_ticks = 0;
		}
	}
}

static void TaskStage_RunMode4MidTurn(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float target_yaw;
	float yaw_error;

	TaskStage_Begin(id);
	target_yaw = mode4_ac_yaw + TASK_MODE4_BD_TARGET_OFFSET_DEG;
	yaw_error = TaskStage_AngleDelta(target_yaw, angle.z);
	L = Speed_AbsFloat(yaw_error);

	if(Speed_AbsFloat(yaw_error) > TASK_MODE4_START_TURN_TOL_DEG &&
	   task_stage_turn_ticks < TASK_MODE4_MID_TURN_TIMEOUT_TICKS) {
		Flag.Start_Car = 1;
		if((yaw_error * TASK_MODE4_BD_TURN_SIGN) >= 0.0f) {
			v_target_l = TASK_MODE4_MID_TURN_LEFT_CMPS;
			v_target_r = TASK_MODE4_MID_TURN_RIGHT_CMPS;
		} else {
			v_target_l = TASK_MODE4_MID_TURN_RIGHT_CMPS;
			v_target_r = TASK_MODE4_MID_TURN_LEFT_CMPS;
		}
		task_stage_turn_ticks++;
	} else {
		gray_cnt = 0;
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
	}
}

static void TaskStage_RunMode4Straight(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float corr;
	uint8_t arc_seen;

	TaskStage_Begin(id);
	if(task_stage_turn_ticks == 0U) {
		mode4_straight_found_line = 0;
		task_m4_yaw_filtered = 0.0f;
		task_m4_yaw_last_valid = 0.0f;
		task_m4_yaw_valid = 0;
		task_stage_line_ticks = 0;
		if(id == TASK_STAGE_M4_AC_STRAIGHT) {
			task_stage_start_yaw = mode4_ac_yaw;
			if((uint8_t)mode4_lap_count > 0U) {
				task_stage_start_yaw += TASK_MODE4_REAIM_TARGET_OFFSET_DEG;
			}
		} else if(id == TASK_STAGE_M4_BD_STRAIGHT) {
			task_stage_start_yaw = mode4_ac_yaw + TASK_MODE4_BD_TARGET_OFFSET_DEG;
		}
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_MODE4_DIAG_SPEED_CMPS;
	corr = TaskStage_Mode4YawCorrection(TASK_MODE4_YAW_CORR_LIMIT_CMPS);
	if(id == TASK_STAGE_M4_BD_STRAIGHT) {
		corr *= TASK_MODE4_BD_YAW_SCALE;
		corr = Xianfu_float(corr, TASK_MODE4_BD_YAW_LIMIT);
	} else {
		corr *= TASK_MODE4_DIAG_YAW_SCALE;
		corr = Xianfu_float(corr, TASK_MODE4_DIAG_YAW_LIMIT);
	}
	v_target_l = TASK_MODE4_DIAG_SPEED_CMPS + corr;
	v_target_r = TASK_MODE4_DIAG_SPEED_CMPS - corr;

	task_stage_turn_ticks++;
	if(task_stage_turn_ticks >= TASK_MODE4_DIAG_MIN_TICKS && Gray_LineReadyForFollow()) {
		if(task_stage_line_ticks < TASK_MODE4_DIAG_ARC_CONFIRM_TICKS) {
			task_stage_line_ticks++;
		}
	} else {
		task_stage_line_ticks = 0;
	}
	arc_seen = (task_stage_line_ticks >= TASK_MODE4_DIAG_ARC_CONFIRM_TICKS) ? 1U : 0U;

	if(arc_seen) {
		mode4_straight_found_line = 1;
		Flag.Start_Car = 1;
		if(id == TASK_STAGE_M4_AC_STRAIGHT) {
			speed_setup = TASK_MODE4_ENTRY_LEFT_R_CMPS;
			v_target_l = TASK_MODE4_ENTRY_LEFT_L_CMPS;
			v_target_r = TASK_MODE4_ENTRY_LEFT_R_CMPS;
		} else {
			speed_setup = TASK_MODE4_ENTRY_RIGHT_L_CMPS;
			v_target_l = TASK_MODE4_ENTRY_RIGHT_L_CMPS;
			v_target_r = TASK_MODE4_ENTRY_RIGHT_R_CMPS;
		}
		Flag.beep_on = 1;
		hal_BeepON();
		RGB_Blue_open();
		TaskStage_FinishHandoff(start_flag, success_flag);
	} else if(TaskStage_Distance() >= TASK_MODE4_DIAG_DISTANCE_CM ||
			  task_stage_turn_ticks >= TASK_MODE4_STRAIGHT_TIMEOUT_TICKS) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

static void TaskStage_RunMode4Entry(uint8_t id,
							 uint8_t *start_flag, uint8_t *success_flag,
							 uint8_t turn_left)
{
	float steer;
	uint8_t line_seen;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;

	if(task_stage_turn_ticks <= TASK_MODE4_ENTRY_SETTLE_TICKS) {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		task_stage_line_ticks = 0;
		return;
	}

	Flag.Start_Car = 1;
	line_seen = Gray_AnyActiveOn();
	if(line_seen) {
		speed_setup = TASK_MODE4_ENTRY_CENTER_SPEED_CMPS;
		steer = Gray_LineSteer_M4(turn_left ? 0U : 1U);
		if(turn_left && steer < 0.0f) {
			steer *= TASK_MODE4_LEFT_STEER_GAIN;
		} else if((turn_left == 0U) && steer > 0.0f) {
			steer *= TASK_MODE4_RIGHT_STEER_GAIN;
		}
		TaskStage_SetMode4LineTargets(TASK_MODE4_ENTRY_CENTER_SPEED_CMPS, steer);
	} else if(turn_left) {
		speed_setup = TASK_MODE4_ENTRY_LEFT_R_CMPS;
		v_target_l = TASK_MODE4_ENTRY_LEFT_L_CMPS;
		v_target_r = TASK_MODE4_ENTRY_LEFT_R_CMPS;
	} else {
		speed_setup = TASK_MODE4_ENTRY_RIGHT_L_CMPS;
		v_target_l = TASK_MODE4_ENTRY_RIGHT_L_CMPS;
		v_target_r = TASK_MODE4_ENTRY_RIGHT_R_CMPS;
	}

	if(Gray_CenterOn()) {
		if(task_stage_line_ticks < TASK_MODE4_ENTRY_CONFIRM_TICKS) {
			task_stage_line_ticks++;
		}
	} else {
		task_stage_line_ticks = 0;
	}

	if(task_stage_line_ticks >= TASK_MODE4_ENTRY_CONFIRM_TICKS) {
		TaskStage_FinishHandoff(start_flag, success_flag);
	} else if(task_stage_turn_ticks >= TASK_MODE4_ENTRY_TIMEOUT_TICKS) {
		task_stage_turn_ticks = TASK_MODE4_ENTRY_SETTLE_TICKS + TASK_MODE4_ENTRY_MIN_TICKS;
		task_stage_line_ticks = 0;
	}
}

static void TaskStage_RunMode4Arc(uint8_t id, uint8_t *start_flag, uint8_t *success_flag, uint8_t right_arc)
{
	static float last_l = TASK_MODE4_ARC_SPEED;
	static float last_r = TASK_MODE4_ARC_SPEED;
	static float base_speed = TASK_MODE4_ARC_SPEED;
	float steer;
	float steer_abs;
	float slow_ratio;
	float base_cmd;
	float left;
	float right;
	float arc_turned;
	uint8_t line_lost;
	uint8_t arc_turn_ok;
	uint8_t finish_enabled;
	uint16_t confirm_ticks;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;
	if(task_stage_turn_ticks <= 1U) {
		last_l = TASK_MODE4_ARC_CATCH_SPEED;
		last_r = TASK_MODE4_ARC_CATCH_SPEED;
		base_speed = TASK_MODE4_ARC_CATCH_SPEED;
		task_stage_line_ticks = 0;
		TaskStage_ResetLineRateLoop(4U);
	}

	Flag.Start_Car = 1;
	speed_setup = base_speed;
	line_lost = TaskStage_GrayLineLost();
	arc_turned = Speed_AbsFloat(TaskStage_AngleDelta(angle.z, task_stage_start_yaw));
	arc_turn_ok = (arc_turned >= TASK_MODE4_ARC_MIN_TURN_DEG) ? 1U : 0U;
	finish_enabled = (task_stage_line_ticks >= TASK_MODE4_LINE_CENTER_ARM_TICKS) ? 1U : 0U;
	confirm_ticks = arc_turn_ok ? TASK_MODE4_LINE_LOST_TICKS : TASK_MODE4_LINE_LOST_FALLBACK_TICKS;

	if(line_lost) {
		v_target_l = TaskStage_RampFloat(last_l, base_speed, TASK_MODE4_ARC_TARGET_STEP);
		v_target_r = TaskStage_RampFloat(last_r, base_speed, TASK_MODE4_ARC_TARGET_STEP);
		last_l = v_target_l;
		last_r = v_target_r;
		if(task_stage_turn_ticks >= TASK_MODE4_LINE_FOLLOW_MIN_TICKS && finish_enabled) {
			if(task_stage_lost_ticks < confirm_ticks) {
				task_stage_lost_ticks++;
			}
		} else {
			task_stage_lost_ticks = 0;
		}
	} else {
		steer = Gray_LineSteer_M4(right_arc);
		if(right_arc == 0U) {
			if(steer < 0.0f) { steer *= TASK_MODE4_LEFT_STEER_GAIN; }
		} else {
			if(steer > 0.0f) { steer *= TASK_MODE4_RIGHT_STEER_GAIN; }
		}
		steer = TaskStage_LineRateLoop(steer, 4U,
			(task_stage_turn_ticks <= 1U) ? 1U : 0U);
		steer_abs = Speed_AbsFloat(steer);
		slow_ratio = steer_abs / TASK_MODE4_ARC_LIMIT;
		if(slow_ratio > 1.0f) { slow_ratio = 1.0f; }
		base_cmd = TASK_MODE4_ARC_SPEED - (TASK_MODE4_ARC_SPEED - TASK_MODE4_ARC_MIN_SPEED_CMPS) * slow_ratio;
		base_speed = TaskStage_RampFloat(base_speed, base_cmd, TASK_MODE4_ARC_SPEED_STEP);
		if(task_stage_turn_ticks <= TASK_MODE4_ARC_CATCH_TICKS && base_speed > TASK_MODE4_ARC_CATCH_SPEED) {
			base_speed = TASK_MODE4_ARC_CATCH_SPEED;
		}
		speed_setup = base_speed;

		left = base_speed + steer;
		right = base_speed - steer;
		if(left > TASK_MODE4_ARC_MAX_CMPS) { left = TASK_MODE4_ARC_MAX_CMPS; } else if(left < TASK_MODE4_ARC_MIN_CMPS) { left = TASK_MODE4_ARC_MIN_CMPS; }
		if(right > TASK_MODE4_ARC_MAX_CMPS) { right = TASK_MODE4_ARC_MAX_CMPS; } else if(right < TASK_MODE4_ARC_MIN_CMPS) { right = TASK_MODE4_ARC_MIN_CMPS; }
		v_target_l = TaskStage_RampFloat(last_l, left, TASK_MODE4_ARC_TARGET_STEP);
		v_target_r = TaskStage_RampFloat(last_r, right, TASK_MODE4_ARC_TARGET_STEP);
		last_l = v_target_l;
		last_r = v_target_r;

		if(Gray_CenterOn()) {
			if(task_stage_line_ticks < TASK_MODE4_LINE_CENTER_ARM_TICKS) {
				task_stage_line_ticks++;
			}
		}
		task_stage_lost_ticks = 0;
	}

	if(task_stage_lost_ticks >= confirm_ticks) {
		TaskStage_FinishPoint(start_flag, success_flag);
	}
}

/* After the first Mode2 semicircle, stop using a fixed differential trim.
   Re-aim to the Mode2 start heading + 180deg, then hand off to the C->D straight. */
static void TaskStage_RunPullback(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	float target_yaw;
	float target_error;
	float turn_cmd;

	TaskStage_Begin(id);
	task_stage_turn_ticks++;

	if(mode2_start_yaw_valid == 0U) {
		mode2_start_yaw = task_stage_start_yaw;
		mode2_start_yaw_valid = 1;
	}

	target_yaw = mode2_start_yaw + TASK_MODE2_C_EXIT_TARGET_DEG;
	target_error = TaskStage_AngleDelta(target_yaw, angle.z);

	if(Speed_AbsFloat(target_error) <= TASK_MODE2_C_EXIT_YAW_TOL_DEG) {
		TaskStage_StopTargets();
		Flag.Start_Car = 0;
		if(task_stage_wait_ticks < TASK_MODE2_C_EXIT_YAW_STABLE_TICKS) {
			task_stage_wait_ticks++;
		}
		if(task_stage_wait_ticks >= TASK_MODE2_C_EXIT_YAW_STABLE_TICKS) {
			TaskStage_FinishStopHandoff(start_flag, success_flag);
		}
		return;
	}

	task_stage_wait_ticks = 0;
	if(task_stage_turn_ticks >= TASK_MODE2_C_EXIT_TURN_TIMEOUT_TICKS) {
		TaskStage_FinishStopHandoff(start_flag, success_flag);
		return;
	}

	turn_cmd = -TASK_MODE2_C_EXIT_YAW_KP_CMPS * target_error;
	turn_cmd = Xianfu_float(turn_cmd, TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS);
	if(Speed_AbsFloat(turn_cmd) < TASK_MODE2_C_EXIT_TURN_MIN_CMPS) {
		turn_cmd = (turn_cmd < 0.0f) ? -TASK_MODE2_C_EXIT_TURN_MIN_CMPS : TASK_MODE2_C_EXIT_TURN_MIN_CMPS;
	}

	Flag.Start_Car = 1;
	speed_setup = TASK_MODE2_TURN_FORWARD_BIAS_CMPS;
	v_target_l = Speed_LimitFloat(TASK_MODE2_TURN_FORWARD_BIAS_CMPS + turn_cmd, 0.0f, TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS);
	v_target_r = Speed_LimitFloat(TASK_MODE2_TURN_FORWARD_BIAS_CMPS - turn_cmd, 0.0f, TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS);
}

static void TaskStage_RunWait(uint8_t id, uint8_t *start_flag, uint8_t *success_flag)
{
	uint16_t wait_ticks = (id == TASK_STAGE_M2_WAIT_D) ? TASK_MODE2_D_WAIT_TICKS : TASK_POINT_WAIT_TICKS;

	TaskStage_Begin(id);
	TaskStage_StopTargets();
	Flag.Start_Car = 0;

	task_stage_wait_ticks++;
	if (task_stage_wait_ticks >= wait_ticks) {
		*start_flag = 0;
		*success_flag = 1;
		task_stage_id = 0;
		task_stage_wait_ticks = 0;
		task_stage_line_ticks = 0;
		task_stage_lost_ticks = 0;
	}
}

void TIMG0_IRQHandler(void)	//10ms
{
	DL_TimerG_clearInterruptStatus(TIMER_0_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
#if defined(CONTEST_YEAR) && (CONTEST_YEAR == 2022)
	/* The 2022 targets use only the common wheel-speed loop.  The proven 2024
	   task-stage path below is compiled unchanged for Car-2024. */
	VehicleSpeed_Tick10ms();
	return;
#endif
	if(Motor_Test_OpenLoop_IsActive())
	{
		return;
	}
	if(Mode1_PID_Test_IsActive())
	{
		Mode1_PID_Test_10ms();
		return;
	}
	if(Flag.Start_duty_1)
	{
		Flag.Success_duty_1 = 0;
		TaskStage_RunMode1Straight(TASK_STAGE_M1_AB,
								   &Flag.Start_duty_1, &Flag.Success_duty_1);
	}
	else if(Flag.Start_duty2_1)
	{
		Flag.Success_duty2_1 = 0;
		TaskStage_RunMode2Straight(TASK_STAGE_M2_AB,
								   &Flag.Start_duty2_1, &Flag.Success_duty2_1);
		if(Flag.Success_duty2_1) {
			Flag.Success_duty2_1 = 0;
			Param.Send2_Step = 1;
			Flag.Start_duty2_2 = 1;
		}
	}
	else if(Flag.Start_duty2_7 == 1)
	{
		Flag.Success_duty2_7 = 0;
		TaskStage_RunWait(TASK_STAGE_M2_WAIT_B, &Flag.Start_duty2_7, &Flag.Success_duty2_7);
	}
	else if(Flag.Start_duty2_2 == 1)
	{
		Flag.Success_duty2_2 = 0;
		TaskStage_RunLineFollow(TASK_STAGE_M2_BC_ARC, &Flag.Start_duty2_2, &Flag.Success_duty2_2, 0U);
		if(Flag.Success_duty2_2) {
			Flag.Success_duty2_2 = 0;
			Param.Send2_Step = 2;
			Flag.Start_duty2_3 = 1;
		}
	}
	else if(Flag.Start_duty2_3)
	{
		Flag.Success_duty2_3 = 0;
		TaskStage_RunPullback(TASK_STAGE_M2_C_PULLBACK, &Flag.Start_duty2_3, &Flag.Success_duty2_3);
		if(Flag.Success_duty2_3) {
			Flag.Success_duty2_3 = 0;
			Param.Send2_Step = 3;
			Flag.Start_duty2_4 = 1;
		}
	}
	else if(Flag.Start_duty2_4)
	{
		Flag.Success_duty2_4 = 0;
		TaskStage_RunMode2Straight(TASK_STAGE_M2_CD,
								   &Flag.Start_duty2_4, &Flag.Success_duty2_4);
		if(Flag.Success_duty2_4) {
			Flag.Success_duty2_4 = 0;
			Param.Send2_Step = 5;
			Flag.Start_duty2_6 = 1;
		}
	}
	else if(Flag.Start_duty2_6 == 1)
	{
		Flag.Success_duty2_6 = 0;
		TaskStage_RunWait(TASK_STAGE_M2_WAIT_D, &Flag.Start_duty2_6, &Flag.Success_duty2_6);
		if(Flag.Success_duty2_6) {
			Flag.Success_duty2_6 = 0;
			Param.Send2_Step = 4;
			Flag.Start_duty2_5 = 1;
		}
	}
	else if(Flag.Start_duty2_5)
	{
		Flag.Success_duty2_5 = 0;
		TaskStage_RunLineFollow(TASK_STAGE_M2_DA_ARC, &Flag.Start_duty2_5, &Flag.Success_duty2_5, 1U);
	}
	else if(Flag.Start_duty4_0 == 1)
	{
		Flag.Success_duty4_0 = 0;
		TaskStage_RunMode4StartTurn(TASK_STAGE_M4_START_TURN,
								&Flag.Start_duty4_0, &Flag.Success_duty4_0);
		if(Flag.Success_duty4_0) {
			Flag.Success_duty4_0 = 0;
			Param.Send4_Step = 1;
			Flag.Start_duty4_1 = 1;
		}
	}
	else if(Flag.Start_duty4_1 == 1)
	{
		Flag.Success_duty4_1 = 0;
		TaskStage_RunMode4Straight(TASK_STAGE_M4_AC_STRAIGHT,
								   &Flag.Start_duty4_1, &Flag.Success_duty4_1);
		if(Flag.Success_duty4_1) {
			Flag.Success_duty4_1 = 0;
			Param.Send4_Step = 2;
			Flag.Start_duty4_2 = 1;
		}
	}
	else if(Flag.Start_duty4_2 == 1)
	{
		Flag.Success_duty4_2 = 0;
		TaskStage_RunMode4Entry(TASK_STAGE_M4_ENTRY_LEFT,
								&Flag.Start_duty4_2, &Flag.Success_duty4_2, 1U);
		if(Flag.Success_duty4_2) {
			Flag.Success_duty4_2 = 0;
			Param.Send4_Step = 3;
			Flag.Start_duty4_3 = 1;
		}
	}
	else if(Flag.Start_duty4_3 == 1)
	{
		Flag.Success_duty4_3 = 0;
		TaskStage_RunMode4Arc(TASK_STAGE_M4_CB_LINE,
							  &Flag.Start_duty4_3, &Flag.Success_duty4_3, 0U);
		if(Flag.Success_duty4_3) {
			Flag.Success_duty4_3 = 0;
			Param.Send4_Step = 4;
			Flag.Start_duty4_4 = 1;
		}
	}
	else if(Flag.Start_duty4_4 == 1)
	{
		Flag.Success_duty4_4 = 0;
		TaskStage_RunMode4MidTurn(TASK_STAGE_M4_MID_TURN,
								  &Flag.Start_duty4_4, &Flag.Success_duty4_4);
		if(Flag.Success_duty4_4) {
			Flag.Success_duty4_4 = 0;
			Param.Send4_Step = 5;
			Flag.Start_duty4_5 = 1;
		}
	}
	else if(Flag.Start_duty4_5 == 1)
	{
		Flag.Success_duty4_5 = 0;
		TaskStage_RunMode4Straight(TASK_STAGE_M4_BD_STRAIGHT,
								   &Flag.Start_duty4_5, &Flag.Success_duty4_5);
		if(Flag.Success_duty4_5) {
			Flag.Success_duty4_5 = 0;
			Param.Send4_Step = 6;
			Flag.Start_duty4_6 = 1;
		}
	}
	else if(Flag.Start_duty4_6 == 1)
	{
		Flag.Success_duty4_6 = 0;
		TaskStage_RunMode4Arc(TASK_STAGE_M4_DA_LINE,
							  &Flag.Start_duty4_6, &Flag.Success_duty4_6, 1U);
		if(Flag.Success_duty4_6) {
			Flag.Success_duty4_6 = 0;
			mode4_lap_count++;
			if((uint8_t)mode4_lap_count < TASK_MODE4_TOTAL_LAPS) {
				Param.Send4_Step = 0;
				Flag.Start_duty4_0 = 1;
			} else {
				TaskStage_StopTargets();
				Flag.Start_Car = 0;
				Flag.park_on = 1;
				Flag.task_start = 0;
				task_num = 0;
				Param.Send4_Step = 0;
				mode4_lap_count = 0;
			}
		}
	}
	else if(Flag.Start_duty3_0 == 1)	//(3) ��������ת45�Ȳ��ȶ�
	{
		Flag.Success_duty3_0 = 0;
		TaskStage_RunMode3StartTurn(TASK_STAGE_M3_START_TURN,
								&Flag.Start_duty3_0, &Flag.Success_duty3_0);
	}	
	else if(Flag.Start_duty3_1 == 1)	//ģʽ3/4��״̬��
	{
		if(task_num == 3)   /* unified: both modes use the grayscale path (else-branch below is dead) */
		{
			Flag.Success_duty3_1 = 0;
			TaskStage_RunMode3Straight(TASK_STAGE_M3_AC_STRAIGHT,
									   &Flag.Start_duty3_1, &Flag.Success_duty3_1);
			if(Flag.Success_duty3_1) {
				Flag.Success_duty3_1 = 0;
				Param.Send3_Step = 4;
				Flag.Start_duty3_5 = 1;
			}
		}
		else
		{
		Flag.Start_Car  = 1;
		Flag.Success_duty3_1 = 0;		
		auto_track_hold(point_actual,point_C,mode3_ac_yaw);   /* A->C: hold post-turn heading, no re-aim */
//		if(L < distance || ABS(gray_status) <= 10)
	//	if(L < distance ||Flag.gray_worse == 0)
		if(gray_state.state && ((Num2 - Start_duty3_3_cnt) > 1))	//״̬�ж�
		{
			gray_cnt++;
			if(L < distance&&gray_cnt>2)
			{
							gray_cnt = 0;
				Flag.yaw_loss_ahead = 0;
	//			v_target_l = 0;
	//			v_target_r = 0;			
					Flag.yaw_loss = 0;
				Flag.beep_on = 1;		
				Start_duty3_3_cnt = Num2;
				//Flag.Start_Car  = 0;	
				Flag.Start_duty3_1 = 0;
				Flag.Success_duty3_1 = 1;		
			}
		}
			else if(L < 5.f)
			{
				if(Flag.yaw_loss == 0)	
				{
					Flag.yaw_loss = 1;
					yaw_angle = angle.z;
				}
				if((yaw_angle - angle.z) < 10&&(yaw_angle - angle.z) >0)
				{
					Flag.yaw_loss_ahead = 1;
				}
				if(Flag.yaw_loss_ahead)
				{
					v_target_l = 10.0f;
					v_target_r = 15.0f;					
				}
				else
				{
							v_target_l = -10.0f;
							v_target_r = 10.0f;
				}
			}
	}
	}
	else if(Flag.Start_duty3_5 == 1)	//ģʽ3/4��״̬��
	{
		if(task_num == 3)
		{
			Flag.Success_duty3_5 = 0;
			TaskStage_RunMode3Entry(TASK_STAGE_M3_ENTRY_LEFT,
									&Flag.Start_duty3_5, &Flag.Success_duty3_5, 1U);
			if(Flag.Success_duty3_5) {
				Flag.Success_duty3_5 = 0;
				Param.Send3_Step = 1;
				Flag.Start_duty3_2 = 1;
			}
		}
		else
		{
		Flag.Start_Car  = 1;
		Flag.Success_duty3_5 = 0;		
		v_target_l = -10.0f;
		v_target_r = 15.0f;
//		Flag.beep_on = 1;
		if(gray_state.state)//(gray_state.state <8 && gray_state.state!= 0)
		{
						gray_cnt = 0;

//			Flag.beep_on = 1;	
			Start_duty3_3_cnt = Num2;
			v_target_l = 0;
			v_target_r = 0;
			//Flag.Start_Car  = 0;
			Flag.Start_duty3_5 = 0;
			Flag.Success_duty3_5 = 1;			
		}	
		}
	}

	else if(Flag.Start_duty3_2 == 1)	//(3) first LEFT line-follow: A -> D
	{
		if(task_num == 3)
		{
			Flag.Success_duty3_2 = 0;
			TaskStage_RunMode3Arc(TASK_STAGE_M3_CB_LINE,
									&Flag.Start_duty3_2, &Flag.Success_duty3_2, 0U);   /* C->B left arc */
		}
		else
		{
		//speed_setup = 70; 
		Flag.Start_Car  = 1;
		Flag.Success_duty3_2 = 0;
		sdk_duty_run(point_actual,point_B);	//��Ŀ�������ѭ����?
//		if( distance_inter >= 105 + distance_point)
		if(((Num2 - Start_duty3_3_cnt) > 1 &&  Flag.gray_worse==1)&&(sqrt((point_B[1] - point_actual[1]) * (point_B[1] - point_actual[1]) + (point_B[0] - point_actual[0]) * (point_B[0] - point_actual[0]))<distance))//||sqrt((point_B[1] - point_actual[1]) * (point_B[1] - point_actual[1]) + (point_B[0] - point_actual[0]) * (point_B[0] - point_actual[0]))<distance
		{
			Flag.gray_worse = 0;	
			Flag.beep_on = 1;
			gray_cnt = 0;

			//Flag.Start_Car  = 0;
			Flag.Start_duty3_2 = 0;
			Flag.Success_duty3_2 = 1;
			Start_duty3_3_cnt = Num2;
		}
//		else if(L < 7.5)
//			{
//				v_target_l = 5;
//				v_target_r = -5;
//			}
		}
	}
	else if(Flag.Start_duty3_7 == 1)	//ģʽ3/4��״̬��
	{
		if(task_num == 3)
		{
			Flag.Success_duty3_7 = 0;
			TaskStage_RunMode3MidTurn(TASK_STAGE_M3_MID_TURN,
									  &Flag.Start_duty3_7, &Flag.Success_duty3_7);
		}
		else
		{
		Flag.Start_Car  = 1;
		Flag.Success_duty3_7 = 0;		
		v_target_l = -30.0f;
		v_target_r = 40.0f;

		if(ABS(angle.z) < 150)
		{
			Start_duty3_3_cnt = Num2;
			gray_cnt = 0;

			//Flag.Start_Car  = 0;
			Flag.Start_duty3_7 = 0;
			Flag.Success_duty3_7 = 1;		
		}	

		}
	}	
	else if(Flag.Start_duty3_3 == 1)	//(3) B -> D 40s   Send3_Step = 8
	{
		if(task_num == 3)   /* unified: both modes use the grayscale path (else-branch below is dead) */
		{
			Flag.Success_duty3_3 = 0;
			TaskStage_RunMode3Straight(TASK_STAGE_M3_BD_STRAIGHT,
									   &Flag.Start_duty3_3, &Flag.Success_duty3_3);
			if(Flag.Success_duty3_3) {
				Flag.Success_duty3_3 = 0;
				Param.Send3_Step = 3;             /* skip the D entry-align: go straight to the D->A arc */
				Flag.Start_duty3_4 = 1;
			}
		}
		else
		{
		Flag.Start_Car  = 1;
		Flag.Success_duty3_3 = 0;		
		auto_track(point_actual,point_D);
		
		if((Num2 - Start_duty3_3_cnt) > 1 && gray_state.state)	//״̬�ж�
		{
			gray_cnt++;
			if(L < distance&&gray_cnt>2)
			{
				Flag.beep_on = 1;	
			gray_cnt = 0;
					Flag.yaw_loss = 0;


				Flag.Start_duty3_3 = 0;
				Flag.Success_duty3_3 = 1;			
				Start_duty3_3_cnt = Num2;
			}
		}		
			else if(L < 5.f)
			{
				if(Flag.yaw_loss == 0)	
				{
					Flag.yaw_loss = 1;
					yaw_angle = angle.z;
				}
			float err = (yaw_angle - angle.z);
				if(err >180)
				{
					err -= 360;
				}
				if(err<0 && err>-10)
				{
					Flag.yaw_loss_ahead = 1;
				}
				if(Flag.yaw_loss_ahead)
				{
					v_target_l = 15.0f;
					v_target_r = 10.0f;					
				}
				else
				{
							v_target_l = 10.0f;
							v_target_r = -10.0f;
				}
			}
		}
	}	

	else if(Flag.Start_duty3_4 == 1)	//(3) second RIGHT line-follow: B -> C
	{
		if(task_num == 3)
		{
			Flag.Success_duty3_4 = 0;
			TaskStage_RunMode3Arc(TASK_STAGE_M3_DA_LINE,
									&Flag.Start_duty3_4, &Flag.Success_duty3_4, 1U);   /* D->A right arc */
		}
		else
		{
		//speed_setup = 70; 
		Flag.Start_Car  = 1;
		Flag.Success_duty3_4 = 0;
		sdk_duty_run(point_actual,point_A);	//��Ŀ�������ѭ����?
//		if( distance_inter >= 105 + distance_point)
		if(((Num2 - Start_duty3_3_cnt) > 1 && Flag.gray_worse == 1))// &&sqrt((point_A[1] - point_actual[1]) * (point_A[1] - point_actual[1]) + (point_A[0] - point_actual[0]) * (point_A[0] - point_actual[0]))<distance
		{			gray_cnt = 0;

			Flag.gray_worse = 0;
			Flag.beep_on = 1;
			v_target_l = 0;
			v_target_r = 0;	
			//Flag.Start_Car  = 0;
			Flag.Start_duty3_4 = 0;
			Flag.Success_duty3_4 = 1;
		}
	
		}
	}	

		get_wheel_speed();	//��ȡ�����ٶ�
		speed_control();	//���������ٶȻ�
		nmotor_output();	//������ֵ��PWM
	
	
	  /* �ٶȻ��������?*/
//	get_wheel_speed();
//	speed_control();
//	nmotor_output();
	
		/* �ٶ�λ�ô����������?*/
//	get_wheel_speed();


//	nmotor_output();	
	
		/* �ٶȻ��������?*/
//	Yaw_control(yaw_target);
//	get_wheel_speed();
//	speed_control();
//	nmotor_output();	
	
	/* �Ҷ�ѭ���������?*/
//	  get_wheel_speed(); 
//		sdk_duty_run();
//		nmotor_output();	

	/* ����ͷѭ���������?*/
//	  get_wheel_speed(); 
//		//sdk_duty_run();
//		openmv_duty_run();
//		nmotor_output();
}
