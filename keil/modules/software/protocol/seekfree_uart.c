/*******************************************************************************
  * @����      �� wangming
  * @wechat    :DeepCoderMing
  * @qq      �� 3201935299
  * @����      �� 2025��05��01��
  * @��Ȩ����  �� �����ο�ѧϰ��δ��������ֹ����
********************************************************************************/
#include "seekfree_uart.h"
#include "seekfree_assistant.h"
#include "mt_test.h"
#include "hal_encode.h"
#include "hal_at24c02.h"
#include "hal_gray.h"
#include "hal_at24c02.h"
#include "mt_flag.h"
#include "hal_jy62.h"
#include "user_interrupt.h"
#include "imu_filter.h"                  // Device header
#include "mt_test.h"
#include "2024DS_Duty.h"
#include "hal_vofa.h"
#include "vofa_pid_rx.h"
#include "app.h"

/* VOFA+ telemetry send divider. uartwork() runs at 100Hz (OS tick 10ms, period=1),
 * so VOFA_TX_DIV=10 -> ~10Hz. Values are scaled before sending and
 * the FireWater formatter is compact, so the 9600 link stays usable. Raise this
 * number to slow the waveform / free CPU; lower it only if the menu still feels
 * responsive. */
#define VOFA_TX_DIV   10U
#define VOFA_GRAY_ANALOG_MODE  0U

static float vofa_limit(float v, float lo, float hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}
void  uartint(void)
{
    seekfree_assistant_init();
// ��ʼ���������ʾ�����Ľṹ��?

    seekfree_assistant_oscilloscope_data.data[0] = 0;
    seekfree_assistant_oscilloscope_data.data[1] = 0;
    seekfree_assistant_oscilloscope_data.data[2] = 0;
    seekfree_assistant_oscilloscope_data.data[3] = 0;
    seekfree_assistant_oscilloscope_data.data[4] = 0;
    seekfree_assistant_oscilloscope_data.data[5] = 0;
    seekfree_assistant_oscilloscope_data.data[6] = 0;
    seekfree_assistant_oscilloscope_data.data[7] = 0;
        // ͨ����������?��
    seekfree_assistant_oscilloscope_data.channel_num = 8;
}

void  uartwork(void)
{
    vofa_pid_rx_poll();
    seekfree_assistant_data_analysis();
	
    // ����
    for (uint8_t i = 0; i < SEEKFREE_ASSISTANT_SET_PARAMETR_COUNT; i++)
    {
        // ���±�־λ
        if (seekfree_assistant_parameter_update_flag[i])
        {
            seekfree_assistant_parameter_update_flag[i] = 0;
						//seekfree_assistant_oscilloscope_data.data[4] = seekfree_assistant_parameter[i];	
                switch (i)
                {
                    case 0 :
                        //v_target_l = seekfree_assistant_parameter[0];
										turn_kp_L = seekfree_assistant_parameter[0];
//													p_target_l = seekfree_assistant_parameter[0];
//													turn_kp	=	seekfree_assistant_parameter[0];
//													data_test.value = turn_kp;
//										cam_turn_kp = seekfree_assistant_parameter[0];
//													data_test.value = cam_turn_kp;										
												//	Storage_WriteFloatNum(16,data_test);										
										
//													yaw_track_kp = seekfree_assistant_parameter[0];
//													data_test.value = yaw_track_kp;
//													Storage_WriteFloatNum(15*4,data_test);

                        break;
                    case 1 :
                        turn_kd_L = seekfree_assistant_parameter[1];
//													p_target_r = seekfree_assistant_parameter[1];
//													turn_kd	=	seekfree_assistant_parameter[1];
//													data_test.value = turn_kd;
//										cam_turn_kd = seekfree_assistant_parameter[1];
//													data_test.value = cam_turn_kp;										
												//	Storage_WriteFloatNum(20,data_test);											
//													yaw_track_kd = seekfree_assistant_parameter[1];
//													data_test.value = yaw_track_kd;										
//													Storage_WriteFloatNum(16*4,data_test);			
                        break;
                    case 2 :
                        speed_kp_l = seekfree_assistant_parameter[2];
//										position_kp = seekfree_assistant_parameter[2];
//										data_test.value = position_kp;
									//	Storage_WriteFloatNum(8,data_test);										
//										turn_kp= seekfree_assistant_parameter[2];
//														data_test.value = turn_kp;										
//													Storage_WriteFloatNum(52,data_test);									
                        break;
                    case 3 :
                        speed_ki_l = seekfree_assistant_parameter[3];
//										position_kd = seekfree_assistant_parameter[3];
//										data_test.value = position_kd;
										//Storage_WriteFloatNum(12,data_test);		
//										turn_kd = seekfree_assistant_parameter[3];
                        break;
                    case 4 :
                        speed_kp_r = seekfree_assistant_parameter[4];
                        break;
                    case 5 :
                        speed_ki_r = seekfree_assistant_parameter[5];
                        break;
                    case 6 :
												Flag.Start_Car = seekfree_assistant_parameter[6];
                        //left_pwm = seekfree_assistant_parameter[6];
                        break;
                    case 7 :
//                        yaw_target = seekfree_assistant_parameter[7]; 
//													data_test.value = speed_setup;
//													Storage_WriteFloatNum(4,data_test);
                        break;										
                }
        
            }
            // ͨ��DEBBUG���ڷ�����Ϣ

					}

	float a = atan((point_D[1] - point_actual[1])/(point_D[0] - point_actual[0]))*180/pi;//Ŀ��Ƕ�?
  float err = a -  angle.z;	
	if(err >= 180)
	{
		err = 360 - err; 
	}
	else if(err <= (-180))
	{
		err = -360 - err; 		
	}   
	extern float yaw_out[2];
	extern float position_output ;
		{
			float vofa_diag[12];

#if VOFA_GRAY_ANALOG_MODE
			vofa_diag[0]  = (float)gray_analog[0];
			vofa_diag[1]  = (float)gray_analog[1];
			vofa_diag[2]  = (float)gray_analog[2];
			vofa_diag[3]  = (float)gray_analog[3];
			vofa_diag[4]  = (float)gray_analog[4];
			vofa_diag[5]  = (float)gray_analog[5];
			vofa_diag[6]  = (float)gray_analog[6];
			vofa_diag[7]  = (float)gray_analog[7];
			vofa_diag[8]  = (float)gray_state.state;
			vofa_diag[9]  = gray_status;
			vofa_diag[10] = (float)Flag.task_start;
			vofa_diag[11] = (float)task_num;
#else
			/* Keep I2/I6/I7 unchanged for the current tuning workflow. */
			vofa_diag[0]  = (float)Flag.Start_Car;
			vofa_diag[1]  = (float)task_num;
			vofa_diag[2]  = vofa_limit(v_target_l / 10.0f, -10.0f, 10.0f);
			vofa_diag[3]  = vofa_limit(smartcar_imu.state_estimation.speed / 10.0f, -10.0f, 10.0f);
			vofa_diag[4]  = vofa_limit(smartcar_imu.left_motor_speed_cmps / 10.0f, -10.0f, 10.0f);
			vofa_diag[5]  = vofa_limit(smartcar_imu.right_motor_speed_cmps / 10.0f, -10.0f, 10.0f);
			vofa_diag[6]  = vofa_limit(speed_setup / 10.0f, -10.0f, 10.0f);
			vofa_diag[7]  = vofa_limit(v_target_r / 10.0f, -10.0f, 10.0f);
			vofa_diag[8]  = vofa_limit(left_pwm / 10.0f, -10.0f, 10.0f);
			vofa_diag[9]  = vofa_limit(right_pwm / 10.0f, -10.0f, 10.0f);
			vofa_diag[10] = (float)Flag.task_start;
			vofa_diag[11] = (float)gray_state.state;
#endif

			/* VOFA+ FireWater over UART2/PB15, 9600 8N1. */
			{
				static uint8_t vofa_tx_div = 0;
				if (++vofa_tx_div >= VOFA_TX_DIV) {
					vofa_tx_div = 0;
					vofa_send_firewater(vofa_diag, 12);
				}
			}
		}
		/* seekfree_assistant_oscilloscope_send(&seekfree_assistant_oscilloscope_data); // UART1 dead stub */
    }
