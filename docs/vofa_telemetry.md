# VOFA+ 遥测通道速查（工程 2，FireWater，I0…I7）

> ⚠️ 完整工作流（连接、HC-05 设置、图表、问题速查、刷新率）见 **[VOFA_WORKFLOW.md](VOFA_WORKFLOW.md)**。
> 本文件只留“通道速查 + 连接步骤”，通道定义以 `keil/App/seekfree_uart.c` 的 `uartwork()` 为准。

数据链路：

```
MSPM0 UART2 / PB15 (TX, 9600 8N1, 仅发)
   └─> HC-05 蓝牙透传（当前实测 9600）
        └─> PC 蓝牙虚拟串口
             └─> VOFA+  协议选 FireWater
```

- 固件发送：`uartwork()` 集中赋值 8 路 → `vofa_send_firewater()`（`keil/Hal/hal_vofa.c`）。
- 帧格式：纯文本 FireWater，`v0,v1,...,v7\n`，固定 8 路、顺序不变、保留 2 位小数。
- 节流：`VOFA_TX_DIV=10`（`seekfree_uart.c`）→ 约 10Hz（`uartwork` 本体 100Hz）。
- I0 是陀螺仪/IMU 真实 yaw 角度；I1…I7 是观察用缩放值，便于同屏查看。

## I0…I7 对照表

| VOFA | 代号 | 发送值 | 原始含义 |
|------|------|--------|----------|
| **I0** | yaw       | `imu.yaw` 原始值 | IMU 偏航角真实显示 |
| **I1** | tgt_s       | `target_theta / 30`，限幅 ±6 | 目标航向压缩显示 |
| **I2** | pos_s       | `position_output / 10`，限幅 ±10 | 位置/航向环输出压缩显示 |
| **I3** | v_avg_s     | `speed / 10`，限幅 ±10 | 整车平均速度压缩显示 |
| **I4** | v_left_s    | `left_speed / 10`，限幅 ±10 | 左轮速度压缩显示 |
| **I5** | v_right_s   | `right_speed / 10`，限幅 ±10 | 右轮速度压缩显示 |
| **I6** | v_set_s     | `speed_setup / 10`，限幅 ±10 | 设定速度压缩显示 |
| **I7** | v_tgt_r_s   | `v_target_r / 10`，限幅 ±10 | 右轮目标速度压缩显示 |

- 测量量：I0 / I3 / I4 / I5（IMU+编码器，所有模式实时有效）。
- 目标/控制量：I1 / I2 / I6 / I7（任务状态机写入，进入运行任务才有意义，待机停在旧值）。

## 连接步骤

1. HC-05 保持当前 9600 透传，与 PC 配对，得到蓝牙虚拟 COM。
2. VOFA+ → 协议与连接：数据引擎 `FireWater`；串口选该 COM；波特率 `9600`，8 数据位，1 停止位，无校验/流控（8N1）。
3. 点连接，小车上电、进入运行任务后右侧出现 `I0…I7`；数值在动 = 链路通。

> 想改通道：只动 `uartwork()` 里的 8 行 `data[i] = ...`（顺序别乱）。
> 想改刷新率：调 `VOFA_TX_DIV`，并把 VOFA+ 的 Δt 改成 0.10s（或 0.01s × `VOFA_TX_DIV`）。
> 在线调参当前不可用（VOFA 链路 TX-only，逐飞 UART1 是死链）——详见 VOFA_WORKFLOW.md 第 6 节。
