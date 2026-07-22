---
name: diansai-m0-stable-mode12-cn
description: 维护 24diansai-M0 MSPM0 电赛小车代码，并保护当前已经稳定的模式1和模式2。适用于新增或调试后续模式、修改任务流程、陀螺仪 yaw 控制、灰度循迹、Keil 编译、蜂鸣器逻辑，或任何可能影响稳定版 Mode1/Mode2 的共享函数。
---

# 电赛 M0 稳定版模式1/模式2

## 核心规则

把模式1和模式2当作已经通过实车验证的稳定基线。除非用户明确要求重新调模式1/模式2，否则不要改它们的常量、状态跳转、灰度识别逻辑、yaw 控制、停车行为、蜂鸣器行为或共享 helper。

写后续模式时，优先使用新的 stage id、新 flag，或新增“模式专用”函数。只要某个 helper 被 Mode1/Mode2 共用，就默认它是稳定基线的一部分，修改前必须非常谨慎。

## 开始前先读

从项目根目录开始，动任务代码前先检查这些文件：

- `keil/Duty/2024DS_Duty.c`
- `keil/Mt/mt_test.c`
- `keil/App/app.c`
- `keil/Mt/mt_flag.h`
- `keil/Mt/mt_flag.c`
- `keil/Hal/hal_beep.c`
- `keil/Hal/hal_beep.h`

需要当前稳定参数和实车逻辑细节时，读取 `references/current-baseline.md`。

## 写新模式的流程

1. 先确认用户要写的是 `DS2024_duty3()`、`DS2024_duty4()`，还是新的模式入口。
2. 新增 stage 时，不要挤占模式1/模式2的 stage 和 flag。
3. 新行为尽量写成模式专用 helper，避免改动 Mode1/Mode2 正在用的通用函数。
4. 保留 `TaskMenu_Start()` 的启动清理流程：`Flag_Init()`、`Num2 = 0`、`task_num = task`、`Flag.task_start = 2`、`Flag.beep_on = 0`、`hal_BeepOFF()`。
5. 保留蜂鸣器 PA27 高电平有效的硬件假设。
6. 改完后用 Keil 编译，并报告错误数、警告数和 hex 路径。

## 稳定基线边界

不要随手改这些模式1/模式2敏感入口：

- `DS2024_duty1()`、`DS2024_duty2()`
- `TIMG0_IRQHandler()` 里 `Flag.Start_duty_1` 和 `Flag.Start_duty2_*` 的分支
- `TaskStage_RunMode1Straight()`
- `TaskStage_RunMode2Straight()`
- `TaskStage_RunLineFollow()`
- `TaskStage_RunPullback()`
- `TaskStage_Mode1YawCorrection()`
- `Gray_DistancePosition2WD()`、`Gray_LineSteer()`、`Gray_LineReadyForFollow()`、`Gray_TwoAdjacentOn()`、`Gray_ActiveCount()`
- `TASK_GRAY_ACTIVE_MASK`
- `TASK_M1_YAW_*`、`TASK_MODE2_*`、`TASK_LINE_FOLLOW_*`、`TASK_2WD_LINE_*`

如果后续模式需要不同的灰度解释方式，新建类似 `Gray_LineSteer_Mx()` 的函数，不要直接改 `Gray_LineSteer()`。

## 编译

在 `keil` 目录下运行：

```powershell
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -t 'hardwave_spi_oled' -j0 -o 'Objects\codex_build.log'
```

健康结果应为：

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

生成 hex：

```text
keil/Objects/ncontroller.hex
```

## 汇报格式

完成后汇报：

- 改了哪些 stage、flag 或 helper。
- 是否触碰了 Mode1/Mode2 文件或共享函数。
- Keil 编译错误数和警告数。
- hex 文件路径。
- 需要用户实车优先尝试的调参常量。
