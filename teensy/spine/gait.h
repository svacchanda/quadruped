// Crawl gait scheduler: one leg swings at a time, always 3 feet down.
// Phase layout per leg (phase in [0,1)):
//   [0, duty)   stance — foot moves backwards with the ground
//   [duty, 1)   swing  — half-ellipse lift, quintic ease in/out
#pragma once
#include "config.h"

struct GaitCommand {          // from the Jetson (or bench console)
  float speed;               // mm/s forward, negative = reverse
  float turn;                // -1..1 differential (left/right stride bias)
  bool  gaitOn;              // false = stand still
};

struct LegPhaseOut {          // per-leg offset added to the neutral foot position
  float dx, dz;              // body frame (dx: +forward)
};

void gaitInit(unsigned long ms);
void gaitUpdate(unsigned long ms, const GaitCommand& cmd);   // call at 100 Hz
LegPhaseOut gaitLeg(int leg);                                // offsets after update

// Convenience for the spine: is this leg swinging this cycle?
bool gaitSwinging(int leg);

// Reflex hooks: spine calls these on a ganglion TRIP report
void gaitSlowDown(float factor);   // 0.25 = quarter speed
void gaitReplant(int leg);        // forces the leg to replant at foot-neutral
