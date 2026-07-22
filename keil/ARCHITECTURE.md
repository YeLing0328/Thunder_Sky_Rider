# 智能车工程目录

工程按“赛题层、通用模块层、芯片启动与配置层”组织。

```text
keil/
├─ contest/
│  ├─ README.md
│  └─ 2024/                 # 2024 年赛题、模式和专用参数
├─ modules/
│  ├─ hardware/             # 与器件、引脚或总线直接相关
│  ├─ software/             # 菜单、调度、协议、状态机
│  └─ algorithm/            # PID、滤波和数学算法
├─ startup_mspm0g350x_uvision.s
└─ hardwave_spi_oled.uvprojx
```

依赖方向为 `contest -> software/algorithm -> hardware`。通用模块不应反向包含某一年的赛题文件；目前旧代码仍有少量历史耦合，后续修改时应逐步通过接口参数消除。

## 新增一年赛题

1. 复制 `contest/_template` 为 `contest/年份`。
2. 将该年规则、模式入口、模式参数放入该目录。
3. 在 Keil 中复制 `Car-2024` Target，命名为 `Car-年份`，并设置 `CONTEST_YEAR=年份`。
4. 建立 `Contest-年份` 分组，仅启用当前年份的源文件。
5. 把新增目录加入 Include Path；不要复制通用灰度、IMU、OLED、PID 等代码。

## 模块归类规则

- 更换器件或 MCU 引脚时需要修改：`modules/hardware`。
- 不直接操作寄存器，负责流程和交互：`modules/software`。
- 输入数据并计算输出、可脱离板卡测试：`modules/algorithm`。
- 只服务某一年规则或模式：`contest/年份`。
