#include "gait.h"

// Crawl sequencing: FL -> RR -> FR -> RL, each offset a quarter cycle.
// This is the classic stable crawl (diagonal pairs split by half a phase).
static const float PHASE_OFFSET[NUM_LEGS] = { 0.00f, 0.50f, 0.75f, 0.25f };
// leg order above is FL FR RL RR (config.h); offsets produce the FL,RR,FR,RL wave.

static float    g_cycle      = GAIT_CYCLE_S;
static float    g_duty       = GAIT_DUTY;
static float    g_speed      = 0;     // mm/s
static float    g_turn       = 0;     // -1..1
static float    g_speedScale = 1.0f;  // reflex slowdown
static unsigned long g_t0    = 0;
static LegPhaseOut g_out[NUM_LEGS];
static bool     g_swing[NUM_LEGS];
static bool     g_gaitOn     = false;

static float quintic(float t) {       // smoothstep, zero vel/accel at both ends
  return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

void gaitInit(unsigned long ms) { g_t0 = ms; }

void gaitUpdate(unsigned long ms, const GaitCommand& cmd) {
  g_gaitOn = cmd.gaitOn;
  g_speed  = constrain(cmd.speed, -MAX_SPEED_MM_S, MAX_SPEED_MM_S);
  g_turn   = constrain(cmd.turn, -MAX_TURN, MAX_TURN);

  float cycle = g_cycle / g_speedScale;
  float t = (ms - g_t0) / 1000.0f;

  // Effective stride from speed: distance the body moves during one stance.
  float stride = g_speed * cycle;
  stride = constrain(stride, -MAX_STRIDE_MM, MAX_STRIDE_MM);

  // Turn = differential stride (left legs vs right legs, front/rear mirrored)
  float turnStride = g_turn * MAX_STRIDE_MM * 0.5f;
  static const float SIDE[NUM_LEGS] = { +1, -1, +1, -1 };  // L,R,L,R

  for (int leg = 0; leg < NUM_LEGS; leg++) {
    float phase = fmodf(t / cycle + PHASE_OFFSET[leg], 1.0f);
    if (phase < 0) phase += 1.0f;
    float sStride = stride + turnStride * SIDE[leg];

    LegPhaseOut o = { 0, 0 };
    if (g_gaitOn && fabsf(sStride) > 0.5f) {
      if (phase < g_duty) {
        // STANCE: foot travels backward relative to body, linear in phase
        float p = phase / g_duty;                 // 0..1 through stance
        o.dx =  sStride * (0.5f - p);
        o.dz =  0;
        g_swing[leg] = false;
      } else {
        // SWING: quintic forward swing + half-ellipse lift
        float p = (phase - g_duty) / (1.0f - g_duty);   // 0..1 through swing
        o.dx = sStride * (-0.5f + quintic(p));
        o.dz = -SWING_LIFT_MM * sinf(p * PI);          // up is -z
        g_swing[leg] = true;
      }
    } else {
      // Standing: feet at neutral
      g_swing[leg] = false;
    }
    g_out[leg] = o;
  }
}

LegPhaseOut gaitLeg(int leg) { return g_out[leg]; }
bool gaitSwinging(int leg)   { return g_swing[leg]; }

void gaitSlowDown(float factor) {
  g_speedScale = constrain(factor, 0.1f, 1.0f);
}

void gaitReplant(int leg) {
  // v1: reset the global clock so the named leg starts a fresh stance.
  // Cheap and stable; a per-leg phase offset would be the refined version.
  g_t0 = millis();
}
