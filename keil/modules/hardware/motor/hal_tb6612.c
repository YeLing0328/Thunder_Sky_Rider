#include "ti/driverlib/dl_gpio.h"
#include "ti_msp_dl_config.h"
#include "hal_tb6612.h"
#include <ti/driverlib/dl_timera.h>

/*
 * ������������� = LF(CH0) + LR(CH2)���Ҳ� = RF(CH1) + RR(CH3)
 * ����� AIN/BIN �Ѱ�ͬ��ǰ��������һ�����(�� hal_tb6612.h)��
 * �����ٰ�ͬ��ǰ������ PWM ͨ�������ͬռ�ձȡ�
 */

/* ���� �� �������ת(LF + LR)
 * ������� ��
 *     PWM_Hight �� ��Ҫ����ĸߵ�ƽ����
 */
void Motor_Foreward_Left(uint16_t PWM_Hight)
{
	BIN1_OUT(1);
	BIN2_OUT(0);

	/* 2WD: LF (PWM_0 CH0/PB14) removed; drive only LR */
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, PWM_Hight, DL_TIMER_CC_0_INDEX);	//LR
}
/* ���� �� �������ת(LF + LR)
 * ������� ��
 *     PWM_Hight �� ��Ҫ����ĸߵ�ƽ����
 */
void Motor_Backward_Left(uint16_t PWM_Hight)
{
	BIN1_OUT(0);
	BIN2_OUT(1);
	/* 2WD: LF (PWM_0 CH0/PB14) removed; drive only LR */
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, PWM_Hight, DL_TIMER_CC_0_INDEX);	//LR
}

/* ���� �� �Ҳ�����ת(RF + RR)
 * ������� ��
 *     PWM_Hight �� ��Ҫ����ĸߵ�ƽ����
 */
void Motor_Foreward_Right(uint16_t PWM_Hight)
{
	AIN1_OUT(1);
	AIN2_OUT(0);
	/* 2WD: RF (PWM_0 CH1/PA7) removed; drive only RR */
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, PWM_Hight, DL_TIMER_CC_1_INDEX);	//RR
}

/* ���� �� �Ҳ�����ת(RF + RR)
 * ������� ��
 *     PWM_Hight �� ��Ҫ����ĸߵ�ƽ����
 */
void Motor_Backward_Right(uint16_t PWM_Hight)
{
	AIN1_OUT(0);
	AIN2_OUT(1);
	/* 2WD: RF (PWM_0 CH1/PA7) removed; drive only RR */
	DL_TimerG_setCaptureCompareValue(PWM_1_INST, PWM_Hight, DL_TIMER_CC_1_INDEX);	//RR
}
