// comm.cpp — Jetson link (USB serial) + I2C to the four leg ganglia
#pragma once
#include "config.h"

namespace comm {

// --- Jetson (USB serial, 115200). Protocol in: FWD <0-100>, TURN <-100..100>, STOP, TEL?
// Protocol out (5 Hz telemetry): TEL <speed> <turn> <trip> <contact> <busErr>
void begin();
void poll(GaitCommand& cmd);              // call often; parses one line max
void sendTelemetry(const GaitCommand& cmd, uint8_t tripMask, uint8_t contactMask, int busErrors);

// --- Ganglia (I2C master). Register map (2 bytes):
//   write [0x01, flags]   flags bit0 = swing expected this cycle
//   read  [flags, loadHi, loadLo]
//   response flags: bit0 = foot contact (FSR), bit1 = endstop tripped, bit2 = overload
struct FootState {
  bool contact;
  bool endstop;
  bool overload;
  uint16_t load;      // raw 10-bit FSR reading
};
FootState readFoot(int leg);               // ~100 Hz each
void tellSwing(int leg, bool swinging);

} // namespace comm
