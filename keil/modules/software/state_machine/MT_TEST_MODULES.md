# mt_test 内部模块

`mt_test.c` 目前只保留公共依赖、少量旧接口以及模块装配顺序。为保证 2024 控制时序、静态变量作用域和编译结果稳定，本阶段使用 `.inc` 内部模块，仍作为同一个 C 编译单元构建。

| 文件 | 职责 |
|---|---|
| `mt_wheel_pid.inc` | 轮速 PID、位置控制、航向控制及其共享状态 |
| `mt_motor_output.inc` | PWM 死区补偿、比较值换算、电机停机和最终输出 |
| `mt_gray_legacy.inc` | 原有 2WD 灰度位置计算与巡线转向 |
| `mt_gray_task.inc` | TaskStage 使用的灰度有效性、位置和模式 3/4 巡线计算 |
| `mt_task_stage_2024.inc` | 2024 模式 1～4 TaskStage 状态机及 10 ms 中断编排 |

这些 `.inc` 文件不能单独加入 Keil Source Group，否则会重复定义。只编译 `mt_test.c`。

009 号备份与拆分后代码重建比对结果：忽略空行后，2446 行非空源代码的内容和顺序完全一致。
