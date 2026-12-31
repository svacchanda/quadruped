// 3-DOF planar leg IK. Angles measured from straight-down vertical,
// positive = forward swing. Convention (leg sagittal plane):
//   u1: femur from vertical
//   u2: tibia relative to femur (elbow)
//   u3: foot stub relative to tibia (wrist) — commanded so the stub stays VERTICAL
#pragma once
#include "config.h"

struct FootTarget {           // in shoulder-local frame: x forward (+), z down (+)
  float x, z;
  bool  valid;                // false = unreachable, spine clamps
};

struct JointAngles {          // degrees, to be mapped onto servo trims
  float shoulder, elbow, wrist;
};

// Solves IK for a foot at (x, z) from the shoulder axis.
// The foot stub is held vertical, so the wrist position is (x, z - FOOT_STUB_MM).
JointAngles legIK(const FootTarget& t, bool elbowUp = true);
