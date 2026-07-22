/*******************************************************************************
  * @����      �� wangming
  * @wechat    : DeepCoderMing
  * @qq        �� 3201935299
  * @����      �� 2025��05��01��
  * @˵��      �� �жϷ������������Ҷ�/IMU���ڲ�����������ʾ��ʱ��
********************************************************************************/
#include "user_interrupt.h"
#include "hal_uart.h"
#include "hal_led.h"
#include "hal_gray.h"
#include "zf_common_fifo.h" 
#include "seekfree_assistant.h"
#include "mt_test.h"
#include  "mt_flag.h"
#include "hal_beep.h"
#include "hal_math.h"
#include "hal_encode.h"
#include "imu_filter.h"                  // Device header
#include "vofa_pid_rx.h"
#include <ti/driverlib/dl_timerg.h>
//volatile uint8_t UART0_recevie;
int16_t error_openmv = 0,error_polarity = 0;  
//void UART_0_INST_IRQHandler(void)
//{

//		static int i = 0;	
//	
//		hal_BeepON();
//	
//    switch (DL_UART_Main_getPendingInterrupt(UART_0_INST)) {
//        case DL_UART_MAIN_IIDX_RX:
//		




//				{
//					 i=0;
//					
//					if(date_openmv[1] == 0)
//					{
//						error_polarity = - 1;
//						//hal_BeepOFF();
//					}
//					else if(date_openmv[1] == 1)
//					{
//						error_polarity =  1;
//					//	hal_BeepOFF();
//					}
//					else if(date_openmv[1] == 2)
//					{
//						//error_polarity =  0;
//						hal_BeepON();
//						Flag.Start_Car = 0;
//					}
//					
//					
//					error_openmv = date_openmv[2] * error_polarity;
//					//error_openmv = Xianfu_int(error_openmv,60);
//		
//				}					
//            DL_GPIO_togglePins(RGB_GPIO,
//                RGB_Red_Pin);
//				
//            break;
//        default:
//            break;
//    }
//}

/*zigbee*/
uint8_t  UART1_recevie;
uint8_t   debug_uart_data;

void UART_1_INST_IRQHandler(void) //UART1���Դ����ж�
{

    switch (0u) {   /* UART0(PA10/PA11)��ɾ������LR�����������ж����� */
        case DL_UART_MAIN_IIDX_RX:
//            DL_GPIO_togglePins(RGB_GPIO,
//                RGB_Red_Pin);
           UART1_recevie = 0;
        fifo_write_buffer(&debug_uart_fifo, &UART1_recevie, 1);               //д����Դ���FIFO
				
					//DL_UART_Main_transmitData(UART_1_INST, UART1_recevie);

//		//data =  USART_ReceiveData(USART3)&0xff;



//				{
//					 i=0;

//		//			l_error_data = date_openmv[1];
//		//			r_error_data = date_openmv[2];
//		//			ul_error_data = date_openmv[3];
//		//			ur_error_data = date_openmv[4];			
//				}	
            break;
        default:
            break;
    }




}

uint16_t Num1 = 0,Num2 = 0;
static uint16_t beep_on_cnt = 0,task_start_cnt = 0,park_on_cnt = 0;
void TIMG6_IRQHandler(void)//5ms�����ж�
{
		DL_TimerG_clearInterruptStatus(TIMER_1_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
		gray_12data_read();
		_IMU();  // [����] 5ms IMU660RA ��̬/ƫ������(ԭ����Mode3���ɣ�ɾģʽ���Ƶ��˴�)
		Num1++;
			/* parking indication: 3 beeps (200ms on / 200ms off x3), priority over beep_on */
			if(Flag.park_on)
			{
				park_on_cnt++;
				if(park_on_cnt <= 160)   /* 2 beeps (200ms on / 200ms off x2) */
				{
					if((park_on_cnt % 80) < 40) hal_BeepON();
					else                        hal_BeepOFF();
					RGB_Blue_open();
				}
				else
				{
					park_on_cnt = 0;
					Flag.park_on = 0;
					Flag.beep_on = 0;
					hal_BeepOFF();
					RGB_Blue_close();
				}
			}
			if(Flag.beep_on == 1 && Flag.park_on == 0)//������ʾ�����󱣳�Լ0.5s
			{
				
				beep_on_cnt++;
				hal_BeepON(); 
				RGB_Blue_open();
				if(beep_on_cnt >100)
				{

					beep_on_cnt = 0;
					Flag.beep_on = 0;
					hal_BeepOFF(); 
					RGB_Blue_close();
				}
			}	
		if(Num1 >= 200)
		{
			Num2++;
			Num1 = 0;
			if(Flag.task_start == 1)
			{
				task_start_cnt++;
				if(task_start_cnt > 1)
				{
					Flag.task_start = 2;
					task_start_cnt = 0;
				}
			}
		}
		// if(Num1%200 == 0)
		// {
		// 	Num2++;
		// 	Num1=0;
		// 	//DL_GPIO_togglePins(RGB_GPIO,RGB_Red_Pin);

		// �ɰ���ʱ�����߼��������Ϸ�1s��ʱ����ӹ�?
		// 	{
		// 			task_start_cnt++;
		// 		if(task_start_cnt > 1)
		// 		{
		// 			Flag.task_start = 2;		
		// 			task_start_cnt = 0;
		// 		}
			
		// 	}
		// }	
	
}



//volatile uint8_t UART2_recevie;
//void UART_2_INST_IRQHandler(void)
//{
//    switch (DL_UART_Main_getPendingInterrupt(UART_2_INST)) {
//        case DL_UART_MAIN_IIDX_RX:
//					
//            DL_GPIO_togglePins(RGB_GPIO,
//                RGB_Red_Pin);
//				
//            UART2_recevie = DL_UART_Main_receiveData(UART_2_INST);
//				
//            uart2_send_char(UART2_recevie);
//            break;
//        default:
//            break;
//    }
//}

void UART2_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(VOFA_UART_INST)) {
        case DL_UART_MAIN_IIDX_RX:
            while (!DL_UART_Main_isRXFIFOEmpty(VOFA_UART_INST)) {
                vofa_pid_rx_byte(DL_UART_Main_receiveData(VOFA_UART_INST));
            }
            break;
        default:
            break;
    }
}