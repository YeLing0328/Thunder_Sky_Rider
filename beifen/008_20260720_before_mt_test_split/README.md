# 008 拆分 mt_test.c 前备份

- 日期：2026-07-20
- 内容：`mt_test.c/.h` 以及 2024、2022 Leader、2022 Follower 三个单 Target 工程。
- 用途：逐步拆分遗留状态机文件前的完整恢复点。
- 校验：备份后逐文件进行 SHA-256 比对，结果为 `BACKUP_HASH_OK`。

