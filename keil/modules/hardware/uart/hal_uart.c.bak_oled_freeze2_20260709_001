#include "ti_msp_dl_config.h"
#include "string.h"
#include "hal_uart.h"
#include "hal_led.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "hal_encode.h"

void hal_uart0_Init(void)
{
}

void UART0_send(unsigned char *buff, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        DL_UART_transmitDataBlocking(VOFA_UART_INST, buff[i]);
    }
}

void uart0_send_char(char ch)
{
    (void)ch;
}

void u0_printf(const char *fmt, ...)
{
    (void)fmt;
}

/*
 * 注意：UART0(PA10/PA11) 与 UART3(PB2/PB3) 已从工程配置中删除，
 *   PA10/PA11 改作 LR 编码器，PB2/PB3 改作 RR 电机方向。
 * 为不影响仍调用这些接口的代码(如 seekfree_assistant 的 UART1_send)，
 *   这里保留全部函数签名，但内部串口收发改为空操作(已无串口硬件)。
 */

//PA10 PA11(已删除)
void hal_uart1_Init(void)
{
    /* UART0 已删除，引脚改作 LR 编码器，无需初始化 */
}
//PB2 PB3(已删除)
void hal_uart2_Init(void)
{
    /* UART3 已删除，引脚改作 RR 电机方向，无需初始化 */
}

void UART1_send(const unsigned char *buff,int len)
{
    (void)buff;
    (void)len;
}
void UART2_send(unsigned char *buff,int len)
{
    (void)buff;
    (void)len;
}

//串口发送单个字符(空操作)
void uart1_send_char(char ch)
{
    (void)ch;
}
//串口发送单个字符(空操作)
void uart2_send_char(char ch)
{
    (void)ch;
}

void u1_printf(const char *fmt, ...) {
    char buffer[128];
    va_list args;
    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    va_end(args);
    /* 串口已删除，输出丢弃 */
    (void)buffer;
}

#if !defined(__MICROLIB)
//不使用微库的话，需要下面这个函数
#if (__ARMCLIB_VERSION <= 6000000)
//如果编译器是AC5  就定义下面这个结构体
struct __FILE
{
        int handle;
};
#endif
FILE __stdout;
//定义_sys_exit()以避免使用半主机模式
void _sys_exit(int x)
{
        x = x;
}
#endif

int fputc(int ch, FILE *stream)
{
        /* 串口已删除，printf 输出直接丢弃 */
        (void)stream;
        return ch;
}
