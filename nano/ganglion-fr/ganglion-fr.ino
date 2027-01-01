// ============================================================
// ganglion-fr.ino — Arduino Nano, front-right leg (LEG_ID 1)
//
// Wires: A0 = FSR-402B (foot pad, pull-down scheme below)
//        D2 = microswitch to GND (roller lever, INPUT_PULLUP)
//        I2C slave on A4/A5 via BSS138 level shifter to the Teensy
//
// I2C map (see comm.h on the spine):
//   write 0x01 <flags>  : bit0 = swing expected (from spine)
//   read  -> <flags> <loadHi> <loadLo>
//           flags bit0 = contact (FSR above floor)
//                bit1 = endstop TRIPPED
//                bit2 = overload (contact lost under load)
//
// Local reflex: endstop hit while swing expected -> latched TRIP flag for
// 50 ms + instant retract request. The spine replants; we just report fast.
// Loop runs as fast as the Nano allows; I2C serves the latest state.
//
// Bench debug: with BENCH_DEBUG true, prints a state line twice a second
// on USB serial at 115200. Set false when the board goes on the robot
// (printing costs time we'd rather spend on the reflex loop).
// ============================================================
#include <Wire.h>

constexpr bool   BENCH_DEBUG = true;       // false for the real robot
constexpr uint8_t  I2C_BASE_ADDR = 0x10;   // + LEG_ID
constexpr uint8_t  LEG_ID = 1;            // fixed for this leg — do not edit

constexpr uint8_t  PIN_FSR = A0;
constexpr uint8_t  PIN_SW  = 2;

// --- tune on the bench: raw 10-bit readings -------------------
constexpr uint16_t FSR_FLOOR   = 60;   // below this = no contact
constexpr uint16_t FSR_STALL    = 900;  // absurd load = something is wrong
constexpr uint32_t TRIP_LATCH_MS = 50;

// --- state shared with I2C ISR --------------------------------
volatile uint8_t  v_flags = 0;          // bit0 contact, bit1 endstop, bit2 overload
volatile uint16_t v_load  = 0;
volatile bool     v_swingExpected = false;

bool     endstop;
bool     lastEndstop;
uint32_t tripUntil = 0;
bool     debSw;

void setup() {
  pinMode(PIN_SW, INPUT_PULLUP);
  if (BENCH_DEBUG) Serial.begin(115200);
  Wire.begin(I2C_BASE_ADDR + LEG_ID);
  Wire.onRequest(onRequest);
  Wire.onReceive(onReceive);
}

void loop() {
  // --- foot.cpp: read + debounce (500 Hz effective) ---
  static uint32_t t = 0;
  if (micros() - t < 2000) return;      // 500 Hz
  t = micros();

  debSw = (digitalRead(PIN_SW) == LOW); // LOW = pressed (to GND)
  static bool debPrev = false;
  endstop = debSw && debPrev;           // 4 ms coincidence = debounced
  debPrev = debSw;

  uint16_t load = analogRead(PIN_FSR);
  bool contact = load > FSR_FLOOR;

  // --- reflex.cpp: the one rule that matters ---
  // Endstop hit while the spine expected a swing = obstacle/overtravel.
  if (endstop && v_swingExpected) {
    tripUntil = millis() + TRIP_LATCH_MS;   // latch: spine reads it next tick
  }
  // Endstop hit while planted = foot ran into something solid under load.
  if (endstop && contact && !v_swingExpected) {
    tripUntil = millis() + TRIP_LATCH_MS;
  }

  bool overload = contact && !v_swingExpected && (load > FSR_STALL);

  // --- publish ---
  uint8_t f = 0;
  if (contact)  f |= 0x01;
  if (millis() < tripUntil) f |= 0x02;
  if (overload) f |= 0x04;
  noInterrupts();
  v_flags = f;
  v_load  = load;
  interrupts();

  // --- bench debug: one state line every 500 ms ---
  if (BENCH_DEBUG) {
    static uint32_t tDbg = 0;
    if (millis() - tDbg >= 500) {
      tDbg = millis();
      Serial.print(F("[leg ")); Serial.print(LEG_ID);
      Serial.print(F("] flags=0x")); Serial.print(f, HEX);
      Serial.print(F(" load="));       Serial.print(load);
      Serial.print(F(" endstop="));   Serial.print(endstop);
      Serial.print(F(" swing="));     Serial.println(v_swingExpected);
    }
  }
}

// --- I2C handlers ------------------------------------------------
void onRequest() {
  uint8_t pkt[3] = { v_flags, (uint8_t)(v_load >> 8), (uint8_t)(v_load & 0xFF) };
  Wire.write(pkt, 3);
}

void onReceive(int n) {
  while (Wire.available()) {
    uint8_t reg = Wire.read();
    if (reg == 0x01 && Wire.available()) {
      v_swingExpected = (Wire.read() & 0x01) != 0;
    }
  }
}
