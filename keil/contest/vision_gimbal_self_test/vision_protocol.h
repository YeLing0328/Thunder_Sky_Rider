#ifndef VISION_PROTOCOL_H
#define VISION_PROTOCOL_H

#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    uint16_t age_ms;
    uint8_t valid;
} VisionTarget;

void VisionProtocol_Init(void);
void VisionProtocol_RxByte(uint8_t byte);
void VisionProtocol_Tick10ms(void);
VisionTarget VisionProtocol_GetTarget(void);
void VisionProtocol_SendCommand(uint8_t command);
uint32_t VisionProtocol_GetGoodFrames(void);
uint32_t VisionProtocol_GetBadFrames(void);

#endif
