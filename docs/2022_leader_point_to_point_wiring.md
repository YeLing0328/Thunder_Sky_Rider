# 2022 年 C 题主车逐根接线文件

适用 Target：`Car-2022-Leader`

## 感为八路模拟灰度

| 模块端子 | 主控引脚 | 说明 |
|---|---|---|
| VCC | 3V3 | 推荐 3.3 V 供电 |
| GND | GND | 公共地 |
| A0 | PA23 | 通道地址 0 |
| A1 | PB24 | 通道地址 1 |
| A2 | PB23 | 通道地址 2 |
| AO | PA24 / ADC0_CH3 | 模拟灰度输入，必须不超过 3.3 V |

## JDY-31 无线模块（主车设为主机模式）

| JDY-31 | 主控引脚 | 说明 |
|---|---|---|
| TXD | PB16 / UART2_RX | 模块发送，MCU 接收 |
| RXD | PB15 / UART2_TX | MCU 发送，模块接收 |
| GND | GND | 公共地 |
| VCC | 按模块标称供电 | 串口电平必须兼容 3.3 V |

通信参数固定为 `9600 baud、8N1`。PB15/PB16 在本 Target 中专用于 JDY-31，不能同时连接 VOFA。

## IMU660RA

| IMU660RA | 主控引脚 |
|---|---|
| SCLK | PA12 / SPI0_SCLK |
| MISO/POCI | PA13 / SPI0_POCI |
| MOSI/PICO | PA14 / SPI0_PICO |
| CS | PB14 |
| VCC | 3V3 |
| GND | GND |

## TB6612 与两路后轮电机

| TB6612 | 主控/负载 | 说明 |
|---|---|---|
| VCC | 3V3 | 逻辑电源 |
| STBY | 3V3 | 必须拉高 |
| VM | 电机电池正极 | 不接主控 3V3 |
| GND | 电池负极 + 主控 GND | 必须共地 |
| PWMB | PB10 | 左后 LR PWM |
| BIN1/BIN2 | PB6/PB7 | 左后 LR 方向 |
| B01/B02 | 左后电机 | 电机功率输出 |
| PWMA | PB11 | 右后 RR PWM |
| AIN1/AIN2 | PB8/PB9 | 右后 RR 方向 |
| A01/A02 | 右后电机 | 电机功率输出 |

## 编码器

| 编码器 | 主控引脚 |
|---|---|
| 左后 LR A/B | PB2 / PB3 |
| 右后 RR A/B | PB20 / PA22 |
| 两编码器 VCC | 3V3 |
| 两编码器 GND | GND |

编码器 A/B 输出必须兼容 3.3 V。

## OLED、按键、蜂鸣器和下载口

| 功能 | 主控引脚/接法 |
|---|---|
| OLED SCL | PA16 |
| OLED SDA | PA17 |
| OLED VCC/GND | 3V3 / GND |
| K1 | PB19 ↔ 按键 ↔ GND |
| K2 | PA18 ↔ 按键 ↔ GND |
| K3 紧急停车 | PB17 ↔ 按键 ↔ GND |
| K4 确认启动 | PB18 ↔ 按键 ↔ GND |
| 有源蜂鸣器信号 | PA27 |
| SWDIO | PA19 |
| SWCLK | PA20 |

按键低电平有效。蜂鸣器模块若电流超过 MCU GPIO 能力，必须增加三极管或 MOS 管驱动。

## 主车明确不接

- TOF 不属于主车硬件；PA0/PA1 是跟随车 TOF 的预留软件 I²C。
- 前轮电机和前轮编码器不参与当前两驱控制。
- PB15/PB16 已用于 JDY-31，禁止同时作为 VOFA 调试串口。

## 供电关系

```text
电机电池正极 ──> TB6612 VM
电机电池负极 ──┬──> TB6612 GND
                └──> 主控 GND

主控 3V3 ──┬──> 灰度 VCC
            ├──> OLED VCC
            ├──> IMU VCC
            ├──> TB6612 VCC、STBY
            └──> 两路编码器 VCC
```

JDY-31 的 VCC 应按购买模块丝印或数据手册确认；无论其供电电压是多少，UART 信号电平必须兼容 3.3 V。
