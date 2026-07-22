#include "contest_2022_mspm0.h"

#include "ti_msp_dl_config.h"
#include "contest_2022_jdy31.h"
#include "contest_2022_config.h"
#include "hal_beep.h"
#include "hal_gray.h"
#include "hal_tb6612.h"
#include "mt_flag.h"
#include "vehicle_speed_control.h"

static volatile uint32_t s_millis;
static uint8_t s_mark_stable;
static bool s_mark_locked;
static uint32_t s_mark_last_event_ms;
static float s_mark_last_distance_cm;

static uint32_t Mspm0Millis(void)
{
    return s_millis;
}

static float Mspm0LineError(bool outer_path)
{
    /* gray_status and gray_line_valid are produced from the same normalized
       eight-channel analog frame in hal_gray.c.  When a frame is invalid,
       gray_status intentionally retains the last valid position so the
       short line-search window turns toward the last known line direction. */
    (void)outer_path;
    return gray_status;
}

static bool Mspm0LineValid(void)
{
    return (gray_frame_ready != 0U) && (gray_line_valid != 0U);
}

static bool Mspm0StopMarkEvent(void)
{
    uint8_t active = 0U;
    float traveled = distance_inter - s_mark_last_distance_cm;
    if (traveled < 0.0f) traveled = -traveled;

    if (s_millis < C22_MARK_BOOT_GUARD_MS)
    {
        return false;
    }

    active += gray_state.gray.bit1;
    active += gray_state.gray.bit2;
    active += gray_state.gray.bit3;
    active += gray_state.gray.bit4;
    active += gray_state.gray.bit5;
    active += gray_state.gray.bit6;
    active += gray_state.gray.bit7;
    active += gray_state.gray.bit8;

    if (active >= 6U)
    {
        if (s_mark_stable < 3U) ++s_mark_stable;
        if ((s_mark_stable >= 3U) && !s_mark_locked)
        {
            s_mark_locked = true;
            if (((uint32_t)(s_millis - s_mark_last_event_ms) < C22_MARK_MIN_INTERVAL_MS) ||
                (traveled < C22_MARK_MIN_DISTANCE_CM))
            {
                return false;
            }
            s_mark_last_event_ms = s_millis;
            s_mark_last_distance_cm = distance_inter;
            return true;
        }
    }
    else
    {
        s_mark_stable = 0U;
        s_mark_locked = false;
    }
    return false;
}

#if defined(__ARMCC_VERSION)
__attribute__((weak))
#endif
bool Contest2022_TofReadMm(uint16_t *distance_mm)
{
    (void)distance_mm;
    return false;
}

static void Mspm0SetWheelSpeed(float left_cmps, float right_cmps)
{
    VehicleSpeed_SetTarget(left_cmps, right_cmps);
}

static void Mspm0StopMotors(void)
{
    VehicleSpeed_Stop();
}

static void Mspm0Alert(void)
{
    Flag.beep_on = 1U;
    hal_BeepON();
}

static void Mspm0ResetRunState(void)
{
    s_mark_stable = 0U;
    s_mark_locked = false;
    s_mark_last_event_ms = s_millis;
    s_mark_last_distance_cm = distance_inter;
}

static bool Mspm0EncoderFault(void)
{
    return VehicleSpeed_FeedbackFault();
}

Contest2022Platform Contest2022_Mspm0Platform(void)
{
    Contest2022Platform platform = {
        Mspm0Millis,
        Mspm0LineError,
        Mspm0LineValid,
        Mspm0StopMarkEvent,
        Contest2022_TofReadMm,
        Mspm0SetWheelSpeed,
        Mspm0StopMotors,
        Mspm0Alert,
        Contest2022_JDY31Send,
        Mspm0ResetRunState,
        Mspm0EncoderFault
    };
    return platform;
}

void Contest2022_Mspm0Bind(Contest2022 *contest)
{
    s_millis = 0U;
    Contest2022_JDY31Init(contest);
}

void Contest2022_Mspm0Tick10ms(void)
{
    s_millis += 10U;
}

void Contest2022_JDY31RxByteFromISR(uint8_t byte)
{
    JDY31_RxByteFromISR(byte);
}

void Contest2022_JDY31Process(void)
{
    JDY31_Process();
}
