// ============================================================
// spine.ino — Teensy 4.0 main loop, 100 Hz
//
// Loop shape (per build-plan §4):
//   1. poll Jetson commands
//   2. gaitUpdate -> per-leg foot targets (body frame)
//   3. IK per leg -> joint angles -> shoulder PWM + STS3215 bus writes
//   4. read ganglion foot states over I2C (100 Hz)
//   5. reflexes: trip -> slow gait + replant; overload -> stop
//   6. telemetry to Jetson at 5 Hz
//
// Bench bring-up order (servo day, 8 Jan):
//   A. BUS_TEST: uncomment the bus scan below, verify all 8 IDs answer.
//   B. Calibrate trims: fix each leg's shoulder/elbow/wrist zero so that
//      neutral = femur 60 deg, elbow -120, stub vertical. Write trims here.
//   C. Stand: comment gait, run pose only. Check height ~145 mm, no strain.
//   D. Then enable the crawl.
// ============================================================
#include <Servo.h>
#include "config.h"
#include "ik.h"
#include "gait.h"
#include "sts3215.h"
#include "comm.h"

// ---- Per-leg servo trims: difference between "servo zero" and the
//      ideal neutral pose. Calibrate with the ruler on the bench.
//      Order: leg, {shouldlerTrimDeg, elbowTrimDeg, wristTrimDeg}
static const float TRIM[NUM_LEGS][3] = {
  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
};
// Shoulder neutral in microseconds (1500 = centre); 20 kg-class PWM servo:
static const int SHOULDER_US[NUM_LEGS] = { 1500, 1500, 1500, 1500 };

// Neutral foot position in shoulder-local frame (from IK of the neutral pose).
// Computed once at boot from config, so geometry changes flow through.
static FootTarget g_neutral[NUM_LEGS];

Servo shoulder[NUM_LEGS];
static GaitCommand g_cmd = { 0, 0, false };
static comm::FootState g_foot[NUM_LEGS];
static int g_busErrors = 0;

static unsigned long g_lastCycle = 0;
static unsigned long g_lastTel   = 0;

FootTarget neutralFoot() {
  // FK of the neutral pose: femur 60, elbow -120, stub vertical
  float u1 = NEUTRAL_SHOULDER_DEG * DEG_TO_RAD;
  float u2 = NEUTRAL_ELBOW_DEG * DEG_TO_RAD;
  FootTarget t;
  t.x = FEMUR_MM * sinf(u1) + TIBIA_MM * sinf(u1 + u2);   // stub adds 0 (vertical)
  t.z = FEMUR_MM * cosf(u1) + TIBIA_MM * cosf(u1 + u2) + FOOT_STUB_MM;
  t.valid = true;
  return t;
}

void setup() {
  comm::begin();
  sts::begin();
  for (int leg = 0; leg < NUM_LEGS; leg++) {
    shoulder[leg].attach(SHOULDER_PIN[leg]);
    g_neutral[leg] = neutralFoot();
  }
  gaitInit(millis());

  // ---- A. BUS_TEST: uncomment to scan the bus on servo day ----
  // for (uint8_t id = 1; id <= 8; id++) {
  //   Serial.printf("STS %d: %s\n", id, sts::ping(id) ? "OK" : "no answer");
  // }
}

void loop() {
  unsigned long now = millis();
  if (now - g_lastCycle < (unsigned long)(1000.0f / SPINE_HZ)) return;
  g_lastCycle = now;

  // 1. commands
  comm::poll(g_cmd);

  // 2. gait
  gaitUpdate(now, g_cmd);

  // 3. IK + actuation
  static uint8_t ids[NUM_LEGS * 2];
  static int    pos[NUM_LEGS * 2];
  int n = 0;
  for (int leg = 0; leg < NUM_LEGS; leg++) {
    LegPhaseOut off = gaitLeg(leg);
    FootTarget t = { g_neutral[leg].x + off.dx, g_neutral[leg].z + off.dz, true };
    JointAngles j = legIK(t);

    // shoulder: angle from vertical -> microseconds ( HobbyFans, ~11 us/deg )
    float sDeg = j.shoulder + TRIM[leg][0];
    shoulder[leg].writeMicroseconds(SHOULDER_US[leg] + (int)(sDeg * 11.0f));

    // elbow + wrist on the bus
    ids[n] = SERVO_ID[leg][0];
    pos[n] = sts::degToTicks(j.elbow + TRIM[leg][1]);
    n++;
    ids[n] = SERVO_ID[leg][1];
    pos[n] = sts::degToTicks(j.wrist + TRIM[leg][2]);
    n++;

    comm::tellSwing(leg, gaitSwinging(leg));   // tell the ganglion what to expect
  }
  sts::syncWritePos(ids, pos, n);              // one frame, all 8 servos

  // 4. ganglion feedback
  uint8_t tripMask = 0, contactMask = 0;
  for (int leg = 0; leg < NUM_LEGS; leg++) {
    g_foot[leg] = comm::readFoot(leg);
    if (g_foot[leg].contact) contactMask |= (1 << leg);
    if (g_foot[leg].endstop) tripMask |= (1 << leg);
  }

  // 5. reflexes (build-plan §4: trip -> slow + replant; overload -> stop)
  static uint32_t lastTripMs = 0;
  if (tripMask) {
    if (now - lastTripMs > 500) {              // debounce reflex actions
      gaitSlowDown(0.25f);                    // quarter speed
      for (int leg = 0; leg < NUM_LEGS; leg++)
        if (tripMask & (1 << leg)) gaitReplant(leg);
      lastTripMs = now;
    }
  } else if (now - lastTripMs > 2000) {
    gaitSlowDown(1.0f);                       // recover after 2 s clean
  }
  for (int leg = 0; leg < NUM_LEGS; leg++) {
    if (g_foot[leg].overload) { g_cmd.speed = 0; g_cmd.turn = 0; }
  }

  // 6. telemetry at 5 Hz
  if (now - g_lastTel >= 200) {
    g_lastTel = now;
    comm::sendTelemetry(g_cmd, tripMask, contactMask, g_busErrors);
  }
}
