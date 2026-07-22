---
name: diansai-m0-stable-mode123-cn
description: 维护 24diansai-M0 MSPM0/Keil 电赛小车代码，并保护当前已经实车验证较稳定的模式1、模式2、模式3。使用场景包括：盘查当前代码、开发模式4或后续新模式、调整任务状态机、修改 TIMG0_IRQHandler、灰度循迹、yaw 保向、蜂鸣器/停车行为、Keil 构建，或任何可能影响稳定 Mode1/Mode2/Mode3 的共享函数和常量。
---

# 电赛 M0 稳定模式 1-3

## 核心原则

把当前模式1、模式2、模式3当作实车稳定基线。除非用户明确要求重调这三个模式，否则不要改它们的状态跳转、flag、stage id、速度常量、灰度判定、yaw 保向、停车/蜂鸣器行为，或它们正在使用的共享 helper。

开发模式4或后续模式时，优先新增独立的 `Send4_Step`、`Start_duty4_*`/`Success_duty4_*`、新的 stage id，以及模式专用 helper。避免复用或改动 `Start_duty3_*` 分支，因为当前模式3已经稳定，模式4历史代码又和模式3共享入口，最容易互相带偏。

## 开始前

从工程根目录开始，先确认存在 `keil/hardwave_spi_oled.uvprojx`。改任务逻辑前至少阅读：

- `keil/Duty/2024DS_Duty.c`
- `keil/Mt/mt_test.c`
- `keil/Mt/mt_flag.h`
- `keil/Mt/mt_flag.c`
- `keil/App/app.c`
- `keil/Hal/hal_beep.c`
- `keil/Hal/hal_beep.h`

需要当前稳定基线细节时，读取 `references/current-baseline.md`。它记录了本 skill 生成时的模式1/2/3流程、敏感函数、关键常量和写新模式的边界。

## 工作流程

1. 先判断用户是在修稳定模式，还是写新模式。默认按“写新模式，不碰模式1/2/3”处理。
2. 盘查 `DS2024_duty1()`、`DS2024_duty2()`、`DS2024_duty3()` 和 `TIMG0_IRQHandler()` 的分支关系，再决定接入点。
3. 写新模式时使用新的状态变量、flag 和 stage id。不要把新模式逻辑塞进模式1/2/3正在使用的分支。
4. 如果必须复用灰度或 yaw helper，先确认该 helper 是否被模式1/2/3使用；被使用时，优先包一层模式专用 helper。
5. 保留启动清理流程：`Flag_Init()`、`Num2 = 0`、`task_num = task`、`Flag.task_start = 2`、`Flag.beep_on = 0`、`hal_BeepOFF()`。
6. 保留 PA27 蜂鸣器高电平有效：`hal_BeepON()` set pins，`hal_BeepOFF()` clear pins。
7. 改完后用 Keil 构建，并报告错误数、警告数和 hex 路径。

## 稳定边界

默认不要改这些稳定入口和共享行为：

- `DS2024_duty1()`、`DS2024_duty2()`、`DS2024_duty3()`
- `TIMG0_IRQHandler()` 中 `Flag.Start_duty_1`、`Flag.Start_duty2_*`、`Flag.Start_duty3_*` 的既有分支
- `TaskStage_RunMode1Straight()`
- `TaskStage_RunMode2Straight()`
- `TaskStage_RunMode3StartTurn()`
- `TaskStage_RunMode3Straight()`
- `TaskStage_RunMode3Entry()`
- `TaskStage_RunMode3Arc()`
- `TaskStage_RunMode3MidTurn()`
- `TaskStage_RunLineFollow()`，因为模式2和部分模式3路径都会受影响
- `TaskStage_RunPullback()`、`TaskStage_RunWait()`
- `TaskStage_Mode1YawCorrection()`
- `Gray_LineReadyForFollow()`、`Gray_TwoAdjacentOn()`、`Gray_ActiveCount()`、`Gray_LineSteer()`、`Gray_LineSteer_M3()`
- `TASK_M1_YAW_*`、`TASK_MODE2_*`、`TASK_LINE_*`、`TASK_2WD_LINE_*`、`TASK_MODE3_*`

如果用户明确要求调整模式1/2/3，先说明会影响哪个稳定段，并尽量只改一个常量或一个分支。

## 新模式建议

写模式4或后续模式时，优先这样做：

- 在 `Param_InitTypeDef` 中使用 `Send4_Step` 或新增专用 step。
- 在 `Flag_InitTypeDef` 中新增 `Start_duty4_*` 和 `Success_duty4_*`，并在 `Flag_Init()` 清零。
- 在 `mt_test.c` 中新增 `TASK_STAGE_M4_*`，编号放在当前 `TASK_STAGE_M3_ENTRY_RIGHT` 之后。
- 新增 `TaskStage_RunMode4...()` helper；不要直接改模式3 helper来“顺便支持模式4”。
- 在 `DS2024_duty4()` 里组织高层状态机，在 `TIMG0_IRQHandler()` 里接执行分支。
- 需要复用稳定动作时，复制思路和参数，不要改原函数的行为面。

## 构建

在 `keil` 目录运行：

```powershell
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -o 'build_codex.log'
```

健康结果应为：

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

hex 路径：

```text
keil/Objects/ncontroller.hex
```

## 汇报

完成后汇报：

- 新增或修改了哪些 step、flag、stage 和 helper。
- 是否触碰模式1/2/3稳定边界。
- Keil 错误数、警告数、hex 路径。
- 需要实车优先验证的现象，例如早停、晚停、冲出圈、线丢失、误触发或超时保护。
