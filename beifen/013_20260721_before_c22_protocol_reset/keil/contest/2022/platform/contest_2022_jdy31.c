#include "contest_2022_jdy31.h"

#include "ti_msp_dl_config.h"

#include <string.h>

#define JDY31_RX_RING_SIZE 64U
#define JDY31_TX_TIMEOUT   20000U

static Contest2022 *s_contest;
static volatile uint8_t s_rx_ring[JDY31_RX_RING_SIZE];
static volatile uint8_t s_rx_write;
static volatile uint8_t s_rx_read;
static volatile uint32_t s_dropped;

static bool RingPop(uint8_t *byte)
{
    uint8_t read = s_rx_read;

    if (read == s_rx_write)
    {
        return false;
    }
    *byte = s_rx_ring[read];
    s_rx_read = (uint8_t)((read + 1U) % JDY31_RX_RING_SIZE);
    return true;
}

void Contest2022_JDY31Init(Contest2022 *contest)
{
    s_contest = contest;
    s_rx_write = 0U;
    s_rx_read = 0U;
    s_dropped = 0U;
    NVIC_ClearPendingIRQ(VOFA_UART_INST_INT_IRQN);
    NVIC_EnableIRQ(VOFA_UART_INST_INT_IRQN);
}

bool Contest2022_JDY31Send(const uint8_t *data, size_t length)
{
    size_t i;

    if ((data == NULL) || (length == 0U))
    {
        return false;
    }

    for (i = 0U; i < length; ++i)
    {
        uint32_t timeout = JDY31_TX_TIMEOUT;
        while (DL_UART_isTXFIFOFull(VOFA_UART_INST))
        {
            if (--timeout == 0U)
            {
                return false;
            }
        }
        DL_UART_transmitData(VOFA_UART_INST, data[i]);
    }
    return true;
}

void JDY31_RxByteFromISR(uint8_t byte)
{
    uint8_t next = (uint8_t)((s_rx_write + 1U) % JDY31_RX_RING_SIZE);

    if (next == s_rx_read)
    {
        ++s_dropped;
        return;
    }
    s_rx_ring[s_rx_write] = byte;
    s_rx_write = next;
}

void JDY31_Process(void)
{
    static uint8_t frame[sizeof(Contest2022RadioFrame)];
    static size_t used;
    uint8_t byte;

    while (RingPop(&byte))
    {
        if (used < sizeof(frame))
        {
            frame[used++] = byte;
        }

        if (used == sizeof(frame))
        {
            Contest2022RadioFrame decoded;
            if (Contest2022_ProtocolDecode(frame, sizeof(frame), &decoded))
            {
                if (s_contest != NULL)
                {
                    Contest2022_OnRadioData(s_contest, frame, sizeof(frame));
                }
                used = 0U;
            }
            else
            {
                if (s_contest != NULL)
                {
                    Contest2022_OnRadioInvalid(s_contest);
                }
                /* Byte-wise resynchronization after noise or a partial frame. */
                memmove(frame, &frame[1], sizeof(frame) - 1U);
                used = sizeof(frame) - 1U;
            }
        }
    }
}

uint32_t JDY31_DroppedBytes(void)
{
    return s_dropped;
}
