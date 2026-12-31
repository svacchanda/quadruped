// Feetech STS3215 TTL bus protocol (SMS/STS frame format).
// Frame: FF FF ID LEN INST PARAMS... CKSUM   (checksum = ~sum(ID..last param))
// Memory map used here (verify against the Feetech STS manual on servo day):
//   0x2A goal position (int16 ticks, 0..4095 = 0..360 deg, 2048 = centre)
//   0x2E goal speed    (int16)
//   0x38 present position (int16)
//   0x3C present temperature
//   0x3E moving flag
#pragma once
#include "config.h"

namespace sts {

void   begin();
void   writePos(uint8_t id, int posTicks, int speedTicks = BUS_SPEED_TICKS);
void   syncWritePos(const uint8_t ids[], const int posTicks[], int n, int speedTicks = BUS_SPEED_TICKS);
bool   readPos(uint8_t id, int& posTicks);          // returns false on timeout
int    readTemp(uint8_t id);                        // -1 on timeout
bool   ping(uint8_t id);

// angle <-> ticks helpers
inline int  degToTicks(float deg) { return 2048 + (int)lroundf(deg * 4095.0f / 360.0f); }
inline float ticksToDeg(int t)   { return (float)(t - 2048) * 360.0f / 4095.0f; }

} // namespace sts
