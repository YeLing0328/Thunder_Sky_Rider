/*******************************************************************************
 * hal_gray.c -- grayscale (line) sensor read + line-position estimate
 *
 * 2WD line follower: 7 grayscale channels stored in PHYSICAL order on bit1..bit7.
 * Layout (left -> right):
 *   OUT1 bit1 PB21 | OUT2 bit2 PA28 | OUT3 bit3 PA15 | OUT4 bit4 PA24 |
 *   OUT5 bit5 PB4  | OUT6 bit6 PB5  | OUT7 bit7 PB6
 *
 * Each lit channel contributes its weight; gray_status = weighted average of the
 * lit channels. Left = negative, center = 0, right = positive.
 ******************************************************************************/
#include "hal_gray.h"
#include "ti/driverlib/dl_gpio.h"
#include "mt_flag.h"

_gray_state gray_state;                       /* raw sensor bitfield, bit1..bit7 = 7 channels */
float gray_status = 0, gray_status_backup = 0;/* current / last line-position estimate */
uint32_t gray_status_worse = 0;               /* consecutive bad-reading counter */
char stop_flag = 0;

/* per-channel weights bit1..bit7, left -> right. */
#define GRAY_W_B1   (-3)   /* OUT1 PB21 leftmost  */
#define GRAY_W_B2   (-2)   /* OUT2 PA28           */
#define GRAY_W_B3   (-1)   /* OUT3 PA15           */
#define GRAY_W_B4   ( 0)   /* OUT4 PA24 center    */
#define GRAY_W_B5   ( 1)   /* OUT5 PB4            */
#define GRAY_W_B6   ( 2)   /* OUT6 PB5            */
#define GRAY_W_B7   ( 3)   /* OUT7 PB6 rightmost  */

#define GRAY_CH6_BLACK_CONFIRM_COUNT  (3u)

/* Read all grayscale channels and update the line-position estimate gray_status.
 * Called from the 5ms timer (TIMG6). */
void gray_12data_read(void)
{
	int32_t sum = 0;
	uint8_t cnt = 0;
	uint8_t ch6_raw;
	static uint8_t ch6_black_count = 0;

	gray_state.state = 0;
	/* 7 sensors in physical order left -> right on bit1..bit7. */
	gray_state.gray.bit1  = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_21) != 0 ? 0x01 : 0x00;  /* OUT1 PB21 left   */
	gray_state.gray.bit2  = DL_GPIO_readPins(GPIOA, DL_GPIO_PIN_28) != 0 ? 0x01 : 0x00;  /* OUT2 PA28        */
	gray_state.gray.bit3  = DL_GPIO_readPins(GPIOA, DL_GPIO_PIN_15) != 0 ? 0x01 : 0x00;  /* OUT3 PA15        */
	gray_state.gray.bit4  = 0;                                                          /* OUT4 fixed white */
	gray_state.gray.bit5  = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_4)  != 0 ? 0x01 : 0x00;  /* OUT5 PB4         */
	ch6_raw               = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_5)  != 0 ? 0x01 : 0x00;  /* OUT6 PB5         */
	if (ch6_raw)
	{
		if (ch6_black_count < GRAY_CH6_BLACK_CONFIRM_COUNT)
		{
			ch6_black_count++;
		}
	}
	else
	{
		ch6_black_count = 0;
	}
	gray_state.gray.bit6  = (ch6_black_count >= GRAY_CH6_BLACK_CONFIRM_COUNT) ? 0x01 : 0x00;
	gray_state.gray.bit7  = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_6)  != 0 ? 0x01 : 0x00;  /* OUT7 PB6 right   */
	gray_state.gray.bit8  = 0;
	gray_state.gray.bit9  = 0;
	gray_state.gray.bit10 = 0;
	gray_state.gray.bit11 = 0;
	gray_state.gray.bit12 = 0;

	/* Weighted line position: sum(weights of lit channels) / (count of lit channels). */
	if (gray_state.gray.bit1)  { sum += GRAY_W_B1;  cnt++; }
	if (gray_state.gray.bit2)  { sum += GRAY_W_B2;  cnt++; }
	if (gray_state.gray.bit3)  { sum += GRAY_W_B3;  cnt++; }
	if (gray_state.gray.bit4)  { sum += GRAY_W_B4;  cnt++; }
	if (gray_state.gray.bit5)  { sum += GRAY_W_B5;  cnt++; }
	if (gray_state.gray.bit6)  { sum += GRAY_W_B6;  cnt++; }
	if (gray_state.gray.bit7)  { sum += GRAY_W_B7;  cnt++; }

	gray_status_backup = gray_status;
	if (cnt == 0)            /* line lost: keep last position */
	{
		gray_status = gray_status_backup;
		gray_status_worse++;
	}
	else if (cnt >= 7)      /* all channels lit: crossing / lifted -> treat as centered */
	{
		gray_status = 0;
		gray_status_worse++;
	}
	else                     /* normal reading: weighted-average position */
	{
		gray_status = (float)sum / (float)cnt;
		if (gray_status_worse) gray_status_worse /= 2;
	}

	if (gray_status_worse > 25)
	{
		Flag.gray_worse = 1;
	}
	else
	{
		Flag.gray_worse = 0;
	}
}
