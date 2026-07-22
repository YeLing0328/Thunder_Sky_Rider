# 004 Keil旧用户缓存

备份时间：2026-07-20（Asia/Shanghai）

`hardwave_spi_oled.uvoptx` 和 `hardwave_spi_oled.uvguix.YELING` 保存了清理前的文件列表，导致Keil忽略新的Target分组配置。两份文件经哈希校验后移入本目录，Keil将根据当前 `.uvprojx` 自动重新生成。
