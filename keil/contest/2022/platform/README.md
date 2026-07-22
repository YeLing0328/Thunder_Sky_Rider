# 2022 MSPM0硬件适配

完整接线见 `2022赛题接线与引脚.md`。

## 固定引脚

- JDY-31：PB15/UART2_TX，PB16/UART2_RX，9600 8N1。
- TOF预留：PA0/SCL，PA1/SDA（软件I2C）。

领头车JDY-31设为主机，跟随车JDY-31设为从机。两个2022 Target中UART2只用于JDY-31，必须关闭VOFA周期发送。

## UART2中断接入

当前工程已经在 `user_interrupt.c` 定义了 `UART2_IRQHandler()`，适配层不能再次定义同名函数。2022 Target的RX分支应调用：

```c
Contest2022_JDY31RxByteFromISR(
    (uint8_t)DL_UART_Main_receiveData(VOFA_UART_INST));
```

10ms任务执行：

```c
Contest2022_Mspm0Tick10ms();
Contest2022_JDY31Process();
Contest2022_Tick(&g_contest2022);
```

## TOF

默认弱实现 `Contest2022_TofReadMm()` 返回失败，使跟随车安全停车。确定TOF型号后，由具体驱动提供同名强实现。
