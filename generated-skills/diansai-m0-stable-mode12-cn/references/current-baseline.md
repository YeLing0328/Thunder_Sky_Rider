# 24diansai-M0-11 当前稳定基线

这份文档记录当前本地代码中已经比较稳定的模式1和模式2行为。给其他 AI 写后续模式时，应让它优先遵守这里的边界，避免把稳定版改坏。

## 项目地图

- Keil 工程：`keil/hardwave_spi_oled.uvprojx`
- 高层任务状态机：`keil/Duty/2024DS_Duty.c`
- 分段执行、速度目标、灰度/yaw helper：`keil/Mt/mt_test.c`
- 标志位和步骤变量：`keil/Mt/mt_flag.h`、`keil/Mt/mt_flag.c`
- 菜单启动入口：`keil/App/app.c`
- 蜂鸣器：`keil/Hal/hal_beep.c`、`keil/Hal/hal_beep.h`

`keil/Mt/mt_test.c` 里的 `TIMG0_IRQHandler()` 负责分发当前激活的任务段。旧注释里有 10ms 的说法，但当前调好的任务参数按 5ms/tick 理解。

## 启动约定

`keil/App/app.c` 的 `TaskMenu_Start()` 必须让每次任务从干净状态启动：

- `Flag_Init()`
- `Num2 = 0`
- `task_num = task`
- `Flag.task_start = 2`
- `Flag.beep_on = 0`
- `hal_BeepOFF()`
- 根据 task 调用 `DS2024_duty1()`、`DS2024_duty2()`、`DS2024_duty3()` 或 `DS2024_duty4()`

## 蜂鸣器约定

蜂鸣器硬件假设：PA27 高电平有效。

- `BEEP_PORT = GPIOA`
- `BEEP_PIN = DL_GPIO_PIN_27`
- `hal_BeepON()` 使用 `DL_GPIO_setPins(BEEP_PORT, BEEP_PIN)`
- `hal_BeepOFF()` 使用 `DL_GPIO_clearPins(BEEP_PORT, BEEP_PIN)`

不要为了“修蜂鸣器”随便反转电平，除非用户明确说明硬件已经改了。

## 模式1稳定行为

高层流程：

1. `DS2024_duty1()` 置位 `Flag.Start_duty_1`。
2. `TIMG0_IRQHandler()` 执行 `TaskStage_RunMode1Straight(TASK_STAGE_M1_AB, ...)`。
3. 完成后 `Param.Send1_Step = 1`，清 `Flag.task_start`，置 `Flag.park_on = 1`，并让 `task_num = 0`。

运动行为：

- 直行速度：`TASK_STRAIGHT_SPEED_CMPS = 30.0f`
- 使用 `TaskStage_Mode1YawCorrection()` 保持阶段开始时的航向。
- 左右轮混合：`v_target_l = speed + yaw_correction`，`v_target_r = speed - yaw_correction`
- 经过起步忽略窗口后，检测到 `Gray_TwoAdjacentOn()` 即认为到达线；或超时保护结束。

当前 yaw 参数：

```c
TASK_M1_YAW_DEADBAND_DEG       2.0f
TASK_M1_YAW_FILTER_MAX_DEG    15.0f
TASK_M1_YAW_JUMP_MAX_DEG       6.0f
TASK_M1_YAW_FILTER_ALPHA       0.25f
TASK_M1_YAW_KP_CMPS            1.2f
TASK_M1_YAW_CORR_LIMIT_CMPS    8.0f
```

写后续模式时不要改这些参数。

## 模式2稳定状态流

`DS2024_duty2()` 正常流程：

1. `Send2_Step = 0`：`Flag.Start_duty2_1`，A->B 直行。
2. `Send2_Step = 1`：`Flag.Start_duty2_2`，B->C 循迹。
3. `Send2_Step = 2`：`Flag.Start_duty2_3`，C 出圈 yaw 对准。
4. `Send2_Step = 3`：`Flag.Start_duty2_4`，C->D 直行。
5. `Send2_Step = 4`：`Flag.Start_duty2_5`，D->A 循迹并完成。

`Start_duty2_6` 和 `Start_duty2_7` 的等待分支还在代码里，但正常模式2流程已经跳过它们。

## 模式2 A->B 直行

`TaskStage_RunMode2Straight(TASK_STAGE_M2_AB, ...)`：

- 阶段开始时记录 `mode2_start_yaw = angle.z`
- 基础速度：`TASK_MODE2_STRAIGHT_SPEED_CMPS = 26.0f`
- 使用 Mode1 yaw 修正，但缩小：

```c
TASK_MODE2_YAW_CORR_SCALE       0.55f
TASK_MODE2_YAW_CORR_LIMIT_CMPS  4.0f
```

- 经过 `TASK_STRAIGHT_MIN_TICKS = 100U` 后，`Gray_LineReadyForFollow()` 连续确认 `TASK_LINE_STOP_CONFIRM_TICKS = 3U` 即结束；或 `TASK_STRAIGHT_TIMEOUT_TICKS = 400U` 超时保护结束。

## 模式2 B->C 和 D->A 循迹

两个半圆都使用 `TaskStage_RunLineFollow()`。

当前有效参数：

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

循迹逻辑：

- `Gray_DistancePosition2WD()` 把 12 路灰度转换成线位置。
- 当前权重是实车调过的非对称值：bit1..bit12 = `-4, -3, -2, -1, 0, 0, +1, +2, +3, +4, +5, +6`。
- `Gray_CenterBit7On()` 把 bit6 或 bit7 视为中心命中。
- `Gray_LineSteer()` 做滤波、PD 和限幅。
- 速度混合：`left = base_speed + steer`，`right = base_speed - steer`。
- 转向量越大，`line_base_speed` 越接近 `TASK_MODE2_LINE_MIN_SPEED_CMPS`。
- 半圆结束条件：至少运行 `TASK_LINE_FOLLOW_MIN_TICKS = 40U` 后，所有有效灰度丢线持续 `TASK_LINE_FOLLOW_LOST_TICKS = 16U`。

不要把当前模式2半圆改成纯距离结束；当前稳定版是灰度传感器驱动的。

## 模式2 C 出圈 yaw 对准

旧的固定差速 pullback 已经被替换。现在 `TaskStage_RunPullback()` 会用模式2启动时记录的 yaw，在 C 出圈后先把车头对准，再进入 C->D。

当前实车参数：

```c
TASK_MODE2_C_EXIT_TARGET_DEG          193.0f
TASK_MODE2_C_EXIT_YAW_TOL_DEG           4.0f
TASK_MODE2_C_EXIT_YAW_STABLE_TICKS      8U
TASK_MODE2_C_EXIT_YAW_KP_CMPS           0.45f
TASK_MODE2_C_EXIT_TURN_MIN_CMPS        10.0f
TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS      22.0f
TASK_MODE2_C_EXIT_TURN_TIMEOUT_TICKS  260U
```

重要：概念上是“启动角 + 180 度”，但当前稳定实车值已经调成 `193.0f`。除非用户明确要求重新调模式2，否则不要改回 180。

对准逻辑：

- 目标 yaw = `mode2_start_yaw + TASK_MODE2_C_EXIT_TARGET_DEG`
- 误差 = `TaskStage_AngleDelta(target_yaw, angle.z)`
- 进入允许误差后停车，并等待稳定 tick。
- 未到角度时原地转：`v_target_l = turn_cmd`，`v_target_r = -turn_cmd`
- 完成后调用 `TaskStage_FinishStopHandoff()`，继续 C->D 直行。

## 模式2 C->D 直行

`TaskStage_RunMode2Straight(TASK_STAGE_M2_CD, ...)`：

- 基础速度：`TASK_MODE2_STRAIGHT_SPEED_CMPS = 26.0f`
- 不再保持 yaw：`yaw_correction = 0.0f`
- 正常交接仍然使用 `Gray_LineReadyForFollow()`、同样的确认次数和超时保护。

C->D 额外的 5 路灰度触发右转逻辑：

```c
TASK_MODE2_CD_RIGHT_TURN_ENTER_COUNT        5U
TASK_MODE2_CD_RIGHT_TURN_EXIT_COUNT         3U
TASK_MODE2_CD_RIGHT_TURN_CMPS              14.0f
TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS    220U
```

当 C->D 直行时看到 5 路及以上有效灰度：

- 立刻停车并进入原地右转。
- 右转时 `v_target_l = +14.0f`，`v_target_r = -14.0f`。
- 当有效灰度变成 3 路及以下，或超时，退出右转。
- 然后继续 D->A 循迹。

如果 C->D 期间没有看到 5 路及以上灰度，就不进入这个指令。

## 灰度传感器基线

有效 mask：

```c
TASK_GRAY_ACTIVE_MASK = 0x0FFFU
```

含义：使用 12 路 state bit。

helper 含义：

- `Gray_TwoAdjacentOn()`：至少两个相邻灰度同时有效。
- `Gray_AnyActiveOn()`：mask 内任意一路有效。
- `Gray_ActiveCount()`：统计 mask 内有效灰度路数。
- `Gray_LineReadyForFollow()`：bit6/bit7 中心命中，或任意相邻对命中。
- `TaskStage_GrayLineLost()`：mask 内所有灰度都无效。

## 完成行为

`TaskStage_FinishPoint()` 会停止目标速度，清 `Flag.Start_Car`，置 `Flag.beep_on = 1`，调用 `hal_BeepON()`，打开蓝灯，清当前 start flag，置 success flag，并重置阶段计数。

`TaskStage_FinishStopHandoff()` 用于内部交接：停车，但不触发点位蜂鸣。

最终任务完成时置 `Flag.park_on = 1`，触发停车蜂鸣节奏。

## 编译基线

使用 Keil：

```powershell
cd keil
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -t 'hardwave_spi_oled' -j0 -o 'Objects\codex_build.log'
```

健康输出：

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

生成 hex：

```text
keil/Objects/ncontroller.hex
```

## 给后续模式的建议

- 写后续模式时不要改 Mode1/Mode2 常量。
- 避免改 `Gray_LineSteer()` 或 `Gray_DistancePosition2WD()`，因为 Mode2 依赖当前权重和滤波。
- 避免改 `TaskStage_RunLineFollow()`；如果新模式需要不同循迹，另写模式专用函数。
- 避免改 `TaskStage_Mode1YawCorrection()`，因为 Mode1 和 Mode2 A->B 都依赖它。
- 避免改 `TASK_GRAY_ACTIVE_MASK`，因为 Mode2 的 5 路灰度触发逻辑和丢线逻辑都依赖 12 路 mask。
- 如果新模式需要不同丢线、中心、yaw 或完成行为，新增带模式名的 helper 和常量。
