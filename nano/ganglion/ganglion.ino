// nano/ganglion/ganglion.ino - per-leg reflex firmware (identical sketch, LEG_ID differs)
// 500 Hz: read foot sensors, debounce, run reflexes, serve I2C state to the spine.

#include <Wire.h>
#include <stdint.h>

#define LEG_ID 1   // 0=FL 1=FR 2=BL 3=BR  (set per Nano before flashing)

#define PIN_FSR     A0
#define PIN_ENDSTOP 2       // roller-lever microswitch, COM to pin, to GND
#define I2C_ADDR   (0x08 + LEG_ID)

#define DEBOUNCE_MS     2
#define CONTACT_FSR_ADC  200   // calibrate: record raw values with/without load first
#define STALL_FSR_ADC   700   // overload threshold, tune after weighing the robot

// State packet the spine reads over I2C (5 bytes):
struct __attribute__((packed)) FootState {
  uint8_t  endstop;   // 1 = pressed (end of travel / trip)
  uint8_t  contact;   // 1 = foot bearing load
  uint16_t fsr;       // raw ADC
  uint8_t  flags;     // bit0: overload, bit1: event since last read
};

FootState state = {0};

void setup() {
  pinMode(PIN_ENDSTOP, INPUT_PULLUP);
  Wire.begin(I2C_ADDR);
  Wire.onRequest(onI2CRequest);
}

void loop() {
  uint16_t fsr = analogRead(PIN_FSR);
  bool es = (digitalRead(PIN_ENDSTOP) == LOW);
  // debounce endstop
  static uint32_t tLast = 0; static bool lastEs = false; static bool stable = false;
  if (es != lastEs) { tLast = millis(); lastEs = es; }
  if (millis() - tLast > DEBOUNCE_MS) stable = es;

  state.fsr = fsr;
  state.endstop = stable;
  state.contact = (fsr > CONTACT_FSR_ADC);
  if (fsr > STALL_FSR_ADC) state.flags |= 0x01;
  if (stable) state.flags |= 0x02;   // spine clears after reading

  delay(2);   // ~500 Hz
}

void onI2CRequest() {
  Wire.write((uint8_t*)&state, sizeof(state));
  state.flags &= (uint8_t)~0x02;  // clear event bit after the spine has read it
}
