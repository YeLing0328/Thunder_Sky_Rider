#ifndef    __HAL_GRAY_H
#define    __HAL_GRAY_H

#include "stdint.h"
/*****    参数定义     *******/
typedef struct
{
	uint8_t bit1	:1;
	uint8_t bit2	:1;
	uint8_t bit3	:1;
	uint8_t bit4	:1;
	uint8_t bit5	:1;
	uint8_t bit6	:1;
	uint8_t bit7	:1;
	uint8_t bit8	:1;
	uint8_t bit9	:1;
	uint8_t bit10	:1;
	uint8_t bit11	:1;
	uint8_t bit12	:1;
}gray_flags;    /* 7ch uses bit1..bit7; bit8..bit12 reserved/cleared */


typedef union    //共用体，可以利用这两个值来判断灰度传感器状态
{
	gray_flags gray;
	uint16_t state;
}_gray_state; 

extern _gray_state gray_state;                              //用于记录灰度传感器的值
extern float gray_status;
extern char stop_flag;
void gray_12data_read(void);
#endif
