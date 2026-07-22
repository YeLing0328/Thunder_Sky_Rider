const fs = require('fs');
function save(p, s) { fs.writeFileSync(p, s, 'utf8'); console.log('updated '+p); }

let p = 'C:/Users/c/Desktop/2/docs/VOFA_WORKFLOW.md';
let s = fs.readFileSync(p, 'utf8');
s = s.replace('默认 4 → 约 25Hz', '默认 20 → 约 5Hz');
s = s.replace('## 1. 连接方式（FireWater / HC-05 / 115200 / 8N1）', '## 1. 连接方式（FireWater / HC-05 / 9600 / 8N1）');
s = s.replace('MSPM0  UART2 / PB15 (TX, 115200 8N1, 仅发不收)', 'MSPM0  UART2 / PB15 (TX, 9600 8N1, 仅发不收)');
s = s.replace('HC-05 蓝牙透传（必须先用 AT 命令设成 115200）', 'HC-05 蓝牙透传（当前实测为 9600）');
s = s.replace('**115200 8N1**', '**9600 8N1**');
s = s.replace(/### HC-05 设成 115200（一次性）[\s\S]*?### VOFA\+ 上位机设置/, `### HC-05 当前用 9600

本车这块 HC-05 透传链路已经实测为 **9600 8N1**：诊断固件在 \`UART2/PB15 @ 9600\` 时，PC 的 \`COM11\` 能稳定收到 FireWater 文本帧。为了不改接线、不进 AT 模式，工程 2 的固件已经跟随改为 9600。

9600 带宽比 115200 小很多，所以 \`VOFA_TX_DIV\` 改为 **20**，\`uartwork()\` 100Hz 下约 **5Hz** 发一帧，避免阻塞主循环。

### VOFA+ 上位机设置`);
s = s.replace('- 波特率 **115200**', '- 波特率 **9600**');
s = s.replace('（115200 带宽充足）', '（9600 链路下已降到约 5Hz）');
s = s.replace('**两端波特率是否都=115200**', '**两端波特率是否都=9600**');
s = s.replace('确认波特率 115200', '确认波特率 9600');
s = s.replace(/- 115200 8N1 ≈ 11520 字节\/秒；8 路 FireWater 浮点（2 位小数）一帧典型 ≈ 50~64 字节。[\s\S]*?- `VOFA_TX_DIV=4` → 25Hz：每 40ms 发一帧、阻塞 ~5ms，主循环占用约 13%，菜单\/OLED 流畅。/, `- 9600 8N1 ≈ 960 字节/秒；8 路 FireWater 文本帧一帧典型 ≈ 50~64 字节。
- \`UART0_send()\` 是 **阻塞**发送：9600 下单帧约 50~70ms，所以**不能高频发送**，用 \`VOFA_TX_DIV\` 分频。
- \`VOFA_TX_DIV=20\` → 约 5Hz：每 200ms 发一帧，适合当前 HC-05 默认透传速率。`);
s = s.replace(/115200/g, '9600');
s = s.replace(/VOFA_TX_DIV=4/g, 'VOFA_TX_DIV=20');
s = s.replace(/25Hz/g, '5Hz');
s = s.replace(/0\.04s/g, '0.20s');
s = s.replace(/每 40ms/g, '每 200ms');
s = s.replace(/~5ms/g, '~60ms');
s = s.replace(/默认 4/g, '默认 20');
s = s.replace(/最小 1 = 100Hz/g, '最小 1 = 100Hz，不建议在 9600 下使用');
s = s.replace(/调小（最小 1 = 100Hz，不建议在 9600 下使用，但占用高、菜单会变迟钝）/, '调小（9600 下不建议低于 20，否则阻塞明显）');
save(p, s);

p = 'C:/Users/c/Desktop/2/docs/vofa_telemetry.md';
s = fs.readFileSync(p, 'utf8');
s = s.replace('MSPM0 UART2 / PB15 (TX, 115200 8N1, 仅发)', 'MSPM0 UART2 / PB15 (TX, 9600 8N1, 仅发)');
s = s.replace('HC-05 蓝牙透传（AT 设成 115200）', 'HC-05 蓝牙透传（当前实测 9600）');
s = s.replace('VOFA_TX_DIV=4', 'VOFA_TX_DIV=20');
s = s.replace('约 25Hz', '约 5Hz');
s = s.replace('（115200 带宽够）', '（9600 下约 5Hz）');
s = s.replace(/HC-05 用 AT 设成 115200（`AT\+UART=115200,0,0`）/, 'HC-05 保持当前 9600 透传');
s = s.replace('波特率 `115200`', '波特率 `9600`');
s = s.replace(/115200/g, '9600');
s = s.replace(/0\.04s/g, '0.20s');
save(p, s);

p = 'C:/Users/c/Desktop/2/引脚分配.md';
s = fs.readFileSync(p, 'utf8');
s = s.replace('VOFA 调试串口（仅 TX，115200 8N1）', 'VOFA 调试串口（仅 TX，9600 8N1）');
save(p, s);
