#include "vofa_pid_rx.h"
#include "mt_test.h"
#if defined(CONTEST_YEAR) && (CONTEST_YEAR == 2022)
#include "contest_2022_mspm0.h"
#else
#include "2024DS_Duty.h"
#endif

#include <stdlib.h>
#include <string.h>

extern float turn_kd_L;
extern float yaw_track_kp1;
extern float yaw_track_kd1;

#define VOFA_PID_LINE_MAX 48U

#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
static char rx_line[VOFA_PID_LINE_MAX];
static char cmd_line[VOFA_PID_LINE_MAX];
static volatile uint8_t rx_len = 0U;
static volatile uint8_t cmd_ready = 0U;
#endif

void vofa_pid_rx_byte(uint8_t ch)
{
#if defined(CONTEST_YEAR) && (CONTEST_YEAR == 2022)
    /* Car-2022 Leader/Follower: PB15/PB16 UART2 is dedicated to JDY-31. */
    Contest2022_JDY31RxByteFromISR(ch);
    return;
#else
    /* Car-2024 and legacy targets keep the original VOFA PID line parser. */
    if (ch == '\r') {
        return;
    }

    if (ch == '\n') {
        if (rx_len > 0U) {
            rx_line[rx_len] = '\0';
            memcpy(cmd_line, rx_line, (size_t)rx_len + 1U);
            cmd_ready = 1U;
            rx_len = 0U;
        }
        return;
    }

    if (rx_len < (VOFA_PID_LINE_MAX - 1U)) {
        rx_line[rx_len++] = (char)ch;
    } else {
        rx_len = 0U;
    }
#endif
}

#if !defined(CONTEST_YEAR) || (CONTEST_YEAR != 2022)
static void vofa_pid_set(uint8_t id, float value)
{
    switch (id) {
        case 0:  speed_kp_l = value;    break;
        case 1:  speed_ki_l = value;    break;
        case 2:  speed_kp_r = value;    break;
        case 3:  speed_ki_r = value;    break;

        case 4:  turn_kp_L = value;     break;
        case 5:  turn_kd_L = value;     break;
        case 6:  turn_kp = value;       break;
        case 7:  turn_kd = value;       break;

        case 8:  yaw_track_kp = value;  break;
        case 9:  yaw_track_kd = value;  break;
        case 10: yaw_track_kp1 = value; break;
        case 11: yaw_track_kd1 = value; break;

        case 12: position_kp = value;   break;
        case 13: position_kd = value;   break;
        default: break;
    }
}

void vofa_pid_rx_poll(void)
{
    char *p;
    char *q;
    long id;
    float value;

    if (cmd_ready == 0U) {
        return;
    }
    cmd_ready = 0U;

    /* Command format: @P,id,value */
    if ((cmd_line[0] != '@') || (cmd_line[1] != 'P') || (cmd_line[2] != ',')) {
        return;
    }

    p = &cmd_line[3];
    id = strtol(p, &q, 10);
    if (*q != ',') {
        return;
    }

    value = (float)atof(q + 1);
    if ((id >= 0) && (id <= 13)) {
        vofa_pid_set((uint8_t)id, value);
    }
}
#else
void vofa_pid_rx_poll(void)
{
    /* JDY-31 frames are decoded by Contest2022_JDY31Process(). */
}
#endif
