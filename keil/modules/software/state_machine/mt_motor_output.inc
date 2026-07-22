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
