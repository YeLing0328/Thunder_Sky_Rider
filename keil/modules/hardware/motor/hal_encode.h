#ifndef _HAL_ENCODE_H
#define _HAL_ENCODE_H

#include <stdint.h>
#include "move_filter.h"

//**************************************************

typedef struct
{
	float speed;
	float distance;
}two_wheel_model;

typedef struct
{
	float left_motor_speed_cmps;
	float right_motor_speed_cmps;
	float average_speed_cmps;
	
	two_wheel_model state_estimation;
	
	uint8_t temperature_stable_flag;
	uint8_t imu_cal_flag;
}sensor;	


typedef struct
{
	int32_t left_motor_cnt,right_motor_cnt;//�������������ڵ���������
	float left_motor_dir,right_motor_dir; //�˶�����
	float left_motor_speed_rpm,right_motor_speed_rpm;//ת�ٵ�λתÿ����
	float left_motor_speed_cmps,right_motor_speed_cmps;//ת��c��λΪcm/s
	
}encoder;

enum
{
	WHEEL_LF = 0,
	WHEEL_RF,
	WHEEL_LR,
	WHEEL_RR,
	WHEEL_NUM
};

#define pulse_num_per_circle 1320.0f /* new motor: 11PPR x4 quadrature x30:1 gear = 1320 cnt/wheel-rev (verify with 100cm test) */

#define left_motor_period_ms 10.0f //����Ĳ�������
#define right_motor_period_ms 10.0f //����Ĳ�������

#define wheel_radius_cm 3.25f /* 6.5 cm diameter rubber wheel */

#define pi 3.1415f
extern encoder NEncoder;
extern sensor smartcar_imu;
extern float wheel_speed_cmps[WHEEL_NUM];
extern float wheel_speed_raw_cmps[WHEEL_NUM];
extern float distance_inter,distance_l,distance_r,distance_point;
extern move_filter_struct left_speed_cmps,right_speed_cmps;
extern float point_A[2],point_B[2],point_C[2],point_D[2],point_actual[2];
void hal_Encoder_Init(void);
void get_wheel_speed(void);

#endif
