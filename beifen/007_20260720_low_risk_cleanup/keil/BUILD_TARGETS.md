# Keil构建入口

当前μVision 5.24在多Target工程缺少匹配的用户缓存时会合并不同Target的文件列表。为避免22年和24年交叉编译，请使用以下单Target工程：

| 用途 | 工程文件 | Target |
|---|---|---|
| 2024赛题 | `hardwave_spi_oled_2024.uvprojx` | `Car-2024` |
| 2022领头车 | `hardwave_spi_oled_2022_leader.uvprojx` | `Car-2022-Leader` |
| 2022跟随车 | `hardwave_spi_oled_2022_follower.uvprojx` | `Car-2022-Follower` |

`hardwave_spi_oled.uvprojx` 保留用于历史结构参考，不再作为烧录固件的推荐构建入口。

每次切换工程后执行 **Rebuild all target files**，不要依赖另一工程留下的增量对象。

2026-07-20验证结果：

- Car-2024：0错误、0警告，Code=52340。
- Car-2022-Leader：0错误、0警告，Code=24852。
- Car-2022-Follower：0错误、0警告，Code=24852。
