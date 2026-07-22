# 通用模块

- `hardware/`：灰度、IMU、OLED、UART、按键、电机、编码器、存储等器件适配。
- `software/`：OLED 菜单、协作式调度、状态机和串行通信协议。
- `algorithm/`：PID、滑动滤波、IMU 滤波和数学工具。

模块应尽量不包含 `contest/年份` 下的头文件，以便跨年份复用。
