# 2026-07-20 可烧录固件

这些固件来自三个独立的单 Target 工程，均已完成 Rebuild。

| 固件 | 工程 / Target | 构建结果 | SHA-256 |
|---|---|---|---|
| `Car-2024.hex` | `hardwave_spi_oled_2024.uvprojx` / `Car-2024` | Code=52340, RO=11848, RW=1140, ZI=4076；0 error, 0 warning | `FC7CEA639A7F3BBB6CDDD740843D1930C296301F81E10F6EAFD650066CAC64C4` |
| `Car-2022-Leader.hex` | `hardwave_spi_oled_2022_leader.uvprojx` / `Car-2022-Leader` | Code=24852, RO=10852, RW=48, ZI=3400；0 error, 0 warning | `2EECE09C9815B08187F4A871B0346B3ED92F6B0AE47C9F14B8A8B789BA735D7D` |
| `Car-2022-Follower.hex` | `hardwave_spi_oled_2022_follower.uvprojx` / `Car-2022-Follower` | Code=24852, RO=10852, RW=48, ZI=3400；0 error, 0 warning | `924532A4467D2FA2358FD5FCA055C0EF5465EC441D12801A0CFB53A3B0B6A7A1` |

22 年固件配置：`C22_SAFE_TEST_MODE=1`，`C22_TOF_AVAILABLE=0`。无 TOF 时跟随车启动被禁止。

