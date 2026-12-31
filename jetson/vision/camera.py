"""camera.py — Freenove IMX219 (CSI) capture on the Jetson Nano 2GB.

Jetpack 4.x: IMX219 sensors are handled by the Argus daemon, so the
pipeline is nvarguscamerasrc, not v4l2. 640x480@30 keeps the 2GB board
comfortable; 1280x720 works when nothing else is running.

Usage:
    from camera import open_camera
    cap = open_camera()              # or open_camera(1280, 720, 30)
    ok, frame = cap.read()
"""

import cv2


def open_camera(width=640, height=480, fps=30, flip=False):
    """Returns an opened cv2.VideoCapture on the CSI camera."""
    pipeline = (
        "nvarguscamerasrc ! "
        f"video/x-raw(memory:NVMM), width={width}, height={height}, "
        f"framerate={fps}/1 ! "
        "nvvidconv flip-method=%d ! "
        "video/x-raw, format=BGRx ! "
        "videoconvert ! "
        "video/x-raw, format=BGR ! appsink drop=true"
    ) % (2 if flip else 0)  # flip-method 0 = none, 2 = 180 deg
    cap = cv2.VideoCapture(pipeline, cv2.CAP_GSTREAMER)
    if not cap.isOpened():
        raise RuntimeError(
            "CSI camera did not open. Check: ribbon on the 15-pin connector, "
            "'nvargus-daemon' running, sensor is IMX219."
        )
    return cap


def grab(cap):
    """Blocking read; returns None if the stream died."""
    ok, frame = cap.read()
    return frame if ok else None
