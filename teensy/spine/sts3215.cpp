#include "sts3215.h"

namespace sts {

constexpr uint8_t INST_WRITE = 0x03;
constexpr uint8_t INST_READ  = 0x02;
constexpr uint8_t INST_PING  = 0x01;
constexpr uint8_t INST_SYNC  = 0x83;

constexpr uint8_t REG_GOAL_POS = 0x2A;
constexpr uint8_t REG_GOAL_SPD = 0x2E;

static uint8_t checksum(const uint8_t* buf, int from, int to) {
  uint32_t s = 0;
  for (int i = from; i <= to; i++) s += buf[i];
  return (uint8_t)(~s & 0xFF);
}

static void sendFrame(uint8_t id, uint8_t inst, const uint8_t* params, int n) {
  uint8_t len = n + 2;
  Serial1.write(0xFF); Serial1.write(0xFF);
  Serial1.write(id); Serial1.write(len); Serial1.write(inst);
  for (int i = 0; i < n; i++) Serial1.write(params[i]);
  uint32_t s = id + len + inst;
  for (int i = 0; i < n; i++) s += params[i];
  Serial1.write((uint8_t)(~s & 0xFF));
}

void begin() {
  Serial1.begin(BUS_BAUD);
  // Half-duplex trick: TX is wired to the bus; RX listens through a 1k series
  // resistor from the same line (see wiring-pinmap). No direction pin needed.
}

void writePos(uint8_t id, int posTicks, int speedTicks) {
  posTicks = constrain(posTicks, 0, 4095);
  // WRITE params: start address, then data: pos lo/hi, speed lo/hi
  uint8_t frame[5] = { REG_GOAL_POS, (uint8_t)(posTicks & 0xFF),
                       (uint8_t)(posTicks >> 8), (uint8_t)(speedTicks & 0xFF),
                       (uint8_t)(speedTicks >> 8) };
  sendFrame(id, INST_WRITE, frame, 5);
}

void syncWritePos(const uint8_t ids[], const int posTicks[], int n, int speedTicks) {
  // SYNC_WRITE: params = startAddr, dataLenPerServo, then (id, data...)*
  const int DL = 4; // pos lo, pos hi, speed lo, speed hi
  uint8_t buf[3 + n * (1 + DL)];
  int idx = 0;
  buf[idx++] = REG_GOAL_POS;
  buf[idx++] = DL;
  for (int i = 0; i < n; i++) {
    buf[idx++] = ids[i];
    buf[idx++] = (uint8_t)(posTicks[i] & 0xFF);
    buf[idx++] = (uint8_t)(posTicks[i] >> 8);
    buf[idx++] = (uint8_t)(speedTicks & 0xFF);
    buf[idx++] = (uint8_t)(speedTicks >> 8);
  }
  sendFrame(0xFE, INST_SYNC, buf, idx);
}

static int readResponse(uint8_t* buf, int maxLen) {
  // Returns bytes read (may be 0 on timeout). Expects FF FF ID LEN INST ...
  Serial1.setTimeout(BUS_TIMEOUT_MS);
  int i = 0;
  unsigned long t0 = millis();
  while (i < maxLen && (millis() - t0) < (unsigned long)BUS_TIMEOUT_MS) {
    if (Serial1.available()) buf[i++] = Serial1.read();
  }
  return i;
}

bool readPos(uint8_t id, int& posTicks) {
  // Read request: start address 0x38, length 2
  uint8_t frame[2] = { 0x38, 0x02 };
  sendFrame(id, INST_READ, frame, 2);
  uint8_t buf[16];
  int n = readResponse(buf, sizeof(buf));
  // Expected: FF FF ID LEN INST DATA... CKSUM   (LEN counts INST+data+cksum)
  if (n < 8 || buf[0] != 0xFF || buf[1] != 0xFF || buf[2] != id || buf[3] < 4) return false;
  // checksum over ID..last data byte
  uint32_t s = 0;
  for (int i = 2; i < 4 + buf[3] - 1 && i < n; i++) s += buf[i];
  if ((uint8_t)(~s & 0xFF) != buf[4 + buf[3] - 1]) return false;
  posTicks = buf[5] | (buf[6] << 8);
  return true;
}

int readTemp(uint8_t id) {
  uint8_t frame[2] = { 0x3C, 0x01 };
  sendFrame(id, INST_READ, frame, 2);
  uint8_t buf[16];
  int n = readResponse(buf, sizeof(buf));
  if (n < 8 || buf[0] != 0xFF || buf[1] != 0xFF || buf[2] != id) return -1;
  return buf[5];
}

bool ping(uint8_t id) {
  sendFrame(id, INST_PING, nullptr, 0);
  uint8_t buf[8];
  return readResponse(buf, sizeof(buf)) >= 6;
}

} // namespace sts
