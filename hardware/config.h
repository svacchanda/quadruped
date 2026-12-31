// hardware/config.h - single source of truth for IDs, geometry, pins
// Edit HERE, never in the .ino files.

#ifndef CONFIG_H
#define CONFIG_H

// ---------- STS3215 servo IDs (set via controller board before mounting) ----------
// Legs: FL, FR, BL, BR. Joints: elbow, wrist.
#define ID_FL_ELBOW  1
#define ID_FL_WRIST  2
#define ID_FR_ELBOW  3
#define ID_FR_WRIST  4
#define ID_BL_ELBOW  5
#define ID_BL_WRIST  6
#define ID_BR_ELBOW  7
#define ID_BR_WRIST  8

// ---------- Leg geometry (mm, measure your actual build) ----------
#define FEMUR_MM     90.0f
#define TIBIA_MM    120.0f
#define STAND_H_MM  135.0f     // body height at mid-stroke
#define BODY_L_MM   240.0f
#define BODY_W_MM   160.0f

// Shoulder (HobbyFans) neutral PWM pulse widths (us) - calibrate mechanically,
// then record here. Microswitch is the zero reference at power-up homing.
#define SHOULDER_MIN_US  600
#define SHOULDER_MAX_US 2400

// Teensy pins
#define PIN_BUS_TX   1        // through 1k series to bus DATA
#define PIN_BUS_RX   0
#define PIN_I2C_SDA 18
#define PIN_I2C_SCL 19
#define PIN_SHOULDER_FL 2
#define PIN_SHOULDER_FR 3
#define PIN_SHOULDER_BL 4
#define PIN_SHOULDER_BR 5
// Phase 7 arm (HobbyFans PWM)
#define PIN_ARM_YAW     6
#define PIN_ARM_SHOULDER 7
#define PIN_ARM_ELBOW   8
#define PIN_ARM_GRIPPER 9

// Ganglion I2C addresses
#define I2C_ADDR_FL 0x08
#define I2C_ADDR_FR 0x09
#define I2C_ADDR_BL 0x10
#define I2C_ADDR_BR 0x11

// Gait tuning (start values - these are the evenings of fun)
#define GAIT_PERIOD_MS  2000
#define SWING_LIFT_MM    25
#define BODY_LEAN_MM     10

#endif
