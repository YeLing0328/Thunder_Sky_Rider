# Keil 构建入口

只使用以下三个单 Target 工程。旧多 Target 工程已归档到 `beifen/007_20260720_low_risk_cleanup`，不要从备份目录构建或烧录。

| 用途 | 工程文件 | Target |
|---|---|---|
| 2024 赛题 | `hardwave_spi_oled_2024.uvprojx` | `Car-2024` |
| 2022 领头车 | `hardwave_spi_oled_2022_leader.uvprojx` | `Car-2022-Leader` |
| 2022 跟随车 | `hardwave_spi_oled_2022_follower.uvprojx` | `Car-2022-Follower` |

每次切换工程后执行 **Rebuild all target files**，不要复用其他工程留下的增量对象。

## 依赖隔离

- 2022 两个工程的 Target 全局 Include Path 不再包含 `contest/2024`。
- 旧 `mt_test.c` 仍引用 `2024DS_Duty.h` 和 `app.h`，因此只在该文件的 File Options 中添加 `contest/2024`。
- 2022 工程不会编译 2024 赛题源文件；2024 工程未引入 2022 赛题源文件。

## 2026-07-20 回归结果

- Car-2024：Code=52340，RO=11848，RW=1140，ZI=4076；0 error，0 warning。
- Car-2022-Leader：Code=24852，RO=10852，RW=48，ZI=3400；0 error，0 warning。
- Car-2022-Follower：Code=24852，RO=10852，RW=48，ZI=3400；0 error，0 warning。

可烧录 HEX 和 SHA-256 记录位于 `Releases/20260720`。

默认清理中间文件：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\clean_build_artifacts.ps1
```

默认会保留 HEX、AXF 和 `*.build_log.htm`。只有明确需要完全清空 `Objects` 时才使用 `-Full`；发布目录 `Releases` 不受影响。
