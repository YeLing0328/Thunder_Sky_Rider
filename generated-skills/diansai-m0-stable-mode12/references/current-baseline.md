# Current Baseline For 24diansai-M0-11

This snapshot describes the hardware-stable Mode1 and Mode2 behavior observed in the current local code. Use it to avoid regressions while adding later modes.

## Project Map

- Keil project: `keil/hardwave_spi_oled.uvprojx`
- High-level task state machines: `keil/Duty/2024DS_Duty.c`
- Segment execution and motion helpers: `keil/Mt/mt_test.c`
- Flags and step variables: `keil/Mt/mt_flag.h`, `keil/Mt/mt_flag.c`
- Menu start contract: `keil/App/app.c`
- Buzzer contract: `keil/Hal/hal_beep.c`, `keil/Hal/hal_beep.h`

`TIMG0_IRQHandler()` in `keil/Mt/mt_test.c` dispatches the active task stage. The old comment says 10 ms, but the tuned task constants treat it as 5 ms per tick.

## Startup Contract

`TaskMenu_Start()` in `keil/App/app.c` must start every mode from a clean state:

- `Flag_Init()`
- `Num2 = 0`
- `task_num = task`
- `Flag.task_start = 2`
- `Flag.beep_on = 0`
- `hal_BeepOFF()`
- call `DS2024_duty1()`, `DS2024_duty2()`, `DS2024_duty3()`, or `DS2024_duty4()`

## Buzzer Contract

The buzzer is high-level active on PA27:

- `BEEP_PORT = GPIOA`
- `BEEP_PIN = DL_GPIO_PIN_27`
- `hal_BeepON()` uses `DL_GPIO_setPins(BEEP_PORT, BEEP_PIN)`
- `hal_BeepOFF()` uses `DL_GPIO_clearPins(BEEP_PORT, BEEP_PIN)`

Do not invert this to "fix" beeping unless the user changes the hardware assumption.

## Mode1 Stable Behavior

High-level path:

1. `DS2024_duty1()` sets `Flag.Start_duty_1`.
2. `TIMG0_IRQHandler()` runs `TaskStage_RunMode1Straight(TASK_STAGE_M1_AB, ...)`.
3. Completion sets `Param.Send1_Step = 1`, clears `Flag.task_start`, sets `Flag.park_on = 1`, and returns `task_num = 0`.

Motion:

- Straight speed: `TASK_STRAIGHT_SPEED_CMPS = 30.0f`
- Uses `TaskStage_Mode1YawCorrection()` to hold the heading captured at stage begin.
- Wheel mix: `v_target_l = speed + yaw_correction`, `v_target_r = speed - yaw_correction`
- Ends after the short ignore window when `Gray_TwoAdjacentOn()` is true, or on straight timeout.

Current yaw tuning:

```c
TASK_M1_YAW_DEADBAND_DEG       2.0f
TASK_M1_YAW_FILTER_MAX_DEG    15.0f
TASK_M1_YAW_JUMP_MAX_DEG       6.0f
TASK_M1_YAW_FILTER_ALPHA       0.25f
TASK_M1_YAW_KP_CMPS            1.2f
TASK_M1_YAW_CORR_LIMIT_CMPS    8.0f
```

Do not change these while working on later modes.

## Mode2 Stable State Flow

`DS2024_duty2()` normal flow:

1. `Send2_Step = 0`: `Flag.Start_duty2_1`, A->B straight.
2. `Send2_Step = 1`: `Flag.Start_duty2_2`, B->C line-follow.
3. `Send2_Step = 2`: `Flag.Start_duty2_3`, C exit yaw alignment.
4. `Send2_Step = 3`: `Flag.Start_duty2_4`, C->D straight.
5. `Send2_Step = 4`: `Flag.Start_duty2_5`, D->A line-follow and finish.

Wait branches `Start_duty2_6` and `Start_duty2_7` still exist but are skipped in normal flow.

## Mode2 A->B Straight

`TaskStage_RunMode2Straight(TASK_STAGE_M2_AB, ...)`:

- Records `mode2_start_yaw = angle.z` at stage start.
- Base speed: `TASK_MODE2_STRAIGHT_SPEED_CMPS = 26.0f`
- Uses Mode1 yaw correction scaled down:

```c
TASK_MODE2_YAW_CORR_SCALE       0.55f
TASK_MODE2_YAW_CORR_LIMIT_CMPS  4.0f
```

- Ends when `Gray_LineReadyForFollow()` is confirmed for `TASK_LINE_STOP_CONFIRM_TICKS = 3U`, after `TASK_STRAIGHT_MIN_TICKS = 100U`, or on `TASK_STRAIGHT_TIMEOUT_TICKS = 400U`.

## Mode2 B->C And D->A Line Follow

`TaskStage_RunLineFollow()` is used for both Mode2 semicircles.

Current effective constants:

```c
TASK_LINE_FOLLOW_SPEED           18.0f
TASK_LINE_FOLLOW_KP               3.0f
TASK_LINE_FOLLOW_LIMIT           12.0f
TASK_2WD_LINE_KD                  0.10f
TASK_2WD_LINE_FILTER_ALPHA        0.18f
TASK_2WD_LINE_STEER_STEP          1.3f
TASK_2WD_LINE_DEADBAND            0.12f
TASK_2WD_LINE_CENTER_DEADBAND     0.60f
TASK_2WD_LINE_MIN_CMPS            5.0f
TASK_2WD_LINE_MAX_CMPS           36.0f
TASK_MODE2_RIGHT_STEER_GAIN       1.00f
TASK_MODE2_LEFT_STEER_GAIN        1.00f
TASK_MODE2_LINE_MIN_SPEED_CMPS   12.0f
TASK_MODE2_LINE_SPEED_STEP_CMPS   0.35f
TASK_MODE2_LINE_TARGET_STEP_CMPS  0.90f
```

Line-follow steering:

- `Gray_DistancePosition2WD()` maps the 12-channel array to weighted line position.
- Current weights are hardware tuned and asymmetric: bit1..bit12 = `-4, -3, -2, -1, 0, 0, +1, +2, +3, +4, +5, +6`.
- `Gray_CenterBit7On()` treats bit6 or bit7 as centered.
- `Gray_LineSteer()` filters and limits steering.
- Target mix is `left = base_speed + steer`, `right = base_speed - steer`.
- Larger steering slows `line_base_speed` toward `TASK_MODE2_LINE_MIN_SPEED_CMPS`.
- A semicircle finishes when all active gray channels are lost for `TASK_LINE_FOLLOW_LOST_TICKS = 16U`, after `TASK_LINE_FOLLOW_MIN_TICKS = 40U`.

Do not replace this with distance-only arc completion; current Mode2 is sensor-driven.

## Mode2 C Exit Alignment

The old fixed differential pullback was replaced. `TaskStage_RunPullback()` now uses the recorded Mode2 start yaw and aligns the car before C->D.

Current tuned constants:

```c
TASK_MODE2_C_EXIT_TARGET_DEG          193.0f
TASK_MODE2_C_EXIT_YAW_TOL_DEG           4.0f
TASK_MODE2_C_EXIT_YAW_STABLE_TICKS      8U
TASK_MODE2_C_EXIT_YAW_KP_CMPS           0.45f
TASK_MODE2_C_EXIT_TURN_MIN_CMPS        10.0f
TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS      22.0f
TASK_MODE2_C_EXIT_TURN_TIMEOUT_TICKS  260U
```

Important: although the conceptual target was "start yaw + 180 degrees", the current hardware-stable constant is `193.0f`. Preserve `193.0f` unless the user explicitly asks to retune Mode2.

Alignment logic:

- Target yaw = `mode2_start_yaw + TASK_MODE2_C_EXIT_TARGET_DEG`
- Error = `TaskStage_AngleDelta(target_yaw, angle.z)`
- Within tolerance, stop and wait for stable ticks.
- Otherwise rotate in place with `v_target_l = turn_cmd`, `v_target_r = -turn_cmd`.
- On completion, use `TaskStage_FinishStopHandoff()` and continue to C->D.

## Mode2 C->D Straight

`TaskStage_RunMode2Straight(TASK_STAGE_M2_CD, ...)`:

- Base speed: `TASK_MODE2_STRAIGHT_SPEED_CMPS = 26.0f`
- Does not apply yaw hold; `yaw_correction = 0.0f`
- Normal handoff still uses `Gray_LineReadyForFollow()` with the same debounce and timeout.

Additional stable C->D crossing logic:

```c
TASK_MODE2_CD_RIGHT_TURN_ENTER_COUNT        5U
TASK_MODE2_CD_RIGHT_TURN_EXIT_COUNT         3U
TASK_MODE2_CD_RIGHT_TURN_CMPS              14.0f
TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS    220U
```

When C->D sees 5 or more active gray channels, it stops and enters a right in-place turn. During that turn:

- `v_target_l = +14.0f`
- `v_target_r = -14.0f`
- Exit when active gray count is 3 or less, or on timeout.
- Then continue to D->A line-follow.

If C->D never sees 5+ active gray channels, it does not enter this command.

## Gray Sensor Baseline

Effective mask:

```c
TASK_GRAY_ACTIVE_MASK = 0x0FFFU
```

This uses all 12 state bits.

Helper meanings:

- `Gray_TwoAdjacentOn()`: at least two adjacent active sensors.
- `Gray_AnyActiveOn()`: any active sensor in the mask.
- `Gray_ActiveCount()`: number of active sensors in the mask.
- `Gray_LineReadyForFollow()`: bit6/bit7 center hit or any adjacent pair.
- `TaskStage_GrayLineLost()`: no active sensor in the mask.

## Finish Behavior

`TaskStage_FinishPoint()` stops motors, clears `Flag.Start_Car`, sets `Flag.beep_on = 1`, calls `hal_BeepON()`, opens blue LED, clears the start flag, sets success, and resets stage counters.

`TaskStage_FinishStopHandoff()` is used for internal handoffs that should stop but not trigger the point beep.

Final task completion sets `Flag.park_on = 1` for the parking beep pattern.

## Build Baseline

Use Keil:

```powershell
cd keil
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -t 'hardwave_spi_oled' -j0 -o 'Objects\codex_build.log'
```

Healthy result:

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

Generated hex:

```text
keil/Objects/ncontroller.hex
```

## Advice For Later Modes

- Do not edit Mode1/Mode2 constants while implementing a later mode.
- Avoid changing `Gray_LineSteer()` or `Gray_DistancePosition2WD()` because Mode2 depends on their exact tuned weights and filtering.
- Avoid changing `TaskStage_RunLineFollow()` unless the user accepts risk to Mode2; create a mode-specific line-follow function if needed.
- Avoid changing `TaskStage_Mode1YawCorrection()` because Mode1 and Mode2 A->B depend on it.
- Avoid changing `TASK_GRAY_ACTIVE_MASK` because the Mode2 5-channel crossing command and line-lost logic depend on the all-12-channel mask.
- If a later mode needs different line-loss, center, yaw, or finish behavior, add a new helper and new constants with the mode name in the identifier.
