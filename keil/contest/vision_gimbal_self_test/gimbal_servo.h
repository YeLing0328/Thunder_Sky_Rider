#ifndef GIMBAL_SERVO_H
#define GIMBAL_SERVO_H

void GimbalServo_Init(void);
void GimbalServo_StopPan(void);
void GimbalServo_Track(float error_x, float error_y);
float GimbalServo_GetPanPulseUs(void);
float GimbalServo_GetTiltPulseUs(void);

#endif
