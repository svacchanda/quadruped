// ============================================================
// Quadruped spine — central configuration
// All lengths in mm, angles in degrees (float), ticks = STS3215 raw
// ============================================================
#pragma once

#include <Arduino.h>

// ---------- Geometry (measured from the frame, update after assembly) ----------
constexpr float FEMUR_MM   = 88.0f;   // shoulder axis -> elbow axis (goBILDA 1102, 12-hole)
constexpr float TIBIA_MM   = 128.0f;  // elbow axis -> wrist axis (goBILDA 1102, 17-hole)
constexpr float FOOT_STUB_MM = 40.0f; // wrist axis -> foot pad centre (TODO: measure real build)

// Neutral joint angles (degrees) — standing pose, verify against CAD/diagram
constexpr float NEUTRAL_SHOULDER_DEG =  60.0f;  // femur forward from straight-down
constexpr float NEUTRAL_ELBOW_DEG    = -120.0f; // tibia bend at elbow
constexpr float STAND_HEIGHT_MM      = 148.0f;  // ~145 mm at mid-stroke

// Per-leg mounting sign: legs are sagittal chains, mirrored left/right.
// LEG_IDs: 0=FL 1=FR 2=RL 3=RR (FL = front-left, viewed from above)
constexpr int NUM_LEGS = 4;

// ---------- Buses / pins (Teensy 4.0) ----------
constexpr int PIN_BUS_RX = 0;       // Serial1 RX <- STS3215 bus
constexpr int PIN_BUS_TX = 1;       // Serial1 TX -> STS3215 bus (1k series to RX for half-duplex)
constexpr long BUS_BAUD   = 115200; // Feetech STS3215 default
constexpr int  SHOULDER_PIN[NUM_LEGS] = { 2, 3, 4, 5 };  // HobbyFans PWM (arm later: 6-9)
constexpr int  PIN_SDA = 18, PIN_SCL = 19;              // I2C to the four Nanos

// I2C addresses of the leg ganglia
constexpr uint8_t NANO_ADDR[NUM_LEGS] = { 0x10, 0x11, 0x12, 0x13 }; // FL FR RL RR

// ---------- STS3215 servo IDs on the bus ----------
// elbows = joints driven by bus servos; wrist = second STS3215 per leg
constexpr uint8_t SERVO_ID[NUM_LEGS][2] = {
  { 1,  5 },  // FL: elbow, wrist
  { 2,  6 },  // FR
  { 3,  7 },  // RL
  { 4,  8 },  // RR
};
constexpr int BUS_SPEED_TICKS = 1500;   // default STS3215 move speed (0-3400)
constexpr int BUS_TIMEOUT_MS  = 3;      // read timeout

// ---------- Gait parameters (tune in gait.cpp runs, these are the knobs) ----------
constexpr float GAIT_CYCLE_S  = 2.0f;   // full crawl cycle
constexpr float GAIT_DUTY     = 0.75f;  // fraction of cycle each foot is down
constexpr float SWING_LIFT_MM = 25.0f;  // half-ellipse apex
constexpr float LEAN_MM      = 10.0f;   // body lean away from swing leg (x axis, simplified)
constexpr float MAX_STRIDE_MM = 40.0f;  // sanity limit per leg
constexpr float SPINE_HZ     = 100.0f;  // control loop

// ---------- Command limits ----------
constexpr float MAX_SPEED_MM_S = 60.0f;
constexpr float MAX_TURN       = 1.0f;  // normalised differential
