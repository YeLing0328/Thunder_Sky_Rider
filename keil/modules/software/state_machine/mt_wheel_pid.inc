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
