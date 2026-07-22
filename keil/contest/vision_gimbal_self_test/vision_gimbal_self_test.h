#ifndef VISION_GIMBAL_SELF_TEST_H
#define VISION_GIMBAL_SELF_TEST_H

#include <stdint.h>

typedef enum {
    VG_STOPPED = 0,
    VG_COUNTDOWN,
    VG_WAIT_TARGET,
    VG_TRACKING,
    VG_TARGET_LOST,
    VG_FAULT
} VisionGimbalState;

void VisionGimbal_Init(void);
void VisionGimbal_Start(void);
void VisionGimbal_Stop(void);
void VisionGimbal_Tick10ms(void);
uint8_t VisionGimbal_IsRunning(void);
VisionGimbalState VisionGimbal_GetState(void);
uint16_t VisionGimbal_GetCountdownMs(void);

#endif
