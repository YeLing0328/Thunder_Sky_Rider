
#include "ti/driverlib/dl_gpio.h"
#include "hal_encode.h"
#include "imu_filter.h"                  // Device header
#include "math.h"
#include "hal_jy62.h"
/* 锟斤拷锟斤拷锟斤拷锟解部锟叫讹拷说锟斤拷锟斤拷
 * enc_cnt[0]=RF(PB8/9)    enc_cnt[1]=LF(PA29/30)
	 * enc_cnt[2]=LR(PB2/3)  enc_cnt[3]=RR(PB20/PA22)
 */
volatile int32_t enc_cnt[4];

void hal_Encoder_Init(void)
{
	  /* GPIOA/GPIOB锟斤拷锟斤拷锟斤拷锟叫断撅拷锟斤拷锟斤拷GROUP1锟斤拷锟介，锟街憋拷使锟斤拷A/B锟剿匡拷锟叫断★拷 */
	  NVIC_EnableIRQ(GPIOA_INT_IRQn);	//使锟斤拷GPIOA/GPIOB锟斤拷锟斤拷锟斤拷锟叫讹拷
	  NVIC_EnableIRQ(GPIOB_INT_IRQn);	//使锟斤拷GPIOB锟斤拷锟斤拷锟斤拷锟叫讹拷
	  /* [keep] encoder edges highest priority(0): preempt TIMG6 _IMU(5ms SPI),
	     else edges dropped at speed -> wheel speed reads low/jumpy (M0 has _IMU, M0-1 does not) */
	  NVIC_SetPriority(GPIOA_INT_IRQn, 0);
	  NVIC_SetPriority(GPIOB_INT_IRQn, 0);
}


void GROUP1_IRQHandler(void)
{
		uint32_t status,statusB,flag;
		status = DL_GPIO_getEnabledInterruptStatus(GPIOA,DL_GPIO_PIN_22);
	  DL_GPIO_clearInterruptStatus(GPIOA,status);
		status &= DL_GPIO_PIN_22;
		statusB = DL_GPIO_getEnabledInterruptStatus(GPIOB,DL_GPIO_PIN_20 | DL_GPIO_PIN_2 | DL_GPIO_PIN_3);
	  DL_GPIO_clearInterruptStatus(GPIOB,statusB);
		statusB &= (DL_GPIO_PIN_20 | DL_GPIO_PIN_2 | DL_GPIO_PIN_3);

//锟斤拷前锟街憋拷锟斤拷锟斤拷
  if(((status & DL_GPIO_PIN_29) == DL_GPIO_PIN_29 )) 
	{
		if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_29) )	//锟斤拷取A锟斤拷锟狡?
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_30) == 0)
			{
			
				 enc_cnt[1] ++;
			}
			else
			{
				 enc_cnt[1] --;
			}
		}
		else	//A锟斤拷为锟酵碉拷平
		{
				if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_30))
				{
				
					 enc_cnt[1] ++;
				}
				else
				{
				
					 enc_cnt[1] --;
				}				
		}
	}
	else if(((status & DL_GPIO_PIN_30) == DL_GPIO_PIN_30 )) 
	{
		if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_30) )	//锟斤拷取B锟斤拷锟狡?
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_29))
			{
			
				 enc_cnt[1] ++;
			}
			else
			{
				 enc_cnt[1] --;
			}
		}
		else	//B锟斤拷为锟酵碉拷平
		{
				if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_29)==0)
				{
				
					 enc_cnt[1] ++;
				}
				else
				{
				
					 enc_cnt[1] --;
				}				
		}
	}		
	

  if(((statusB & DL_GPIO_PIN_8) == DL_GPIO_PIN_8 ))
	{
		if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_8) )	//状态锟叫讹拷
		{
			if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_9) == 0)
			{
			
				 enc_cnt[0] ++;
			}
			else
			{
				 enc_cnt[0] --;
			}
		}
		else	//A锟斤拷为锟酵碉拷平
		{
				if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_9))
				{
				
					 enc_cnt[0] ++;
				}
				else
				{
				
					 enc_cnt[0] --;
				}				
		}
	}
	else if(((statusB & DL_GPIO_PIN_9) == DL_GPIO_PIN_9 ))
	{
		if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_9) )	//状态锟叫讹拷
		{
			if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_8))
			{
			
				 enc_cnt[0] ++;
			}
			else
			{
				 enc_cnt[0] --;
			}
		}
		else	//B锟斤拷为锟酵碉拷平
		{
				if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_8)==0)
				{
				
					 enc_cnt[0] ++;
				}
				else
				{
				
					 enc_cnt[0] --;
				}
		}
	}

//锟斤拷锟斤拷直锟斤拷锟斤拷锟?LR) PA10/PA11
  /* LR encoder A/B on PB2/PB3 */
  if ((statusB & DL_GPIO_PIN_2) != 0U) {
    if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_2) != 0U) {
      if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_3) == 0U) enc_cnt[2]++;
      else enc_cnt[2]--;
    } else {
      if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_3) != 0U) enc_cnt[2]++;
      else enc_cnt[2]--;
    }
  } else if ((statusB & DL_GPIO_PIN_3) != 0U) {
    if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_3) != 0U) {
      if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_2) != 0U) enc_cnt[2]++;
      else enc_cnt[2]--;
    } else {
      if (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_2) == 0U) enc_cnt[2]++;
      else enc_cnt[2]--;
    }
  }

  if (0) /* legacy PA10/PA11 block disabled */
	{
		if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_2) )	// LR encoder A
		{
			if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_3) == 0)	 enc_cnt[2] ++;
			else											 enc_cnt[2] --;
		}
		else	//A锟斤拷为锟酵碉拷平
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_11))		 enc_cnt[2] ++;
			else											 enc_cnt[2] --;
		}
	}
	else if (0 && ((statusB & DL_GPIO_PIN_3) == DL_GPIO_PIN_3 ))
	{
		if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_11) )	//状态锟叫讹拷
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_10))		 enc_cnt[2] ++;
			else											 enc_cnt[2] --;
		}
		else	//B锟斤拷为锟酵碉拷平
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_10)==0)	 enc_cnt[2] ++;
			else											 enc_cnt[2] --;
		}
	}

// RR encoder: A=PB20, B=PA22
  if(((statusB & DL_GPIO_PIN_20) == DL_GPIO_PIN_20 ))
	{
		if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_20) )
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_22) == 0)	 enc_cnt[3] ++;
			else											 enc_cnt[3] --;
		}
		else
		{
			if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_22))		 enc_cnt[3] ++;
			else											 enc_cnt[3] --;
		}
	}
	else if(((status & DL_GPIO_PIN_22) == DL_GPIO_PIN_22 ))
	{
		if(DL_GPIO_readPins(GPIOA,DL_GPIO_PIN_22) )
		{
			if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_20))		 enc_cnt[3] ++;
			else											 enc_cnt[3] --;
		}
		else
		{
			if(DL_GPIO_readPins(GPIOB,DL_GPIO_PIN_20)==0)	 enc_cnt[3] ++;
			else											 enc_cnt[3] --;
		}
	}



}



sensor smartcar_imu;  //锟斤拷锟斤拷锟劫度猴拷锟斤拷坦锟斤拷锟斤拷锟斤拷锟?
encoder NEncoder;  //锟斤拷路锟斤拷锟斤拷锟斤拷原始锟斤拷锟斤拷锟斤拷锟劫讹拷锟斤拷锟斤拷

move_filter_struct left_speed_cmps,right_speed_cmps;

#define ENCODER_FEEDBACK_LPF_ALPHA 0.30f

float wheel_speed_cmps[WHEEL_NUM];
float wheel_speed_raw_cmps[WHEEL_NUM];

static float Encoder_Median3(float a, float b, float c)
{
	float t;
	if (a > b) { t = a; a = b; b = t; }
	if (b > c) { t = b; b = c; c = t; }
	if (a > b) { t = a; a = b; b = t; }
	return b;
}

static void read_all_motor_speed(void)
{
	int32_t rf_cnt;
	int32_t lf_cnt;
	int32_t lr_cnt;
	int32_t rr_cnt;
	float speed_scale = (2.0f * pi * wheel_radius_cm) /
						(left_motor_period_ms * 0.001f * pulse_num_per_circle);
	/* Per-wheel balance only. Overall scale lives in pulse_num_per_circle
	   (new motor: 11PPR x4 quadrature x30:1 gear = 1320 cnt/rev). The old 0.50 base was a
	   leftover that halved speed/distance -> straights ran ~2x and overshot the
	   arc entry. Base is now 1.0; RF keeps its 1.28x drop-pulse compensation.
	   Verify: push the car exactly 100cm, OLED "D" should read ~100. */
	static const float cal[WHEEL_NUM] = { 1.00f, 1.28f, 1.00f, 1.00f };
	static float med_hist[WHEEL_NUM][3];
	static uint8_t med_idx = 0;
	float clean;
	uint8_t i;

	NVIC_DisableIRQ(GPIOA_INT_IRQn);
	NVIC_DisableIRQ(GPIOB_INT_IRQn);
	rf_cnt = enc_cnt[0];
	lf_cnt = enc_cnt[1];
	lr_cnt = enc_cnt[2];
	rr_cnt = enc_cnt[3];
	enc_cnt[0] = 0;
	enc_cnt[1] = 0;
	enc_cnt[2] = 0;
	enc_cnt[3] = 0;
	NVIC_EnableIRQ(GPIOA_INT_IRQn);
	NVIC_EnableIRQ(GPIOB_INT_IRQn);

	/* 2WD + caster: only rear wheels exist; positive = car forward. */
	NEncoder.left_motor_cnt = lr_cnt;
	NEncoder.right_motor_cnt = -rr_cnt;

	wheel_speed_raw_cmps[WHEEL_LF] =  (float) lf_cnt * speed_scale * cal[WHEEL_LF];
	wheel_speed_raw_cmps[WHEEL_RF] = -(float) rf_cnt * speed_scale * cal[WHEEL_RF];
	wheel_speed_raw_cmps[WHEEL_LR] =  (float) lr_cnt * speed_scale * cal[WHEEL_LR];
	wheel_speed_raw_cmps[WHEEL_RR] = -(float) rr_cnt * speed_scale * cal[WHEEL_RR];

	for (i = 0; i < WHEEL_NUM; i++) {
		med_hist[i][med_idx] = wheel_speed_raw_cmps[i];
		clean = Encoder_Median3(med_hist[i][0], med_hist[i][1], med_hist[i][2]);
		wheel_speed_cmps[i] += ENCODER_FEEDBACK_LPF_ALPHA * (clean - wheel_speed_cmps[i]);
	}

	med_idx++;
	if (med_idx >= 3) {
		med_idx = 0;
	}

	NEncoder.left_motor_speed_cmps = wheel_speed_cmps[WHEEL_LR];
	NEncoder.right_motor_speed_cmps = wheel_speed_cmps[WHEEL_RR];
	NEncoder.left_motor_speed_rpm = NEncoder.left_motor_speed_cmps /
									(2.0f * pi * wheel_radius_cm) * 60.0f;
	NEncoder.right_motor_speed_rpm = NEncoder.right_motor_speed_cmps /
									 (2.0f * pi * wheel_radius_cm) * 60.0f;
}
float distance_inter=0,distance_l=0,distance_r=0,distance_point = 0;
float distance_x = 0,distance_y = 0;
float point_A[2],point_B[2],point_C[2],point_D[2],point_actual[2];

float actual_position_l=0,actual_position_r=0;
void get_wheel_speed(void)
{
	read_all_motor_speed();

#if !defined(CONTEST_LINE_SELF_TEST) && !defined(CONTEST_VISION_GIMBAL_SELF_TEST)
	smartcar_imu.left_motor_speed_cmps = NEncoder.left_motor_speed_cmps;
	smartcar_imu.right_motor_speed_cmps = NEncoder.right_motor_speed_cmps;
	smartcar_imu.average_speed_cmps = 0.5f * (smartcar_imu.left_motor_speed_cmps +
									  smartcar_imu.right_motor_speed_cmps);
	smartcar_imu.state_estimation.speed = smartcar_imu.average_speed_cmps;

	point_actual[0] += smartcar_imu.state_estimation.speed * cos(pi / 180 * imu.yaw) * 0.01f;
	point_actual[1] += smartcar_imu.state_estimation.speed * sin(pi / 180 * imu.yaw) * 0.01f;

	smartcar_imu.state_estimation.distance += smartcar_imu.state_estimation.speed * 5.0f;
#endif

	actual_position_l += NEncoder.left_motor_speed_cmps * 10.0f;
	actual_position_r += NEncoder.right_motor_speed_cmps * 10.0f;
	distance_l = actual_position_l / 1000;
	distance_r = actual_position_r / 1000;
	distance_inter = (distance_l + distance_r) * 0.5f;
}
