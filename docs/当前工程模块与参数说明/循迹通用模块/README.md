# 循迹通用模块

这个目录把当前工程中可复用的“灰度位置计算 + PD转向 + 差速目标生成 + 丢线处理”整理为独立模块。

它目前只是文档区中的独立代码，不会自动参与当前Keil工程编译，也不会改变小车现有行为。

## 文件内容

| 文件 | 作用 |
|---|---|
| `line_follow.h` | 配置、状态、输出结构及公共接口 |
| `line_follow.c` | 位置加权、滤波、PD、限幅、斜坡、自动降速和丢线策略 |
| `接入示例.c` | 5 ms周期调用示例 |
| `参数说明.md` | 每个参数的意义和调节方向 |

## 模块包含的功能

### 1. 多路灰度加权位置

支持1～16路数字灰度。默认8路权重为：

```text
-3.5 -2.5 -1.5 -0.5 +0.5 +1.5 +2.5 +3.5
```

多个探头同时检测到线时，对有效探头权重求平均。

### 2. 中心死区和普通死区

- 中心探头压线且误差较小时，位置直接置零，减少左右摆动。
- 普通位置误差很小时也不进行修正，过滤细小噪声。

### 3. 位置低通滤波

```c
filtered += alpha * (position - filtered);
```

降低灰度跳变造成的车头抖动。

### 4. PD转向

```c
steer = Kp * filtered_position
      - Kd * (filtered_position - last_position);
```

比例项负责拉回黑线，微分项抑制快速摆动。

### 5. 转向限幅和变化率限制

- `steer_limit`限制最大左右速度差。
- `steer_step`限制每个周期转向量最多变化多少。

### 6. 弯道自动降速

转向量越大，基础速度越接近 `min_base_speed`；转向量越小，基础速度越接近 `base_speed`。

### 7. 左右轮差速输出

```c
left_target  = base_speed + steer;
right_target = base_speed - steer;
```

- `steer > 0`：向右转。
- `steer < 0`：向左转。

左右轮目标还会经过单轮速度限幅和目标变化率限制。

### 8. 三种丢线策略

| 策略 | 行为 | 适用场景 |
|---|---|---|
| `LINE_FOLLOW_LOST_HOLD_LAST` | 保持最后转向 | 短暂断线、连续弧线 |
| `LINE_FOLLOW_LOST_RETURN_ZERO` | 转向逐渐回零 | 希望丢线后逐渐直行 |
| `LINE_FOLLOW_LOST_SEARCH` | 转到指定搜索方向 | 已知出口或需要主动找线 |

`lost_confirm_ticks`用于判断全白持续多久才算真正丢线。

## 最小接入步骤

1. 将 `line_follow.h/.c`复制到目标工程。
2. 把两个文件加入Keil工程。
3. 初始化配置和状态：

```c
LineFollow_LoadDefault8(&config);
LineFollow_Reset(&state);
```

4. 每个控制周期生成灰度掩码并调用：

```c
out = LineFollow_Update(&config, &state, gray_mask, center_mask);
```

5. 将输出连接到速度闭环：

```c
v_target_l = out.left_target;
v_target_r = out.right_target;
```

6. 上层状态机根据 `out.lost_confirmed`决定是否结束当前循迹阶段。

## 传感器方向约定

默认约定：

```text
bit0/第1路 = 车体最左侧
bit7/第8路 = 车体最右侧
```

如果物理安装方向相反，可以反转权重表，不必修改模块内部代码。

## 与当前工程的关系

默认配置参考当前模式2的主要循迹参数，但没有包含以下比赛专用逻辑：

- 模式2左弧/右弧入弧方向前馈。
- 模式2 C→D宽线固定右转。
- 模式3、模式4基于陀螺仪累计转角的弧线结束保护。
- Duty任务阶段切换、蜂鸣器、LED和停车流程。

这些功能属于具体赛道状态机，应保留在业务层，不应硬编码进通用循迹模块。

