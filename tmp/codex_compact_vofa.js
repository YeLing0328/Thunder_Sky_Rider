const fs = require('fs');

function patchLatin1(path, fn) {
  const before = fs.readFileSync(path, 'latin1');
  const after = fn(before);
  if (after === before) throw new Error('no change: ' + path);
  fs.writeFileSync(path, after, 'latin1');
  console.log('patched ' + path);
}

patchLatin1('C:/Users/c/Desktop/2/keil/Hal/hal_vofa.c', (s) => {
  s = s.replace(' * 2 decimals using manual integer<->ASCII (no float printf dependency / no extra\r\n * library cost). VOFA+ parses each comma-separated token as a float, so 2 decimals\r\n * are plenty for waveforms. Sent over UART0_send (= VOFA_UART_INST = UART2/PB15,',
                ' * compact fixed point using manual integer<->ASCII (no float printf dependency / no extra\r\n * library cost). Values keep 1 decimal only when needed and trim trailing .0.\r\n * Sent over UART0_send (= VOFA_UART_INST = UART2/PB15,');
  const oldBlock = `        float v = vals[i];\r\n        long v100;\r\n        uint32_t u, ipart, frac;\r\n\r\n        if (i > 0U) {\r\n            vofa_fw_buf[len++] = ',';\r\n        }\r\n        /* round to 1/100 keeping the sign */\r\n        if (v >= 0.0f) {\r\n            v100 = (long)(v * 100.0f + 0.5f);\r\n        } else {\r\n            v100 = -(long)(-v * 100.0f + 0.5f);\r\n        }\r\n        if (v100 < 0) {\r\n            vofa_fw_buf[len++] = '-';\r\n            u = (uint32_t)(-v100);\r\n        } else {\r\n            u = (uint32_t)v100;\r\n        }\r\n        ipart = u / 100U;\r\n        frac  = u % 100U;\r\n\r\n        len += vofa_fw_put_u32(&vofa_fw_buf[len], ipart);\r\n        vofa_fw_buf[len++] = '.';\r\n        vofa_fw_buf[len++] = (uint8_t)('0' + (frac / 10U));\r\n        vofa_fw_buf[len++] = (uint8_t)('0' + (frac % 10U));`;
  const newBlock = `        float v = vals[i];\r\n        long v10;\r\n        uint32_t u, ipart, frac;\r\n\r\n        if (i > 0U) {\r\n            vofa_fw_buf[len++] = ',';\r\n        }\r\n        /* round to 1/10 keeping the sign; omit trailing .0 to reduce bytes */\r\n        if (v >= 0.0f) {\r\n            v10 = (long)(v * 10.0f + 0.5f);\r\n        } else {\r\n            v10 = -(long)(-v * 10.0f + 0.5f);\r\n        }\r\n        if (v10 < 0) {\r\n            vofa_fw_buf[len++] = '-';\r\n            u = (uint32_t)(-v10);\r\n        } else {\r\n            u = (uint32_t)v10;\r\n        }\r\n        ipart = u / 10U;\r\n        frac  = u % 10U;\r\n\r\n        len += vofa_fw_put_u32(&vofa_fw_buf[len], ipart);\r\n        if (frac != 0U) {\r\n            vofa_fw_buf[len++] = '.';\r\n            vofa_fw_buf[len++] = (uint8_t)('0' + frac);\r\n        }`;
  if (!s.includes(oldBlock)) throw new Error('hal_vofa block not found');
  s = s.replace(oldBlock, newBlock);
  return s;
});

patchLatin1('C:/Users/c/Desktop/2/keil/App/seekfree_uart.c', (s) => {
  s = s.replace(' * so VOFA_TX_DIV=20 -> ~5Hz. The VOFA UART send is blocking at 9600,\r\n * so do NOT send every tick or it stalls the menu/main loop. Raise this\r\n * number to slow the waveform / free CPU; lower it (down to 1 = 100Hz) for faster\r\n * waveforms at the cost of main-loop time. */\r\n#define VOFA_TX_DIV   20U',
                ' * so VOFA_TX_DIV=10 -> ~10Hz. Values are scaled before sending and\r\n * the FireWater formatter is compact, so the 9600 link stays usable. Raise this\r\n * number to slow the waveform / free CPU; lower it only if the menu still feels\r\n * responsive. */\r\n#define VOFA_TX_DIV   10U');
  if (!s.includes('#define VOFA_TX_DIV   10U')) throw new Error('VOFA_TX_DIV replacement failed');
  const insertAfter = '#define VOFA_TX_DIV   10U\r\n';
  const helper = `\r\nstatic float vofa_limit(float v, float lo, float hi)\r\n{\r\n    if (v < lo) {\r\n        return lo;\r\n    }\r\n    if (v > hi) {\r\n        return hi;\r\n    }\r\n    return v;\r\n}\r\n`;
  if (!s.includes('static float vofa_limit(')) {
    s = s.replace(insertAfter, insertAfter + helper);
  }
  const oldAssign = `\t\tseekfree_assistant_oscilloscope_data.data[0] = imu.yaw;     //0\r\n    seekfree_assistant_oscilloscope_data.data[1] = target_theta;\r\n    seekfree_assistant_oscilloscope_data.data[2] = position_output;     //0\r\n    seekfree_assistant_oscilloscope_data.data[3] = smartcar_imu.state_estimation.speed;\t//\r\n\t\tseekfree_assistant_oscilloscope_data.data[4] = smartcar_imu.left_motor_speed_cmps;\t\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[5] = smartcar_imu.right_motor_speed_cmps;\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[6] =\tspeed_setup;\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[7] =\tv_target_r;`;
  const newAssign = `\t\t/* Compact display scale: keep all VOFA channels near -10..10 for easier viewing. */\r\n\t\tseekfree_assistant_oscilloscope_data.data[0] = vofa_limit(imu.yaw / 30.0f, -6.0f, 6.0f);\r\n    seekfree_assistant_oscilloscope_data.data[1] = vofa_limit(target_theta / 30.0f, -6.0f, 6.0f);\r\n    seekfree_assistant_oscilloscope_data.data[2] = vofa_limit(position_output / 10.0f, -10.0f, 10.0f);\r\n    seekfree_assistant_oscilloscope_data.data[3] = vofa_limit(smartcar_imu.state_estimation.speed / 10.0f, -10.0f, 10.0f);\r\n\t\tseekfree_assistant_oscilloscope_data.data[4] = vofa_limit(smartcar_imu.left_motor_speed_cmps / 10.0f, -10.0f, 10.0f);\t\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[5] = vofa_limit(smartcar_imu.right_motor_speed_cmps / 10.0f, -10.0f, 10.0f);\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[6] =\tvofa_limit(speed_setup / 10.0f, -10.0f, 10.0f);\t\t\r\n\t\tseekfree_assistant_oscilloscope_data.data[7] =\tvofa_limit(v_target_r / 10.0f, -10.0f, 10.0f);`;
  if (!s.includes(oldAssign)) throw new Error('seekfree assignment block not found');
  s = s.replace(oldAssign, newAssign);
  return s;
});
