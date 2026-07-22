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
