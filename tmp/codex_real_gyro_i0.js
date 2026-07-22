const fs = require('fs');

let p = 'C:/Users/c/Desktop/2/keil/App/seekfree_uart.c';
let s = fs.readFileSync(p, 'latin1');
const oldLine = 'seekfree_assistant_oscilloscope_data.data[0] = vofa_limit(imu.yaw / 30.0f, -6.0f, 6.0f);';
const newLine = 'seekfree_assistant_oscilloscope_data.data[0] = imu.yaw;';
if (!s.includes(oldLine)) throw new Error('I0 scaled yaw line not found');
s = s.replace(oldLine, newLine);
s = s.replace('/* Compact display scale: keep all VOFA channels near -10..10 for easier viewing. */', '/* I0 keeps real gyro yaw; I1..I7 are compact display values for easier viewing. */');
fs.writeFileSync(p, s, 'latin1');
console.log('patched real gyro yaw in seekfree_uart.c');

p = 'C:/Users/c/Desktop/2/docs/vofa_telemetry.md';
s = fs.readFileSync(p, 'utf8');
s = s.replace('通道值是 **观察用缩放值**（约 `-10..10`），不是原始物理量；这样各路同屏跨度更小。', 'I0 是陀螺仪/IMU 真实 yaw 角度；I1…I7 是观察用缩放值，便于同屏查看。');
s = s.replace('| **I0** | yaw_s       | `imu.yaw / 30`，限幅 ±6 | IMU 偏航角压缩显示 |', '| **I0** | yaw       | `imu.yaw` 原始值 | IMU 偏航角真实显示 |');
fs.writeFileSync(p, s, 'utf8');
console.log('patched docs/vofa_telemetry.md');

p = 'C:/Users/c/Desktop/2/docs/VOFA_WORKFLOW.md';
s = fs.readFileSync(p, 'utf8');
s = s.replace('现在发送帧已改成紧凑格式，并把 8 路值压缩到约 `-10..10`，所以 `VOFA_TX_DIV` 改为 **10**', '现在发送帧已改成紧凑格式；I0 保留陀螺仪真实 yaw，I1…I7 压缩到约 `-10..10`，所以 `VOFA_TX_DIV` 改为 **10**');
s = s.replace('通道值是 **观察用缩放值**，不是原始物理量；这样各路波形同屏跨度更小，FireWater 文本也更短。', 'I0 是陀螺仪/IMU 真实 yaw 角度；I1…I7 是观察用缩放值。这样保留航向真实值，同时其它通道同屏跨度更小。');
s = s.replace('| **I0** | yaw_s       | `imu.yaw / 30`，限幅 ±6 | IMU 偏航角压缩显示 | 测量 |', '| **I0** | yaw       | `imu.yaw` 原始值 | IMU 偏航角真实显示 | 测量 |');
fs.writeFileSync(p, s, 'utf8');
console.log('patched docs/VOFA_WORKFLOW.md');
