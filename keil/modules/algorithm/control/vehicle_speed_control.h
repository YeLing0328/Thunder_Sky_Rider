#ifndef VEHICLE_SPEED_CONTROL_H
#define VEHICLE_SPEED_CONTROL_H

#include <stdbool.h>
#include "hal_encode.h"

extern float v_target_l, v_target_r;
extern float speed_kp_l, speed_ki_l, speed_kp_r, speed_ki_r;
extern float speed_integral[WHEEL_NUM], speed_output[WHEEL_NUM];
extern float left_pwm, right_pwm;
extern float add_limit[WHEEL_NUM];

void VehicleSpeed_Init(void);
void VehicleSpeed_SetTarget(float left_cmps, float right_cmps);
void VehicleSpeed_Stop(void);
void VehicleSpeed_Tick10ms(void);
bool VehicleSpeed_FeedbackFault(void);

/* Compatibility API retained for the proven 2024 call sites. */
void speed_control(void);
void nmotor_output(void);

#endif
