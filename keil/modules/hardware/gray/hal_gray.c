/*******************************************************************************
 * hal_gray.c -- Ganwei 8ch no-MCU analog grayscale line sensor
 *
 * Wiring used by this project:
 *   A0 = PA23, A1 = PB24, A2 = PB23, AO = PA24 / ADC0 CH3
 *   bit1..bit8 are physical left -> right. A black line sets the bit to 1.
 *
 * The Ganwei example selects one of 8 channels with inverted address bits, reads
 * AO several times, then binarizes by white/black thresholds. This file keeps
 * the original project API: gray_12data_read(), gray_state and gray_status.
 ******************************************************************************/
#include "hal_gray.h"
#include "ti_msp_dl_config.h"
#if !defined(CONTEST_LINE_SELF_TEST)
#include "mt_flag.h"
#endif

/* SysConfig 1.26 names ADC MEM0 generically; keep compatibility with the
 * previously hand-maintained generated header. */
#ifndef GRAY_ADC_ADCMEM_AO
#define GRAY_ADC_ADCMEM_AO GRAY_ADC_ADCMEM_0
#endif

#define GANWEI_ADC_MAX             4095U
#define GANWEI_NORMAL_MAX          4096U
#define GANWEI_SAMPLE_PER_CH       1U
#define GANWEI_SETTLE_CYCLES       80U
#define GANWEI_ADC_TIMEOUT          500U
#define GANWEI_VALID_RANGE_MIN     120U
#define GANWEI_LOST_LIMIT          25U
#define GANWEI_USE_OFFICIAL_CAL    1U
#define GANWEI_ANALOG_VALID_SUM    900U
#define GANWEI_DIRECTION_REVERSE   1U

_gray_state gray_state;
float gray_status = 0.0f, gray_status_backup = 0.0f;
uint32_t gray_status_worse = 0;
char stop_flag = 0;
uint16_t gray_analog[GRAY_SENSOR_NUM];
uint16_t gray_normal[GRAY_SENSOR_NUM];
uint8_t gray_frame_ready;
uint8_t gray_line_valid;

static const uint16_t ganwei_official_white[GRAY_SENSOR_NUM] = {
    2040U, 2520U, 3060U, 2490U, 2430U, 2440U, 2925U, 1840U
};
static const uint16_t ganwei_official_black[GRAY_SENSOR_NUM] = {
    50U, 45U, 200U, 45U, 50U, 45U, 35U, 35U
};
static uint16_t gray_min[GRAY_SENSOR_NUM];
static uint16_t gray_max[GRAY_SENSOR_NUM];
static uint8_t gray_digital_latch = 0U;
static uint8_t gray_calibrated_once = 0U;

static void ganwei_init_calibration(void)
{
    static uint8_t inited = 0U;
    uint8_t i;

    if (inited != 0U) {
        return;
    }

    for (i = 0U; i < GRAY_SENSOR_NUM; i++) {
#if GANWEI_USE_OFFICIAL_CAL
        gray_min[i] = ganwei_official_black[i];
        gray_max[i] = ganwei_official_white[i];
#else
        gray_min[i] = GANWEI_ADC_MAX;
        gray_max[i] = 0U;
#endif
    }

#if GANWEI_USE_OFFICIAL_CAL
    gray_calibrated_once = 1U;
#endif
    inited = 1U;
}

static void ganwei_set_addr(uint8_t ch)
{
    if ((ch & 0x01U) == 0U) {
        DL_GPIO_setPins(GPIO_GANWEI_ADDR0_PORT, GPIO_GANWEI_ADDR0_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_GANWEI_ADDR0_PORT, GPIO_GANWEI_ADDR0_PIN);
    }

    if ((ch & 0x02U) == 0U) {
        DL_GPIO_setPins(GPIO_GANWEI_ADDR1_PORT, GPIO_GANWEI_ADDR1_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_GANWEI_ADDR1_PORT, GPIO_GANWEI_ADDR1_PIN);
    }

    if ((ch & 0x04U) == 0U) {
        DL_GPIO_setPins(GPIO_GANWEI_ADDR2_PORT, GPIO_GANWEI_ADDR2_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_GANWEI_ADDR2_PORT, GPIO_GANWEI_ADDR2_PIN);
    }
}

static uint8_t ganwei_addr_from_logical(uint8_t logical_ch)
{
#if GANWEI_DIRECTION_REVERSE
    return (uint8_t)(GRAY_SENSOR_NUM - 1U - logical_ch);
#else
    return logical_ch;
#endif
}

static uint16_t ganwei_adc_read_once(void)
{
    static uint16_t last_valid_value = 0U;
    uint32_t timeout = GANWEI_ADC_TIMEOUT;

    DL_ADC12_enableConversions(GRAY_ADC_INST);
    DL_ADC12_startConversion(GRAY_ADC_INST);

    while ((DL_ADC12_getStatus(GRAY_ADC_INST) != DL_ADC12_STATUS_CONVERSION_IDLE) && (timeout > 0U)) {
        timeout--;
    }

    DL_ADC12_stopConversion(GRAY_ADC_INST);
    DL_ADC12_disableConversions(GRAY_ADC_INST);

    if (timeout == 0U) {
        /* Never turn an ADC timing fault into a false all-black/all-zero
           grayscale frame. Keep the last completed conversion instead. */
        return last_valid_value;
    }

    last_valid_value = (uint16_t)DL_ADC12_getMemResult(GRAY_ADC_INST, GRAY_ADC_ADCMEM_AO);
    return last_valid_value;
}

static uint16_t ganwei_adc_read_avg(void)
{
    uint8_t i;
    uint32_t sum = 0U;

    for (i = 0U; i < GANWEI_SAMPLE_PER_CH; i++) {
        sum += ganwei_adc_read_once();
    }

    return (uint16_t)(sum / GANWEI_SAMPLE_PER_CH);
}

static void ganwei_update_calibration(uint8_t ch, uint16_t value)
{
#if GANWEI_USE_OFFICIAL_CAL
    (void)value;
#else
    if (value < gray_min[ch]) {
        gray_min[ch] = value;
    }
    if (value > gray_max[ch]) {
        gray_max[ch] = value;
    }

    if ((uint16_t)(gray_max[ch] - gray_min[ch]) >= GANWEI_VALID_RANGE_MIN) {
        gray_calibrated_once = 1U;
        gray_normal[ch] = (uint16_t)(((uint32_t)(value - gray_min[ch]) * GANWEI_ADC_MAX) /
                                     (uint32_t)(gray_max[ch] - gray_min[ch]));
    } else {
        gray_normal[ch] = value;
    }
#endif
}

static uint8_t ganwei_black_on(uint8_t ch, uint16_t value)
{
    uint16_t black_th;
    uint16_t white_th;
    uint16_t span;

    if (gray_max[ch] <= gray_min[ch]) {
        return (gray_digital_latch & (uint8_t)(1U << ch)) ? 1U : 0U;
    }

    span = (uint16_t)(gray_max[ch] - gray_min[ch]);
    if (span < GANWEI_VALID_RANGE_MIN) {
        return (gray_digital_latch & (uint8_t)(1U << ch)) ? 1U : 0U;
    }

    black_th = (uint16_t)(((uint32_t)gray_max[ch] + 2U * (uint32_t)gray_min[ch]) / 3U);
    white_th = (uint16_t)((2U * (uint32_t)gray_max[ch] + gray_min[ch]) / 3U);

    if (value <= black_th) {
        return 1U;
    }
    if (value >= white_th) {
        return 0U;
    }

    return (gray_digital_latch & (uint8_t)(1U << ch)) ? 1U : 0U;
}

static uint16_t ganwei_normalize(uint8_t ch, uint16_t value)
{
    uint32_t normal;

    if ((gray_max[ch] <= gray_min[ch]) ||
        ((uint16_t)(gray_max[ch] - gray_min[ch]) < GANWEI_VALID_RANGE_MIN)) {
        return value;
    }

    if (value <= gray_min[ch]) {
        return 0U;
    }

    normal = ((uint32_t)(value - gray_min[ch]) * GANWEI_NORMAL_MAX) /
             (uint32_t)(gray_max[ch] - gray_min[ch]);
    if (normal > GANWEI_NORMAL_MAX) {
        normal = GANWEI_NORMAL_MAX;
    }

    return (uint16_t)normal;
}

static float ganwei_official_black_position(uint8_t *line_valid)
{
    static float last_position = 0.0f;
    static const int16_t weights[GRAY_SENSOR_NUM] = {
        -7, -5, -3, -1, 1, 3, 5, 7
    };
    uint8_t ch;
    int32_t weighted_sum = 0;
    uint32_t black_sum = 0U;

    for (ch = 0U; ch < GRAY_SENSOR_NUM; ch++) {
        uint16_t black_value = (uint16_t)(GANWEI_NORMAL_MAX - gray_normal[ch]);
        weighted_sum += (int32_t)black_value * (int32_t)weights[ch];
        black_sum += black_value;
    }

    if (black_sum >= GANWEI_ANALOG_VALID_SUM) {
        last_position = (float)weighted_sum / (float)black_sum * 0.5f;
        *line_valid = 1U;
    } else {
        *line_valid = 0U;
    }

    return last_position;
}

static void gray_set_state_from_mask(uint8_t mask)
{
    gray_state.state = 0U;
    gray_state.gray.bit1 = (mask & 0x01U) ? 1U : 0U;
    gray_state.gray.bit2 = (mask & 0x02U) ? 1U : 0U;
    gray_state.gray.bit3 = (mask & 0x04U) ? 1U : 0U;
    gray_state.gray.bit4 = (mask & 0x08U) ? 1U : 0U;
    gray_state.gray.bit5 = (mask & 0x10U) ? 1U : 0U;
    gray_state.gray.bit6 = (mask & 0x20U) ? 1U : 0U;
    gray_state.gray.bit7 = (mask & 0x40U) ? 1U : 0U;
    gray_state.gray.bit8 = (mask & 0x80U) ? 1U : 0U;
    gray_state.gray.bit9 = 0U;
    gray_state.gray.bit10 = 0U;
    gray_state.gray.bit11 = 0U;
    gray_state.gray.bit12 = 0U;
}

void gray_12data_read(void)
{
    static uint8_t scan_ch = 0U;
    static uint8_t frame_mask = 0U;
    static uint8_t frame_count = 0U;
    static float frame_sum = 0.0f;
    static const float weight[GRAY_SENSOR_NUM] = {
        -3.5f, -2.5f, -1.5f, -0.5f, 0.5f, 1.5f, 2.5f, 3.5f
    };
    uint8_t analog_line_valid = 0U;
    float analog_status;
    uint16_t value;

    ganwei_init_calibration();

    /* Incremental scan: one channel per 5 ms ISR call. This avoids an
       eight-channel blocking burst that starves the OLED and speed loop. */
    ganwei_set_addr(ganwei_addr_from_logical(scan_ch));
    delay_cycles(GANWEI_SETTLE_CYCLES);
    value = ganwei_adc_read_avg();
    gray_analog[scan_ch] = value;
    ganwei_update_calibration(scan_ch, value);
    gray_normal[scan_ch] = ganwei_normalize(scan_ch, value);

    if (ganwei_black_on(scan_ch, value) != 0U) {
        frame_mask |= (uint8_t)(1U << scan_ch);
        frame_sum += weight[scan_ch];
        frame_count++;
    }

    scan_ch++;
    if (scan_ch < GRAY_SENSOR_NUM) {
        return;
    }
    scan_ch = 0U;

    gray_digital_latch = frame_mask;
    gray_set_state_from_mask(frame_mask);
    analog_status = ganwei_official_black_position(&analog_line_valid);
#if (defined(CONTEST_YEAR) && (CONTEST_YEAR == 2022)) || defined(CONTEST_LINE_SELF_TEST)
    gray_frame_ready = 1U;
    /* The 2022 control path uses one coherent analog source: validity comes
       from normalized black intensity and error comes from analog_status.
       Do not mix the hysteretic digital mask into the validity decision. */
    gray_line_valid = analog_line_valid;
#endif

    gray_status_backup = gray_status;
    if (frame_count == 0U) {
        if (analog_line_valid != 0U) {
            gray_status = analog_status;
        } else {
            gray_status = gray_status_backup;
        }
        gray_status_worse++;
    } else if (frame_count >= GRAY_SENSOR_NUM) {
        gray_status = 0.0f;
        gray_status_worse++;
    } else {
        gray_status = (analog_line_valid != 0U) ? analog_status : (frame_sum / (float)frame_count);
        if (gray_status_worse != 0U) {
            gray_status_worse /= 2U;
        }
    }

#if !defined(CONTEST_LINE_SELF_TEST)
    if ((gray_status_worse > GANWEI_LOST_LIMIT) || (gray_calibrated_once == 0U)) {
        Flag.gray_worse = 1;
    } else {
        Flag.gray_worse = 0;
    }
#endif

    frame_mask = 0U;
    frame_count = 0U;
    frame_sum = 0.0f;
}
