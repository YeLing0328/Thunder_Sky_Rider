/*******************************************************************************
  * @����      �� wangming
  * @wechat    :DeepCoderMing
  * @qq      �� 3201935299
  * @����      �� 2025��05��01��
  * @��Ȩ����  �� �����ο�ѧϰ��δ��������ֹ����
********************************************************************************/
#include "hal_vofa.h"
#include "hal_uart.h"

static uint8_t vofa_buffer[VOFA_FLOAT_NUM*4+4];
static uint16_t cnt = 0;

void vofa_add_data(float data)
{
    vofa_buffer[cnt ++] = *((uint8_t *)(&data));
    vofa_buffer[cnt ++] = *((uint8_t *)(&data)+1);
    vofa_buffer[cnt ++] = *((uint8_t *)(&data)+2);
    vofa_buffer[cnt ++] = *((uint8_t *)(&data)+3);
}

void vofa_send()
{
    vofa_buffer[cnt ++] = 0x00;
    vofa_buffer[cnt ++] = 0x00;
    vofa_buffer[cnt ++] = 0x80;
    vofa_buffer[cnt ++] = 0x7f;

    UART0_send(vofa_buffer, cnt);
    cnt = 0;
}

/* ---- FireWater text telemetry (VOFA+ "FireWater" protocol) ---------------------
 * Frame: "v0,v1,...,vn-1\n", pure ASCII. Each value is printed as fixed point with
 * compact fixed point using manual integer<->ASCII (no float printf dependency / no extra
 * library cost). Values keep 1 decimal only when needed and trim trailing .0.
 * Sent over UART0_send (= VOFA_UART_INST = UART2/PB15,
 * 9600 8N1, TX-only). Channel order/meaning is fixed at the call site (uartwork()).
 */
#define VOFA_FW_MAX_CH    12U
#define VOFA_FW_BUF_SIZE  (VOFA_FW_MAX_CH * 14U + 2U)

static uint8_t vofa_fw_buf[VOFA_FW_BUF_SIZE];

/* unsigned int -> decimal ASCII, returns bytes written (dst needs >= 10 bytes) */
static uint16_t vofa_fw_put_u32(uint8_t *dst, uint32_t u)
{
    uint8_t tmp[10];
    uint8_t n = 0U;
    uint16_t len = 0U;

    if (u == 0U) {
        dst[len++] = '0';
        return len;
    }
    while (u > 0U) {
        tmp[n++] = (uint8_t)('0' + (u % 10U));
        u /= 10U;
    }
    while (n > 0U) {
        dst[len++] = tmp[--n];
    }
    return len;
}

void vofa_send_firewater(const float *vals, uint8_t n)
{
    uint16_t len = 0U;
    uint8_t i;

    if (vals == 0) {
        return;
    }
    if (n > VOFA_FW_MAX_CH) {
        n = VOFA_FW_MAX_CH;
    }

    for (i = 0U; i < n; i++) {
        float v = vals[i];
        long v10;
        uint32_t u, ipart, frac;

        if (i > 0U) {
            vofa_fw_buf[len++] = ',';
        }
        /* round to 1/10 keeping the sign; omit trailing .0 to reduce bytes */
        if (v >= 0.0f) {
            v10 = (long)(v * 10.0f + 0.5f);
        } else {
            v10 = -(long)(-v * 10.0f + 0.5f);
        }
        if (v10 < 0) {
            vofa_fw_buf[len++] = '-';
            u = (uint32_t)(-v10);
        } else {
            u = (uint32_t)v10;
        }
        ipart = u / 10U;
        frac  = u % 10U;

        len += vofa_fw_put_u32(&vofa_fw_buf[len], ipart);
        if (frac != 0U) {
            vofa_fw_buf[len++] = '.';
            vofa_fw_buf[len++] = (uint8_t)('0' + frac);
        }
    }
    vofa_fw_buf[len++] = '\n';

    UART0_send(vofa_fw_buf, len);   /* blocking; VOFA_UART_INST = UART2/PB15 @9600 */
}
