# 001 控制模块编码转换前备份

备份时间：2026-07-20（Asia/Shanghai）

目的：在统一 `mt_test`、`mt_flag` 文件编码并继续拆分 2022/2024 控制路径前，保存可直接恢复的原始字节。

包含：

- `keil/modules/software/state_machine/mt_test.c`
- `keil/modules/software/state_machine/mt_test.h`
- `keil/modules/software/state_machine/mt_flag.c`
- `keil/modules/software/state_machine/mt_flag.h`
- `keil/hardwave_spi_oled.uvprojx`

复制后已逐文件校验 SHA-256，全部与备份时源文件一致。
