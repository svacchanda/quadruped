"""nav.py — minimal vision-to-gait bridge (build-plan §4, v1).

Reads the CSI camera, decides one of FWD / TURN / STOP, sends it to the
Teensy over USB serial at 5 Hz. Command set (see comm.cpp on the spine):

    FWD <0-100>     forward speed as % of max (60 mm/s)
    TURN <-100..100> differential turn
    STOP            stand still (servos stay in stand pose)

v1 policy — deliberately dumb, per the plan: "vision stays off the control
loop". A motion/blocking heuristic stops the robot when something big
fills the lower centre of the frame. The mobileNet-SSD detector is a stub:
drop weights in models/ and swap detect() when ready.

Run:  python3 nav.py --port /dev/ttyACM0
"""

import argparse
import time

import cv2
import numpy as np

from camera import open_camera, grab

# --- tuning ------------------------------------------------------------
DANGER_ZONE = (0.30, 0.70, 0.55, 1.00)   # x1, x2, y1, y2 in normalised coords
BLOCK_FRACTION = 0.18                    # how much of the danger zone must move
SPEED_DEFAULT = 40                       # % of max when clear
SEND_HZ = 5.0


def danger_mask(frame):
    """Lower-centre crop where an obstacle would be about to be hit."""
    h, w = frame.shape[:2]
    x1, x2, y1, y2 = (int(DANGER_ZONE[0] * w), int(DANGER_ZONE[1] * w),
                      int(DANGER_ZONE[2] * h), int(DANGER_ZONE[3] * h))
    return frame[y1:y2, x1:x2]


def decide(frame, prev_danger):
    """Returns (command_string, new_danger_ref)."""
    danger = cv2.cvtColor(danger_mask(frame), cv2.COLOR_BGR2GRAY)
    danger = cv2.GaussianBlur(danger, (21, 21), 0)
    if prev_danger is None:
        return f"FWD {SPEED_DEFAULT}", danger

    diff = cv2.absdiff(danger, prev_danger)
    moving = float(np.count_nonzero(diff > 25)) / diff.size
    if moving > BLOCK_FRACTION:
        return "STOP", danger
    return f"FWD {SPEED_DEFAULT}", danger


def detect(frame):
    """Stub for mobileNet-SSD (~10 fps on the Nano). Implement when weights
    land in models/. Until then the motion heuristic above decides."""
    return []  # list of (label, confidence, box) once real


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="/dev/ttyACM0", help="Teensy USB serial")
    ap.add_argument("--no-serial", action="store_true", help="bench: print commands only")
    args = ap.parse_args()

    cap = open_camera()
    ser = None
    if not args.no_serial:
        import serial  # pip3 install pyserial
        ser = serial.Serial(args.port, 115200, timeout=1)

    prev = None
    last = 0.0
    print("nav: running. Ctrl-C to stop.")
    try:
        while True:
            frame = grab(cap)
            if frame is None:
                time.sleep(0.05)
                continue
            now = time.time()
            if now - last < 1.0 / SEND_HZ:
                continue
            last = now
            cmd, prev = decide(frame, prev)
            if ser:
                ser.write((cmd + "\n").encode())
            print(f"nav: {cmd}")
    except KeyboardInterrupt:
        if ser:
            ser.write(b"STOP\n")
    finally:
        cap.release()


if __name__ == "__main__":
    main()
