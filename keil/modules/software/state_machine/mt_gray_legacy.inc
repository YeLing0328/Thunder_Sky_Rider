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
