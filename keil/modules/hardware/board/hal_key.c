#include "ti/driverlib/dl_gpio.h"
#include "hal_key.h"
#include "hal_timer.h"
#include "drv_oled.h"
#include "hal_uart.h"
#include "mt_test.h"
#include "hal_encode.h"
#include "user_interrupt.h"
#include "string.h"
#include "hal_vofa.h"
#include "seekfree_uart.h"
#include "2024DS_Duty.h"
#include "app.h"
#include "mt_flag.h"

#include "zf_device_imu660ra.h"

KeyEvent_CallBack_t KeyScanCBS;
 

static unsigned char hal_getKey1Sta(void);
static unsigned char hal_getKey2Sta(void);
static unsigned char hal_getKey3Sta(void);
static unsigned char hal_getKey4Sta(void);
	
unsigned char (*getKeysState[KEYNUM])() = {  hal_getKey1Sta,hal_getKey2Sta,hal_getKey3Sta,hal_getKey4Sta
								};
								
  

unsigned char KeyStep[KEYNUM];								//����״̬������
unsigned short KeyScanTime[KEYNUM];							//����������ʱ
unsigned short KeyPressLongTimer[KEYNUM];						//�����ж���ʱ
unsigned short KeyContPressTimer[KEYNUM];					//����������ʱ

void hal_KeyInit(void)
{
	unsigned char i;
	KeyScanCBS = 0;
 
	for(i=0; i<KEYNUM; i++)
	{
		KeyStep[i] = KEY_STEP_WAIT;
		KeyScanTime[i] = KEY_SCANTIME;
		KeyPressLongTimer[i] = KEY_PRESS_LONG_TIME;
		KeyContPressTimer[i] = KEY_PRESS_CONTINUE_TIME;
	}
 
}
 
void hal_KeyScanCBSRegister(KeyEvent_CallBack_t pCBS)
{
	if(KeyScanCBS == 0)
	{
			KeyScanCBS = pCBS;
	}
}	

unsigned char  keys;
unsigned char send_buff1[] ={"hello,world!"};
void hal_KeyProc(void)
{
	unsigned char i,KeyState[KEYNUM];
	for(i=0; i<KEYNUM; i++)//��ѯÿ������״̬
	{	
		keys = 0; 
 
		KeyState[i] = getKeysState[i]();
		switch(KeyStep[i])//����״̬��
		{
			case KEY_STEP_WAIT:		//�ȴ�����
				if(KeyState[i])
				{
					KeyStep[i] = KEY_STEP_CLICK;	
				}
			break;
			case KEY_STEP_CLICK:				//��������
				if(KeyState[i])
				{
					if(!(--KeyScanTime[i]))  //�������
					{
						KeyScanTime[i] = KEY_SCANTIME;
						KeyStep[i] = KEY_STEP_LONG_PRESS;


						if(i == KEY_S4)
							keys = (i*5)+2;  // K4 fires CLICK_RELEASE on press
						else
							keys = (i*5)+1;
					}
				}else
				{
					KeyScanTime[i] = KEY_SCANTIME;
					KeyStep[i] = KEY_STEP_WAIT;
				}
			break;
			case KEY_STEP_LONG_PRESS:			//������ʱ
				if(KeyState[i])
				{	
					if(!(--KeyPressLongTimer[i]))
					{
						KeyPressLongTimer[i] = KEY_PRESS_LONG_TIME;
						KeyStep[i] = KEY_STEP_CONTINUOUS_PRESS;
						
						keys = (i*5)+3;
					 
					}
				}else
				{
					KeyPressLongTimer[i] = KEY_PRESS_LONG_TIME;
					KeyStep[i] = KEY_STEP_WAIT;
					if(i != KEY_S4)
						keys = (i*5)+2;
				}
			break;
			case KEY_STEP_CONTINUOUS_PRESS:
				if(KeyState[i])
				{
					if(!(--KeyContPressTimer[i]))
					{
						KeyContPressTimer[i] = KEY_PRESS_CONTINUE_TIME;
						keys = (i*5)+4;
					}
				}else
				{
					KeyStep[i] = KEY_STEP_WAIT;
					KeyContPressTimer[i] = KEY_PRESS_CONTINUE_TIME;
					if(i != KEY_S4)
						keys = (i*5)+5;
				}
				 
			break;
			 		
		}
		if(keys)
		{
			if(KeyScanCBS)
			{	 
				KeyScanCBS((KEY_VALUE_TYPEDEF)keys);
			}
		}	
	}
	{
		static unsigned char oled_top_div = 0;
		if(++oled_top_div >= 10)
		{
			oled_top_div = 0;
			LCD_clear_L(0,0);
			display_6_8_string(0,0,"Time:");	
			display_6_8_number_f1(30,0,Num2);//��ʾ�����ʱ
			display_6_8_string(120,0,"s");	//
			display_6_8_number_f1(100,0,task_num);
			display_6_8_number_f1(60,0,Param.Send3_Step);//��ʾ������
		}
	}
			//USART_SendData(USART2, 'h');
//	auto_track(point_actual,point_B);
	if(Flag.task_start == 2)
	{
		switch (task_num)//���ݲ˵�ѡ��ִ�ж�Ӧ����
		{
			case 1:
						DS2024_duty1();//ģʽ1����״̬��
					break;
			case 2:
						DS2024_duty2();//ģʽ2����״̬��
					break;		
			case 3:
						DS2024_duty3();//ģʽ3����״̬��
					break;	
			case 4:
						DS2024_duty4();//ģʽ4����״̬��
					break;			
			default:
				break;
		}		
	}	

//            imu660ra_get_acc(&acc_data);
//           imu660ra_get_gyro(&gyro_data);	
//	           printf("IMU660RA acc data: x=%5d, y=%5d, z=%5d\r\n", acc_data.x, acc_data.y, acc_data.z);
//            printf("IMU660RA gyro data:  x=%5d, y=%5d, z=%5d\r\n", gyro_data.x, gyro_data.y, gyro_data.z);
		//
			//DS2024_duty2();//ģʽ2����״̬��

		uartwork();


}

static unsigned char hal_getKey1Sta(void)
{
	return (!DL_GPIO_readPins(K1_PORT, K1_PIN));		
} 

static unsigned char hal_getKey2Sta(void)
{
	return (!DL_GPIO_readPins(K2_PORT, K2_PIN));		
}

 
static unsigned char hal_getKey3Sta(void)
{
	return (!DL_GPIO_readPins(K3_PORT, K3_PIN));		
}

static unsigned char hal_getKey4Sta(void)
{
	return (!DL_GPIO_readPins(K4_PORT, K4_PIN));		
}



//void delay_ms(unsigned int ms)
//{
//    unsigned int i, j;


//    for (i = 0; i < ms; i++)
//    {
//        for (j = 0; j < 8000; j++)
//        {


//        }
//    }
//}


//uint8_t Key_GetNum(void)
//{
//	uint8_t KeyNum = 0;
//	if(DL_GPIO_readPins(K1_PORT,K1_PIN) == 0)
//	{
//		delay_ms(20);
//		while(DL_GPIO_readPins(K1_PORT,K1_PIN) == 0);
//		delay_ms(20);
//		KeyNum = 1;
//	}
//	else if(DL_GPIO_readPins(K2_PORT,K2_PIN) == 0)
//    {
//        delay_ms(20);
//        while(DL_GPIO_readPins(K2_PORT,K2_PIN) == 0);
//        delay_ms(20);
//        KeyNum = 2;
//    }
//		else if(DL_GPIO_readPins(K3_PORT,K3_PIN) == 0)
//    {
//        delay_ms(20);
//        while(DL_GPIO_readPins(K3_PORT,K3_PIN) == 0);
//        delay_ms(20);
//        KeyNum = 3;
//    }
//		else if(DL_GPIO_readPins(K4_PORT,K4_PIN) == 0)
//    {
//        delay_ms(20);
//        while(DL_GPIO_readPins(K4_PORT,K4_PIN) == 0);
//        delay_ms(20);
//        KeyNum = 4;
//    }
//	return KeyNum;
//}
