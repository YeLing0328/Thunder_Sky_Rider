#ifndef    __HAL_GRAY_H
#define    __HAL_GRAY_H

#include "stdint.h"

#define GRAY_SENSOR_NUM 8U

typedef struct
{
    uint8_t bit1  :1;
    uint8_t bit2  :1;
    uint8_t bit3  :1;
    uint8_t bit4  :1;
    uint8_t bit5  :1;
    uint8_t bit6  :1;
    uint8_t bit7  :1;
    uint8_t bit8  :1;
    uint8_t bit9  :1;
    uint8_t bit10 :1;
    uint8_t bit11 :1;
    uint8_t bit12 :1;
} gray_flags;    /* Ganwei 8ch uses bit1..bit8; bit9..bit12 reserved/cleared */

typedef union
{
    gray_flags gray;
    uint16_t state;
}_gray_state;

extern _gray_state gray_state;
extern float gray_status;
extern char stop_flag;
extern uint16_t gray_analog[GRAY_SENSOR_NUM];
extern uint16_t gray_normal[GRAY_SENSOR_NUM];
extern uint8_t gray_frame_ready;
extern uint8_t gray_line_valid;

void gray_12data_read(void);

#endif
