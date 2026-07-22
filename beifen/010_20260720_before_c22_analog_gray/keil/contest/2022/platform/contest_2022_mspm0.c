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

static uint32_t Mspm0Millis(void)
{
    return s_millis;
}

static float Mspm0LineError(bool outer_path)
{
    static const float weights[8] = {
        -3.5f, -2.5f, -1.5f, -0.5f, 0.5f, 1.5f, 2.5f, 3.5f
    };
    float sum = 0.0f;
    uint8_t count = 0U;

    if (gray_state.gray.bit1) { sum += weights[0]; ++count; }
    if (gray_state.gray.bit2) { sum += weights[1]; ++count; }
    if (gray_state.gray.bit3) { sum += weights[2]; ++count; }
    if (gray_state.gray.bit4) { sum += weights[3]; ++count; }
    if (gray_state.gray.bit5) { sum += weights[4]; ++count; }
    if (gray_state.gray.bit6) { sum += weights[5]; ++count; }
    if (gray_state.gray.bit7) { sum += weights[6]; ++count; }
    if (gray_state.gray.bit8) { sum += weights[7]; ++count; }

    /* Path selection at B/C/F is handled by the contest route state. */
    (void)outer_path;
    return (count == 0U) ? 0.0f : (sum / (float)count);
}

static bool Mspm0LineValid(void)
{
    return (gray_frame_ready != 0U) && (gray_line_valid != 0U);
}

static bool Mspm0StopMarkEvent(void)
{
    static uint8_t stable;
    static bool locked;
    uint8_t active = 0U;
    static uint32_t last_event_ms;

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
        if (stable < 3U) ++stable;
        if ((stable >= 3U) && !locked)
        {
            locked = true;
            if ((uint32_t)(s_millis - last_event_ms) < C22_MARK_MIN_INTERVAL_MS)
            {
                return false;
            }
            last_event_ms = s_millis;
            return true;
        }
    }
    else
    {
        stable = 0U;
        locked = false;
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
        Contest2022_JDY31Send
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
