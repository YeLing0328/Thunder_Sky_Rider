/*******************************************************************************
  * @����      �� wangming
  * @wechat    : DeepCoderMing
  * @qq        �� 3201935299
  * @����      �� 2025��05��01��
  * @˵��      �� MSPM0���ܳ�����ڣ�����ѧϰ�����ʹ�á�
********************************************************************************/
#include "ti_msp_dl_config.h"
#include "drv_oled.h"
#include "hal_led.h"
#include "hal_key.h"
#include "hal_beep.h"
#include "hal_timer.h"
#include "hal_encode.h"
#include "hal_tb6612.h"
#include "hal_uart.h"
#include "string.h"
#include "CPU.h"
#include "OS_System.h"
#include "App.h"
#include "hal_delay.h"
#include "hal_tb6612.h"
#include "mt_test.h"
#include "seekfree_uart.h"
#include "seekfree_assistant.h"
#include "move_filter.h"
#include "hal_at24c02.h"
#include "mt_flag.h"
#include "2024DS_Duty.h"
#include "zf_device_imu660ra.h"
#include "imu_filter.h"                  // Device header


int keynum = 0;
float test_eepro = 0.f;
unsigned char send_buff[] ={"hello,world!"};
uint8_t     debug_uart_buffer[64];           //���Դ���FIFO����
int main(void)
{
	SYSCFG_DL_init();//��ʼ��SysConfig���ɵ���������
	hal_CPUInit();	//��ʼ��ϵͳʱ�Ӻ�OS�ٽ����ӿ�
	hal_delay_ms(200);	/* power-on settle: let IMU power/SPI come up before init (TI board powers all modules at once). If CHIP_ID still 255, check SPI wiring PA12/PA9/PA13/PA8. */
	imu660ra_state_enum imu_init_state = imu660ra_init();	//IMU660RA init
	hal_KeyInit();
	OS_TaskInit();	//��ʼ�����������?
	hal_delay_ms(100);	/* power-on settle: let OLED VCC/charge-pump stabilize before init (fixes cold-start blank that needed several restarts). Lower toward ~10ms only if proven reliable. */
	oled_init();	//?????OLED???
	display_6_8_string(0, 0, "OLED OK" );
	display_6_8_string(0, 1, "BOOT..." );
	hal_delay_ms(300);
	{	/* ������OLED��ʾIMU��ʼ�����?CHIP_ID, ͣ��1.5s���ٽ�ѡ�� */
		unsigned char imu_id = imu660ra_read_id();
		display_6_8_string(0, 1, "IMU660RA init:");
		display_6_8_string(0, 2, (IMU660RA_STATE_NO_ERROR == imu_init_state) ? "  OK  " : " FAIL ");
		display_6_8_string(0, 3, "CHIP_ID=");
		display_6_8_number(60, 3, imu_id);
		hal_delay_ms(1500);
	}
	display_6_8_string(0, 5, "Gyro calib...");
	IIR_imu();           // [����] ��ʼ��IMU�˲�ϵ��(att_gryo_factor��)������_IMU()������?
	gyroOffsetInit();    // [����] ������ƫ�궨(�農ֹ~2s)��ԭ��ֻ��Mode3���ã�ɾģʽ������ڴ˲���?
	display_6_8_string(0, 5, "Gyro calib OK");
	ctrl_params_init();//��ʼ��ѭ�����ٶȿ��Ʋ���
	hal_Encoder_Init();	//��ʼ����·�������ⲿ�ж�
	//hal_uart1_Init();	//��ʼ��UART1��PA10/PA11����ZigBee����
	//fifo_init(&debug_uart_fifo, FIFO_DATA_8BIT, debug_uart_buffer, 64);	//��ʼ�����Դ���FIFO
	DL_TimerA_setCaptureCompareValue(PWM_0_INST,99,DL_TIMER_CC_0_INDEX);	//�ر�PWM0ͨ��0���?
  	DL_TimerA_setCaptureCompareValue(PWM_0_INST,99,DL_TIMER_CC_1_INDEX);	
	DL_TimerG_setCaptureCompareValue(PWM_1_INST,99,DL_TIMER_CC_0_INDEX);	
	DL_TimerG_setCaptureCompareValue(PWM_1_INST,99,DL_TIMER_CC_1_INDEX);	
	DL_TimerG_startCounter(PWM_1_INST);	/* start rear motor PWM timer (LR/RR on TIMG8); otherwise tasks run but wheels get no PWM */


	TIMG0_Init();	//10ms�����жϣ��ٶȻ���������
	TIMG6_Init(); //5ms�������жϣ��Ҷȡ�IMU����������ʱ

	move_filter_init(&left_speed_cmps);	//��ʼ������ٶ��˲�?
	move_filter_init(&right_speed_cmps);	//��ʼ���Ҳ��ٶ��˲�

	AppInit();
	Flag_Init();

	OS_CreatTask(OS_TASK1,hal_KeyProc,1,OS_RUN);  //����ɨ�����������?
		
	OS_CreatTask(OS_TASK2,AppProc,1,OS_RUN); //OLED�˵�ˢ��
	
	TIMG7_Init(); //start OS tick after tasks are created
	OS_Start(); //�������������ѭ��?
}
