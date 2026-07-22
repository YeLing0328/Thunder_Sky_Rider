# 2022年C题：小车跟随行驶系统

本目录依据赛题截图和 `Contest_Template/2022-C` 参考工程生成。代码将赛题状态机与MSPM0硬件隔离，领头车和跟随车使用同一套公共接口，通过角色参数选择。

## 文件标注

- `contest_2022_leader.c`：**领头小车代码**，负责四项任务、圈数、内外圈选择、E点等待和广播命令。
- `contest_2022_follower.c`：**跟随小车代码**，负责20 cm间距PID、紧急防撞、通信超时停车和第三项内外圈切换。
- `contest_2022.c/.h`：公共入口和运行状态。
- `contest_2022_protocol.c/.h`：双车通信帧、校验和。
- `contest_2022_platform.h`：必须连接到实际硬件的适配接口。
- `contest_2022_config.h`：速度、距离、超时和PID参数。

## 四项任务

1. 领头车外圈1圈、30 cm/s；跟随车保持20 cm。
2. 领头车外圈2圈、50 cm/s；跟随车追上并保持20 cm。
3. 连续3圈：第1圈两车外圈；第2圈领头外圈、跟随内圈；第3圈领头内圈、跟随外圈。
4. 领头车外圈100 cm/s，在E点停车并提示5秒，然后继续，到A点结束。

## 接入方法

主程序分别初始化角色：

```c
Contest2022 car;
Contest2022Platform io = {
    .millis = Board_Millis,
    .line_error = Board_LineError,
    .stop_mark_event = Board_StopMarkEvent,
    .front_distance_mm = Board_TofDistanceMm,
    .set_wheel_speed_cmps = Board_SetWheelSpeed,
    .stop_motors = Board_StopMotors,
    .alert = Board_Alert,
    .radio_send = Board_RadioSend,
};

/* 领头车固件 */
Contest2022_Init(&car, C22_ROLE_LEADER, &io);

/* 跟随车固件：另一个Target中使用 */
Contest2022_Init(&car, C22_ROLE_FOLLOWER, &io);
```

10 ms任务调用：

```c
Contest2022_Tick(&car);
```

蓝牙接收到完整帧后，跟随车调用：

```c
Contest2022_OnRadioData(&car, rx_data, rx_length);
```

菜单启动任务：

```c
Contest2022_Start(&car, C22_MISSION_1);
```

## 必须完成的硬件工作

当前主工程没有可用的车间蓝牙UART和TOF测距驱动，必须实现 `contest_2022_platform.h` 中对应回调。`stop_mark_event()` 必须提供去抖后的“新标志事件”，不能在车辆压住黑线期间连续返回true。

参考工程中的 `spin_turn()`、`update_turn_control()` 等是空实现，本生成代码没有依赖这些占位函数。

## 上车前标定

- 确认速度单位为cm/s，并重新标定四轮速度PID。
- 标定灰度外圈/内圈的位置误差方向。
- 标定TOF的20 cm零点，验证9 cm紧急停车阈值。
- 验证通信断开500 ms后跟随车停车。
- 领头车每100 ms发送一次心跳，防止正常运行被误判为失联。
- 低速验证A点和E点标志出现顺序，再测试100 cm/s。

## OLED菜单

2022 Leader/Follower Target使用独立的 `contest_2022_menu.c/.h`，不调用混有
2024任务逻辑的通用 `hal_KeyProc()`：

- K1/K2：循环选择任务1～4。
- K4：确认任务并开始3秒安全倒计时。
- K3：倒计时期间取消；运行期间紧急停车。
- 完成或故障后按K4确认，返回待启动页面，不会自动重新启动。

菜单每10 ms处理按键，OLED每100 ms刷新。等待、倒计时、完成和故障状态均持续
关闭电机。当前 `C22_TOF_AVAILABLE=0`，Follower会显示 `TOF: MISSING` 并禁止启动；
安装并验证真实TOF驱动后才能将其改为1。
