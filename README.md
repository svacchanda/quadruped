# Quadruped Robot

12-DOF aluminium quadruped: smooth crawl gait, distributed reflexes, Jetson vision.

**Architecture:** 4x HobbyFans 25 kg PWM servos (shoulders) + 8x Feetech STS3215 12 V bus servos (elbow/wrist) - Teensy 4.0 gait spine (100 Hz IK) - Arduino Nano per leg for foot reflexes (roller-lever microswitch + FSR-402B foot pad) - Jetson Nano + Pi Cam v2 for vision - 3S LiPo power.

## Status

- [x] Design + BOM (Dec 2026)
- [x] Parts ordered (arriving 8 Jan 2027)
- [ ] Phase 1: bench leg
- [ ] Phase 2: chassis + 4 legs
- [ ] Phase 3: stand + body shift
- [ ] Phase 4: crawl gait tuning
- [ ] Phase 5: reflexes
- [ ] Phase 6: vision head
- [ ] Phase 7: robot arm - 4-DOF HobbyFans PWM arm (yaw, shoulder, elbow, gripper), Teensy pins 6-9, 7.4 V rail, microswitch homing, camera on the arm for look-around
- [ ] Phase 8: voice - USB soundcard + speaker + USB mic on the Jetson (not Pi GPIO audio HATs); LeRobot teleoperation becomes possible after this

## Repo layout

```
quadruped/
+--- README.md           # this file, the build log
+--- docs/               # build plan, wiring pin map, BOM
+--- teensy/spine/       # gait engine + STS3215 bus + I2C to ganglia
+--- nano/ganglion/      # per-leg firmware (flash same sketch, set LEG_ID)
+--- jetson/vision/      # camera + navigation commands
+--- hardware/           # config (servo IDs, link lengths), drill templates, test data
```

(The tree above uses ASCII: +--- and | instead of box-drawing characters.)

## Photos and videos

Full-resolution media lives in Nextcloud: `Home/Projects/Robot Apps/Quadruped/photos/`
Commit only small (<500 KB) compressed images here, one folder per phase:
`docs/photos/phase1-bench-leg/`, etc.

## Hardware config

All servo IDs, leg geometry and pin assignments live in `hardware/config.h`.
Edit there, never hard-code values in firmware.
