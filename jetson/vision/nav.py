#!/usr/bin/env python3
"""jetson/vision/nav.py - Phase 6 skeleton.

Camera -> detect obstacle/line -> one-line command to the Teensy over USB serial.
Keep vision OUT of the control loop: 5 Hz commands max.
Phase 7 note: once the arm is built, camera moves onto the arm - same pipeline.
"""
import serial, time

PORT = "/dev/ttyACM0"      # Teensy
BAUD = 115200

def send(ser, cmd):
    ser.write((cmd + "\n").encode())

def main():
    ser = serial.Serial(PORT, BAUD, timeout=1)
    # Phase 6a: OpenCV capture via GStreamer on the Nano's CSI port (Pi Cam v2):
    #   "nvarguscamerasrc ! video/x-raw(memory:NVMM),width=640,height=480,framerate=15/1 \
    #    ! nvvidconv ! video/x-raw ! videoconvert ! appsink"
    # Phase 6b: mobileNet-SSD person/obstacle detect -> STOP if centroid large,
    #           else FWD n. Phase 6c: line following with edge masks.
    while True:
        time.sleep(0.2)

if __name__ == "__main__":
    main()
