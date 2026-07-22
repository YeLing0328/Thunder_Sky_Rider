# 当前稳定基线

生成时间：2026-06-23。

本文件是给其他 AI 的代码盘查摘要。以当前工程为准，改动前仍要重新读源码。

## 工程入口

- Keil 工程：`keil/hardwave_spi_oled.uvprojx`
- 主菜单启动：`keil/App/app.c` 中 `TaskMenu_Start(uint8_t task)`
- 任务入口：
  - `task == 1` 调 `DS2024_duty1()`
  - `task == 2` 调 `DS2024_duty2()`
  - `task == 3` 调 `DS2024_duty3()`
  - `task == 4` 调 `DS2024_duty4()`
- 定时执行核心：`keil/Mt/mt_test.c` 中 `TIMG0_IRQHandler()`
- flag 和 step 定义：`keil/Mt/mt_flag.h`
- flag 初始化：`keil/Mt/mt_flag.c`

`TaskMenu_Start()` 当前会执行：

```c
Flag_Init();
Num2 = 0;
task_num = task;
debug_task_start = task;
Flag.task_start = 2;
Flag.beep_on = 0;
hal_BeepOFF();
```

保留这段启动清理流程。

## 模式1稳定行为

高层状态机：`DS2024_duty1()`

- `Param.Send1_Step = 0`：置 `Flag.Start_duty_1 = 1`，执行 A->B 直行。
- 完成后清 `Start/Success`，`Param.Send1_Step = 1`，`Flag.task_start = 0`，`Flag.park_on = 1`，`task_num = 0`。

执行函数：`TaskStage_RunMode1Straight(TASK_STAGE_M1_AB, ...)`

当前行为：

- 直行速度 `TASK_STRAIGHT_SPEED_CMPS = 30.0f`。
- 使用 `TaskStage_Mode1YawCorrection()` 保向。
- yaw 死区 `TASK_M1_YAW_DEADBAND_DEG = 2.0f`。
- 过滤突变：`TASK_M1_YAW_FILTER_MAX_DEG = 15.0f`，`TASK_M1_YAW_JUMP_MAX_DEG = 6.0f`，`TASK_M1_YAW_FILTER_ALPHA = 0.25f`。
- yaw 修正：`TASK_M1_YAW_KP_CMPS = 1.2f`，限幅 `TASK_M1_YAW_CORR_LIMIT_CMPS = 8.0f`。
- 至少运行 `TASK_STRAIGHT_MIN_TICKS = 100U` 后，`Gray_TwoAdjacentOn()` 成立则结束。
- 超时保护 `TASK_STRAIGHT_TIMEOUT_TICKS = 400U`。
- 结束调用 `TaskStage_FinishPoint()`：目标速度清零、`Flag.Start_Car = 0`、蜂鸣器开、蓝灯开、清 start、置 success、清内部计数。

不要随手改模式1的终点判定、yaw 保向和 `TaskStage_FinishPoint()` 行为。

## 模式2稳定行为

高层状态机：`DS2024_duty2()`

当前流程：

1. `Send2_Step = 0`：`Start_duty2_1`，A->B 直行。
2. `Send2_Step = 1`：`Start_duty2_2`，B->C 半圆循迹。
3. `Send2_Step = 2`：`Start_duty2_3`，C 点出圈拉回/对正。
4. `Send2_Step = 3`：`Start_duty2_4`，C->D 直行。
5. `Send2_Step = 5`：`Start_duty2_6`，D 点等待/刹停。
6. `Send2_Step = 4`：`Start_duty2_5`，D->A 半圆循迹并结束。

执行分支在 `TIMG0_IRQHandler()` 中和上面同步。注意：当前版本已经把 C->D 后的直接入圈改成先 D 等待，再 D->A 循迹，用于解决第二次斜线入圈时速度没降下来、冲出圈的问题。

模式2直行：`TaskStage_RunMode2Straight()`

- 速度 `TASK_MODE2_STRAIGHT_SPEED_CMPS = 26.0f`。
- A->B 使用模式1 yaw 修正的缩放：`TASK_MODE2_YAW_CORR_SCALE = 0.55f`，限幅 `TASK_MODE2_YAW_CORR_LIMIT_CMPS = 4.0f`。
- C->D 当前 yaw 修正为 `0.0f`，并有右转辅助：
  - `TASK_MODE2_CD_RIGHT_TURN_ENTER_COUNT = 5U`
  - `TASK_MODE2_CD_RIGHT_TURN_EXIT_COUNT = 3U`
  - `TASK_MODE2_CD_RIGHT_TURN_CMPS = 14.0f`
  - `TASK_MODE2_CD_RIGHT_TURN_TIMEOUT_TICKS = 220U`
- 入循迹判定用 `Gray_LineReadyForFollow()`，确认 `TASK_LINE_STOP_CONFIRM_TICKS = 3U`。
- D 点等待：`TASK_MODE2_D_WAIT_TICKS = 45U`。

模式2循迹：`TaskStage_RunLineFollow()`

- 基准速度当前被重定义为 `TASK_LINE_FOLLOW_SPEED = 18.0f`。
- 转向 `TASK_LINE_FOLLOW_KP = 3.0f`，限幅 `TASK_LINE_FOLLOW_LIMIT = 12.0f`。
- 最小速度 `TASK_MODE2_LINE_MIN_SPEED_CMPS = 12.0f`。
- 速度斜坡 `TASK_MODE2_LINE_SPEED_STEP_CMPS = 0.35f`。
- 目标斜坡 `TASK_MODE2_LINE_TARGET_STEP_CMPS = 0.90f`。
- 线丢失前最短运行 `TASK_LINE_FOLLOW_MIN_TICKS = 40U`，丢线确认 `TASK_LINE_FOLLOW_LOST_TICKS = 16U`。

C 点出圈：`TaskStage_RunPullback()`

- 目标角：`mode2_start_yaw + TASK_MODE2_C_EXIT_TARGET_DEG`
- `TASK_MODE2_C_EXIT_TARGET_DEG = 193.0f`
- 容差 `TASK_MODE2_C_EXIT_YAW_TOL_DEG = 4.0f`
- 稳定确认 `TASK_MODE2_C_EXIT_YAW_STABLE_TICKS = 8U`
- 转向比例 `TASK_MODE2_C_EXIT_YAW_KP_CMPS = 0.45f`
- 最小转向 `TASK_MODE2_C_EXIT_TURN_MIN_CMPS = 10.0f`
- 限幅 `TASK_MODE2_C_EXIT_TURN_LIMIT_CMPS = 22.0f`
- 超时 `TASK_MODE2_C_EXIT_TURN_TIMEOUT_TICKS = 260U`

不要跳过 D 等待，除非用户明确说模式2入圈停车太久。

## 模式3稳定行为

高层状态机：`DS2024_duty3()`

当前流程：

1. `Send3_Step = -1`：`Start_duty3_0`，起步转向；但 `MODE3_SKIP_START_TURN = 1` 时模式3可跳过，按摆车朝向 C 来跑。
2. `Send3_Step = 0`：`Start_duty3_1`，A->C 斜线直行。
3. `Send3_Step = 4`：`Start_duty3_5`，C 点入左弧前的 entry。
4. `Send3_Step = 1`：`Start_duty3_2`，C->B 左弧循迹。
5. `Send3_Step = 6`：`Start_duty3_7`，B 点中途转向，瞄准 B->D。
6. `Send3_Step = 2`：`Start_duty3_3`，B->D 斜线直行。
7. 完成后当前跳过 D entry-align，直接 `Send3_Step = 3`。
8. `Send3_Step = 3`：`Start_duty3_4`，D->A 右弧循迹并结束。

模式3直行：`TaskStage_RunMode3Straight()`

- 速度 `TASK_MODE3_DIAG_SPEED_CMPS = 24.0f`。
- 斜线距离保护 `TASK_MODE3_DIAG_DISTANCE_CM = 115.0f`。
- 直行超时 `TASK_MODE3_STRAIGHT_TIMEOUT_TICKS = 1000U`。
- 最小忽略时间 `TASK_MODE3_DIAG_MIN_TICKS = 100U`。
- 入弧确认 `TASK_MODE3_DIAG_ARC_CONFIRM_TICKS = 2U`。
- A->C yaw 缩放 `TASK_MODE3_DIAG_YAW_SCALE = 0.70f`，限幅 `TASK_MODE3_DIAG_YAW_LIMIT = 6.0f`。
- B->D yaw 缩放 `TASK_MODE3_BD_YAW_SCALE = 0.55f`，限幅 `TASK_MODE3_BD_YAW_LIMIT = 4.0f`。

模式3 entry：`TaskStage_RunMode3Entry()`

- `TASK_MODE3_ENTRY_LEFT_L_CMPS = 10.0f`
- `TASK_MODE3_ENTRY_LEFT_R_CMPS = 36.0f`
- `TASK_MODE3_ENTRY_RIGHT_L_CMPS = 36.0f`
- `TASK_MODE3_ENTRY_RIGHT_R_CMPS = 10.0f`
- 中心速度 `TASK_MODE3_ENTRY_CENTER_SPEED_CMPS = 13.0f`
- 确认 `TASK_MODE3_ENTRY_CONFIRM_TICKS = 3U`
- 超时 `TASK_MODE3_ENTRY_TIMEOUT_TICKS = 300U`
- `TASK_MODE3_ENTRY_SETTLE_TICKS = 0U`

模式3弧线：`TaskStage_RunMode3Arc()`

- 左弧/右弧使用 `Gray_LineSteer_M3(right_arc)`，参数独立于模式2。
- `TASK_MODE3_ARC_KP = 4.0f`
- `TASK_MODE3_ARC_KD = 0.10f`
- `TASK_MODE3_ARC_FILTER_ALPHA = 0.40f`
- `TASK_MODE3_ARC_STEER_STEP = 4.0f`
- `TASK_MODE3_ARC_LIMIT = 26.0f`
- `TASK_MODE3_ARC_SPEED = 13.0f`
- `TASK_MODE3_ARC_MIN_SPEED_CMPS = 9.0f`
- `TASK_MODE3_ARC_TARGET_STEP = 3.0f`
- 抓线低速 `TASK_MODE3_ARC_CATCH_SPEED = 5.0f`
- 抓线持续 `TASK_MODE3_ARC_CATCH_TICKS = 40U`
- 弧线结束必须有足够转角：`TASK_MODE3_ARC_MIN_TURN_DEG = 120.0f`
- 丢线确认 `TASK_MODE3_LINE_LOST_TICKS = 30U`
- fallback 丢线确认 `TASK_MODE3_LINE_LOST_FALLBACK_TICKS = 120U`
- 中心命中解锁 `TASK_MODE3_LINE_CENTER_ARM_TICKS = 3U`

中途转向：`TaskStage_RunMode3MidTurn()`

- 起步/中途实际角 `TASK_MODE3_START_TURN_REAL_DEG = 34.0f`，`TASK_MODE3_MID_TURN_REAL_DEG = 34.0f`。
- B->D 目标偏移 `TASK_MODE3_BD_TARGET_OFFSET_DEG = 247.0f`。
- 转向方向 `TASK_MODE3_BD_TURN_SIGN = 1.0f`。
- 中途转左右目标：`TASK_MODE3_MID_TURN_LEFT_CMPS = 14.0f`，`TASK_MODE3_MID_TURN_RIGHT_CMPS = 40.0f`。
- 超时 `TASK_MODE3_MID_TURN_TIMEOUT_TICKS = 390U`。

不要把模式4需求直接写进这些模式3 helper。模式4可以借鉴这些参数，但应使用自己的 stage 和 wrapper。

## 灰度策略

当前有效灰度 mask 最终为：

```c
#define TASK_GRAY_ACTIVE_MASK 0x0FFFU
```

即 12 路灰度都纳入有效范围。

关键含义：

- `Gray_TwoAdjacentOn()`：至少两个相邻传感器同时有效。
- `Gray_LineReadyForFollow()`：中心 bit6/bit7 命中，或存在相邻有效对。
- `TaskStage_GrayLineLost()`：有效 mask 下全丢线。
- `Gray_LineSteer()`：模式2的 2WD 循迹。
- `Gray_LineSteer_M3()`：模式3独立权重循迹。

新模式如果需要不同灰度解释，新增 `Gray_LineSteer_M4()` 这类函数，不要改模式2/3使用的现有灰度 helper。

## 停车和蜂鸣器

蜂鸣器硬件：PA27，高电平有效。

```c
hal_BeepON():  DL_GPIO_setPins(BEEP_PORT, BEEP_PIN)
hal_BeepOFF(): DL_GPIO_clearPins(BEEP_PORT, BEEP_PIN)
```

最终停车常用 `TaskStage_FinishPoint()`，它会停车、蜂鸣、蓝灯、置 success。中间交接常用：

- `TaskStage_FinishHandoff()`：不停电机，只做阶段切换。
- `TaskStage_FinishStopHandoff()`：清速度目标并 `Flag.Start_Car = 0`，再阶段切换。
- `TaskStage_RunWait()`：停车等待，D 点等待有专用 `TASK_MODE2_D_WAIT_TICKS`。

写新模式时明确区分“最终停车”和“阶段交接”，不要把中间交接误写成最终停车。

## 编码和构建

不要批量重编码源码。当前文件中有旧中文注释显示为乱码，新增注释优先用 ASCII，或确保编辑器不会破坏原文件编码。任何改动后必须 Keil 构建。

构建命令：

```powershell
cd keil
& 'D:\keil5\UV4\UV4.exe' -b 'hardwave_spi_oled.uvprojx' -o 'build_codex.log'
```

期望结果：

```text
".\Objects\ncontroller.axf" - 0 Error(s), 0 Warning(s).
```

输出：

```text
keil/Objects/ncontroller.hex
```
