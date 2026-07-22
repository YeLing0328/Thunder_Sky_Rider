# 2024 赛题模式

本目录集中保存当前 2024 年赛题的模式入口与专用参数。

- `DS2024_duty1()`：模式 1
- `DS2024_duty2()`：模式 2
- `DS2024_duty3()`：模式 3
- `DS2024_duty4()`：模式 4
- `Params_Init()`：赛题参数初始化

`requirements.md` 汇总当前赛题要求和路线；`2024DS_Duty.c` 保存四种模式执行流程，`2024DS_Duty.h` 保存模式接口及本年度参数声明。公共循迹、转向、传感器、菜单和通信代码位于 `../../modules/`。

Keil Target：`Car-2024`；工程分组：`Contest-2024`。

`contest_config.h` 是本年度模块清单。Target 通过 `CONTEST_YEAR=2024` 与该配置绑定，`contest_config_check.c` 会在每次构建时校验年份。当前历史代码仍有跨层直接引用，因此关闭某个开关前，还需要在调用点加入条件编译，并从 Target 中排除对应源文件。
