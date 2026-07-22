#include "vision_protocol.h"
#include "ti_msp_dl_config.h"

#define VISION_HEAD 0xAAU
#define VISION_TAIL 0x55U
#define VISION_MAX_PAYLOAD 64U

static uint8_t s_buffer[VISION_MAX_PAYLOAD + 5U];
static uint16_t s_count;
static uint16_t s_expected;
static volatile VisionTarget s_target;
static volatile uint32_t s_good_frames;
static volatile uint32_t s_bad_frames;

static int16_t read_i16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

void VisionProtocol_Init(void)
{
    s_count = s_expected = 0U;
    s_target.valid = 0U;
    s_target.age_ms = 0xFFFFU;
    s_good_frames = s_bad_frames = 0U;
}

static void accept_frame(uint16_t payload_len)
{
    const uint8_t *payload = &s_buffer[3];
    if ((payload_len == 1U) && (payload[0] == 0x00U)) {
        s_target.valid = 0U;
        s_target.age_ms = 0U;
        ++s_good_frames;
    } else if ((payload_len == 9U) && (payload[0] == 0x01U)) {
        s_target.x = read_i16(&payload[1]);
        s_target.y = read_i16(&payload[3]);
        s_target.w = read_i16(&payload[5]);
        s_target.h = read_i16(&payload[7]);
        s_target.valid = (s_target.w > 0 && s_target.h > 0) ? 1U : 0U;
        s_target.age_ms = 0U;
        ++s_good_frames;
    } else {
        ++s_bad_frames;
    }
}

void VisionProtocol_RxByte(uint8_t byte)
{
    uint16_t payload_len, i;
    uint8_t sum = 0U;
    if (s_count == 0U) {
        if (byte != VISION_HEAD) return;
        s_buffer[s_count++] = byte;
        return;
    }
    if (s_count >= sizeof(s_buffer)) {
        s_count = s_expected = 0U;
        ++s_bad_frames;
        return;
    }
    s_buffer[s_count++] = byte;
    if (s_count == 3U) {
        payload_len = (uint16_t)s_buffer[1] | ((uint16_t)s_buffer[2] << 8);
        if (payload_len > VISION_MAX_PAYLOAD) {
            s_count = s_expected = 0U;
            ++s_bad_frames;
            return;
        }
        s_expected = payload_len + 5U;
    }
    if ((s_expected != 0U) && (s_count == s_expected)) {
        payload_len = (uint16_t)s_buffer[1] | ((uint16_t)s_buffer[2] << 8);
        for (i = 1U; i < (uint16_t)(3U + payload_len); ++i) sum = (uint8_t)(sum + s_buffer[i]);
        if ((s_buffer[3U + payload_len] == sum) &&
            (s_buffer[4U + payload_len] == VISION_TAIL)) accept_frame(payload_len);
        else ++s_bad_frames;
        s_count = s_expected = 0U;
    }
}

void VisionProtocol_Tick10ms(void)
{
    if (s_target.age_ms <= 65525U) s_target.age_ms += 10U;
    else s_target.age_ms = 0xFFFFU;
    if (s_target.age_ms > 250U) s_target.valid = 0U;
}

VisionTarget VisionProtocol_GetTarget(void) { return s_target; }
uint32_t VisionProtocol_GetGoodFrames(void) { return s_good_frames; }
uint32_t VisionProtocol_GetBadFrames(void) { return s_bad_frames; }

void VisionProtocol_SendCommand(uint8_t command)
{
    uint8_t frame[6];
    uint8_t i;
    frame[0] = VISION_HEAD;
    frame[1] = 1U;
    frame[2] = 0U;
    frame[3] = command;
    frame[4] = (uint8_t)(frame[1] + frame[2] + frame[3]);
    frame[5] = VISION_TAIL;
    for (i = 0U; i < sizeof(frame); ++i) {
        while (DL_UART_isTXFIFOFull(VOFA_UART_INST)) { }
        DL_UART_transmitData(VOFA_UART_INST, frame[i]);
    }
}
