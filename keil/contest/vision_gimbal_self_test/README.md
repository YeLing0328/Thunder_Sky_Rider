# Vision Gimbal Self Test

Independent target combining the downloaded MaixCam protocol, WHEELTEC gimbal servos and the 2WD chassis.

- MaixCam UART: A16 TX -> MSPM0 PB16 RX; A17 RX <- MSPM0 PB15 TX; 115200 8N1.
- Protocol: `AA + lenLE + payload + additive checksum + 55`.
- Target payload: `01 + int16 x,y,w,h`; no-target payload: `00`.
- Pan continuous-servo PWM: PB14 / TIMA0_CCP0.
- Tilt positional-servo PWM: PA7 / TIMA0_CCP1.
- K4: non-blocking 3 second countdown and START command. K3: immediate stop.
- Target timeout: pan neutral and chassis stop. The tilt axis holds its last safe position.

The downloaded GitHub files are read-only references and are not modified by this target.
