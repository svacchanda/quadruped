#include "ik.h"

constexpr float RAD2DEG = 57.29577951f;

JointAngles legIK(const FootTarget& t, bool elbowUp) {
  JointAngles j = { 0, 0, 0 };

  // Wrist sits FOOT_STUB_MM above the foot (stub held vertical).
  float wx = t.x;
  float wz = t.z - FOOT_STUB_MM;

  float a = FEMUR_MM, b = TIBIA_MM;
  float r2 = wx * wx + wz * wz;
  float r  = sqrtf(r2);

  // Reachability check with margin
  if (r > (a + b) * 0.99f || r < fabsf(a - b) * 1.01f || t.z <= 0) {
    j.shoulder = NEUTRAL_SHOULDER_DEG;   // fall back to neutral, spine flags it
    j.elbow    = NEUTRAL_ELBOW_DEG;
    j.wrist    = -(j.shoulder + j.elbow);
    return j;
  }

  // Standard 2-link solution for the wrist point
  float cosU2 = (r2 - a * a - b * b) / (2.0f * a * b);
  cosU2 = constrain(cosU2, -1.0f, 1.0f);
  float u2 = acosf(cosU2);               // 0..pi
  if (!elbowUp) u2 = -u2;                // elbow bend direction

  // u1 measured from straight-down vertical, positive forward
  float gamma = atan2f(wx, wz);          // direction of wrist from shoulder, from vertical
  float beta  = atan2f(b * sinf(u2), a + b * cosf(u2));
  float u1 = gamma - beta;

  // Wrist keeps the stub vertical: sum of all three must be zero
  float u3 = -(u1 + u2);

  j.shoulder = u1 * RAD2DEG;
  j.elbow    = u2 * RAD2DEG;
  j.wrist    = u3 * RAD2DEG;
  return j;
}
