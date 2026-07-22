---
name: diansai-m0-stable-mode12
description: Maintain the 24diansai-M0 MSPM0 contest car codebase when Mode1 and Mode2 are stable. Use when adding or tuning later modes, changing task flow, yaw control, gray-sensor line following, Keil builds, buzzer behavior, or any shared helper that could regress stable Mode1/Mode2.
---

# Diansai M0 Stable Mode1/2

## Core Rule

Treat Mode1 and Mode2 as hardware-stable baselines. Do not change their constants, state transitions, gray-sensor logic, yaw logic, stop behavior, buzzer behavior, or shared helpers unless the user explicitly asks to retune Mode1/Mode2.

When implementing a later mode, isolate new behavior in new stage IDs, new flags, or mode-specific wrappers. If a helper is shared with Mode1/Mode2, assume editing it can break the stable baseline.

## First Reads

From the project root, inspect these files before touching task code:

- `keil/Duty/2024DS_Duty.c`
- `keil/Mt/mt_test.c`
- `keil/App/app.c`
- `keil/Mt/mt_flag.h`
- `keil/Mt/mt_flag.c`
- `keil/Hal/hal_beep.c`
- `keil/Hal/hal_beep.h`

For the current stable baseline and tuned constants, read `references/current-baseline.md`.

## Workflow For New Modes

1. Identify the existing mode entry in `DS2024_duty3()`, `DS2024_duty4()`, or the new mode requested by the user.
2. Add new stages after the stable Mode1/Mode2 stage range, or reuse existing Mode3/Mode4 stage IDs only if that is the task.
3. Prefer mode-specific helpers for new behavior when the existing helper affects Mode1/Mode2.
4. Preserve `TaskMenu_Start()` startup cleanup: `Flag_Init()`, `Num2 = 0`, `task_num = task`, `Flag.task_start = 2`, `Flag.beep_on = 0`, and `hal_BeepOFF()`.
5. Preserve the high-level-active buzzer contract on PA27.
6. Build with Keil after edits and report errors, warnings, and the hex path.

## Stable Baseline Boundaries

Do not casually edit these Mode1/Mode2-sensitive functions or constants:

- `DS2024_duty1()`, `DS2024_duty2()`
- `TIMG0_IRQHandler()` branches for `Flag.Start_duty_1` and `Flag.Start_duty2_*`
- `TaskStage_RunMode1Straight()`
- `TaskStage_RunMode2Straight()`
- `TaskStage_RunLineFollow()`
- `TaskStage_RunPullback()`
- `TaskStage_Mode1YawCorrection()`
- `Gray_DistancePosition2WD()`, `Gray_LineSteer()`, `Gray_LineReadyForFollow()`, `Gray_TwoAdjacentOn()`, `Gray_ActiveCount()`
- `TASK_GRAY_ACTIVE_MASK`
- `TASK_M1_YAW_*`, `TASK_MODE2_*`, `TASK_LINE_FOLLOW_*`, `TASK_2WD_LINE_*`

If a later mode needs a different gray-sensor interpretation, create a new helper such as `Gray_LineSteer_Mx()` instead of changing `Gray_LineSteer()`.

## Build

Run from `keil`:

```powershell
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -t 'hardwave_spi_oled' -j0 -o 'Objects\codex_build.log'
```

Expected healthy result:

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

Generated hex:

```text
keil/Objects/ncontroller.hex
```

## Reporting

When finished, report:

- The exact stages or flags changed.
- Whether Mode1/Mode2 files or shared helpers were touched.
- Keil build errors/warnings.
- The hex path.
- Any real-hardware tuning constants the user should try first.
