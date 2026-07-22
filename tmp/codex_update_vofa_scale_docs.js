const fs = require('fs');
function save(p, s) { fs.writeFileSync(p, s, 'utf8'); console.log('updated ' + p); }

let p = 'C:/Users/c/Desktop/2/docs/vofa_telemetry.md';
let s = fs.readFileSync(p, 'utf8');
s = s.replace('节流：`VOFA_TX_DIV=20`（`seekfree_uart.c`）→ 约 5Hz（`uartwork` 本体 100Hz）。', '节流：`VOFA_TX_DIV=10`（`seekfree_uart.c`）→ 约 10Hz（`uartwork` 本体 100Hz）。');
s = s.replace('通道值一律 **原始量、不缩放**（9600 下约 5Hz），波形即真实数值。', '通道值是 **观察用缩放值**（约 `-10..10`），不是原始物理量；这样各路同屏跨度更小。');
s = s.replace('| VOFA | 代号 | 真实变量 | 含义 | 范围 / 单位 |\n|------|------|---------|------|------------|\n| **I0** | yaw       | `imu.yaw`                              | IMU 偏航角（航向） | ≈ −180..180 ° |\n| **I1** | tgt_theta | `target_theta`                        | 目标航向 atan2(dy,dx) | ≈ −180..180 ° |\n| **I2** | pos_out   | `position_output`                     | 位置/航向环输出（PID） | 随整定，先 Auto |\n| **I3** | v_avg     | `smartcar_imu.state_estimation.speed` | 整车平均速度 | cm/s（0..~100） |\n| **I4** | v_left    | `smartcar_imu.left_motor_speed_cmps`  | 左轮实测速度 | cm/s（可负） |\n| **I5** | v_right   | `smartcar_imu.right_motor_speed_cmps` | 右轮实测速度 | cm/s（可负） |\n| **I6** | v_set     | `speed_setup`                         | 循迹基准速度设定 | cm/s（12..70） |\n| **I7** | v_tgt_r   | `v_target_r`                          | 右轮目标速度（含转向修正） | cm/s（≤60 钳位/部分模式） |',
`| VOFA | 代号 | 发送值 | 原始含义 |
|------|------|--------|----------|
| **I0** | yaw_s       | \`imu.yaw / 30\`，限幅 ±6 | IMU 偏航角压缩显示 |
| **I1** | tgt_s       | \`target_theta / 30\`，限幅 ±6 | 目标航向压缩显示 |
| **I2** | pos_s       | \`position_output / 10\`，限幅 ±10 | 位置/航向环输出压缩显示 |
| **I3** | v_avg_s     | \`speed / 10\`，限幅 ±10 | 整车平均速度压缩显示 |
| **I4** | v_left_s    | \`left_speed / 10\`，限幅 ±10 | 左轮速度压缩显示 |
| **I5** | v_right_s   | \`right_speed / 10\`，限幅 ±10 | 右轮速度压缩显示 |
| **I6** | v_set_s     | \`speed_setup / 10\`，限幅 ±10 | 设定速度压缩显示 |
| **I7** | v_tgt_r_s   | \`v_target_r / 10\`，限幅 ±10 | 右轮目标速度压缩显示 |`);
s = s.replace('VOFA+ 的 Δt 改成 0.01s × `VOFA_TX_DIV`', 'VOFA+ 的 Δt 改成 0.10s（或 0.01s × `VOFA_TX_DIV`）');
save(p, s);

p = 'C:/Users/c/Desktop/2/docs/VOFA_WORKFLOW.md';
s = fs.readFileSync(p, 'utf8');
s = s.replace('默认 20 → 约 5Hz', '默认 10 → 约 10Hz');
s = s.replace('9600 带宽比 115200 小很多，所以 `VOFA_TX_DIV` 改为 **20**，`uartwork()` 100Hz 下约 **5Hz** 发一帧，避免阻塞主循环。', '9600 带宽比 115200 小很多；现在发送帧已改成紧凑格式，并把 8 路值压缩到约 `-10..10`，所以 `VOFA_TX_DIV` 改为 **10**，`uartwork()` 100Hz 下约 **10Hz** 发一帧。');
s = s.replace('通道值一律 **原始量、不缩放**（9600 链路下已降到约 5Hz），波形上的数字就是真实值（保留 2 位小数）。', '通道值是 **观察用缩放值**，不是原始物理量；这样各路波形同屏跨度更小，FireWater 文本也更短。');
s = s.replace('| VOFA | 代号 | 真实变量 / 表达式 | 含义 | 范围 / 单位 | 类型 |', '| VOFA | 代号 | 发送值 | 原始含义 | 类型 |');
s = s.replace('|------|------|------------------|------|------------|------|', '|------|------|--------|----------|------|');
s = s.replace('| **I0** | yaw       | `imu.yaw`                              | IMU 偏航角（航向） | ≈ −180..180 ° | 测量 |', '| **I0** | yaw_s       | `imu.yaw / 30`，限幅 ±6 | IMU 偏航角压缩显示 | 测量 |');
s = s.replace('| **I1** | tgt_theta | `target_theta`                        | 目标航向 = `atan2(dy,dx)·180/π` | ≈ −180..180 ° | 目标 |', '| **I1** | tgt_s       | `target_theta / 30`，限幅 ±6 | 目标航向压缩显示 | 目标 |');
s = s.replace('| **I2** | pos_out   | `position_output`                     | 位置/航向环输出（PID） | 量纲随整定，先用 Auto | 控制 |', '| **I2** | pos_s       | `position_output / 10`，限幅 ±10 | 位置/航向环输出压缩显示 | 控制 |');
s = s.replace('| **I3** | v_avg     | `smartcar_imu.state_estimation.speed` | 整车平均速度 = ½(左+右) | cm/s（0..~100） | 测量 |', '| **I3** | v_avg_s     | `speed / 10`，限幅 ±10 | 整车平均速度压缩显示 | 测量 |');
s = s.replace('| **I4** | v_left    | `smartcar_imu.left_motor_speed_cmps`  | 左轮实测速度 | cm/s（可为负=倒转） | 测量 |', '| **I4** | v_left_s    | `left_speed / 10`，限幅 ±10 | 左轮速度压缩显示 | 测量 |');
s = s.replace('| **I5** | v_right   | `smartcar_imu.right_motor_speed_cmps` | 右轮实测速度 | cm/s（可为负=倒转） | 测量 |', '| **I5** | v_right_s   | `right_speed / 10`，限幅 ±10 | 右轮速度压缩显示 | 测量 |');
s = s.replace('| **I6** | v_set     | `speed_setup`                         | 循迹基准速度设定 | cm/s（典型 12..70） | 目标 |', '| **I6** | v_set_s     | `speed_setup / 10`，限幅 ±10 | 设定速度压缩显示 | 目标 |');
s = s.replace('| **I7** | v_tgt_r   | `v_target_r`                          | 右轮目标速度 = `speed_setup ± 转向修正` | cm/s（部分模式 ≤60 钳位） | 目标 |', '| **I7** | v_tgt_r_s   | `v_target_r / 10`，限幅 ±10 | 右轮目标速度压缩显示 | 目标 |');
s = s.replace('`VOFA_TX_DIV=20` → 5Hz → Δt 填 **0.20s**', '`VOFA_TX_DIV=10` → 10Hz → Δt 填 **0.10s**');
s = s.replace('- 9600 8N1 ≈ 11520 字节/秒；8 路 FireWater 浮点（2 位小数）一帧典型 ≈ 50~64 字节。\n- `UART0_send()` 是**阻塞**发送：一帧 60 字节 ≈ **5ms** 阻塞。`uartwork()` 跑 100Hz（10ms 一拍），\n  所以**不能每拍都发**，用 `VOFA_TX_DIV` 分频。\n- `VOFA_TX_DIV=20` → 5Hz：每 200ms 发一帧、阻塞 ~60ms，发送占用仍明显，但约 5Hz 足够看趋势。', '- 9600 8N1 ≈ 960 字节/秒；紧凑 FireWater 帧通常只有十几到三十多字节。\n- `UART0_send()` 是**阻塞**发送，但短帧能把阻塞时间明显降下来。\n- `VOFA_TX_DIV=10` → 约 10Hz：每 100ms 发一帧，比之前 5Hz 更顺滑。');
s = s.replace('把 `VOFA_TX_DIV` 调小（9600 下不建议低于 20，否则阻塞明显）', '把 `VOFA_TX_DIV` 调小（9600 下建议先试 8，不要一下改到 1）');
s = s.replace('继续调大（如 30 → 约 3.3Hz）', '继续调大（如 20 → 约 5Hz）');
s = s.replace(/VOFA_TX_DIV=20/g, 'VOFA_TX_DIV=10');
s = s.replace(/约 5Hz/g, '约 10Hz');
save(p, s);
