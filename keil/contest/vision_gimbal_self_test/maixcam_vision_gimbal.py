"""MaixCam color-blob tracker for Car-Vision-Gimbal-Self-Test.

Copy this file and the downloaded repository's
MaixPro通讯协议/v1.0.0/optimal_comm.py to the MaixCam application directory.
The downloaded GitHub directory is intentionally not modified.
"""
from maix import camera, display, image, app, pinmap, time
from optimal_comm import OptimalComm

IMAGE_W = 320
IMAGE_H = 240
UART_DEVICE = "/dev/ttyS0"
UART_BAUD = 115200
SEND_INTERVAL_MS = 50

# Conservative example LAB threshold for a saturated red target. Calibrate on
# the real object and lighting using the repository's GUI threshold picker.
TARGET_LAB = [20, 80, 20, 100, 10, 90]
MIN_PIXELS = 80
MIN_AREA = 120

TAG_NO_TARGET = 0x00
TAG_TARGET = 0x01
CMD_HEARTBEAT = 0x00
CMD_START = 0x01
CMD_STOP = 0x03


def largest_target(img):
    blobs = img.find_blobs([TARGET_LAB], pixels_threshold=MIN_PIXELS,
                           area_threshold=MIN_AREA, merge=True)
    if not blobs:
        return None
    best = max(blobs, key=lambda b: b.pixels())
    return (best.x(), best.y(), best.w(), best.h())


def main():
    pinmap.set_pin_function("A16", "UART0_TX")
    pinmap.set_pin_function("A17", "UART0_RX")
    comm = OptimalComm(UART_DEVICE, UART_BAUD)
    cam = camera.Camera(IMAGE_W, IMAGE_H)
    disp = display.Display()
    enabled = False
    last_send = time.ticks_ms()

    while not app.need_exit():
        img = cam.read()
        target = largest_target(img) if enabled else None
        if target is not None:
            x, y, w, h = target
            img.draw_rect(x, y, w, h, image.COLOR_RED, 2)
            img.draw_cross(x + w // 2, y + h // 2, image.COLOR_GREEN, 12, 2)
        disp.show(img)

        while True:
            payload = comm.poll()
            if payload is None:
                break
            if len(payload) == 0:
                continue
            if payload[0] == CMD_START:
                enabled = True
            elif payload[0] == CMD_STOP:
                enabled = False

        now = time.ticks_ms()
        if now - last_send >= SEND_INTERVAL_MS:
            last_send = now
            if target is None:
                comm.send_tagged_ints(TAG_NO_TARGET)
            else:
                comm.send_tagged_ints(TAG_TARGET, *target)


if __name__ == "__main__":
    main()
