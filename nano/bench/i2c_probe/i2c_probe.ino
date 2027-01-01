// ============================================================
// i2c_probe.ino — bench rig, NOT for the robot.
//
// A second Nano pretending to be the Teensy spine: scans the I2C
// bus for ganglia (0x10..0x13), then polls any it finds once a
// second and prints the 3-byte report over USB serial.
//
// Wiring to the ganglion Nano (4 dupont wires, both on USB power):
//   A4 (SDA) <-> A4     A5 (SCL) <-> A5     GND <-> GND
//
// Open Serial Monitor at 115200 baud. You should see lines like:
//   found ganglion 0x10 (leg 0)
//   [0x10] flags=0x00 load=0x00   (flags bit0=contact bit1=TRIP bit2=overload)
//
// Poke the microswitch (D2->GND) or squeeze the FSR (A0) once the
// real sensors are wired, and watch the flags change live.
// ============================================================
#include <Wire.h>

constexpr uint8_t I2C_BASE_ADDR = 0x10;   // must match ganglion.ino
constexpr uint8_t N_LEGS = 4;

bool found[N_LEGS];

void setup() {
  Serial.begin(115200);
  Wire.begin();                            // master, no address
  Serial.println(F("i2c_probe: scanning for ganglia..."));
  for (uint8_t leg = 0; leg < N_LEGS; leg++) {
    Wire.beginTransmission(I2C_BASE_ADDR + leg);
    found[leg] = (Wire.endTransmission() == 0);
    if (found[leg]) {
      Serial.print(F("found ganglion 0x"));
      Serial.print(I2C_BASE_ADDR + leg, HEX);
      Serial.print(F(" (leg "));
      Serial.print(leg);
      Serial.println(F(")"));
    }
  }
  if (!found[0] && !found[1] && !found[2] && !found[3]) {
    Serial.println(F("no ganglia found: check A4/A5/GND wiring and that"));
    Serial.println(F("the other Nano has ganglion.ino uploaded."));
  }
}

void loop() {
  static uint32_t t = 0;
  if (millis() - t < 1000) return;         // poll at 1 Hz on the bench
  t = millis();

  for (uint8_t leg = 0; leg < N_LEGS; leg++) {
    if (!found[leg]) continue;
    uint8_t addr = I2C_BASE_ADDR + leg;

    // exercise the write path too: tell leg 0 a swing is expected
    if (leg == 0) {
      Wire.beginTransmission(addr);
      Wire.write(0x01);
      Wire.write(0x01);                    // swing expected = 1
      Wire.endTransmission();
    }

    if (Wire.requestFrom((int)addr, 3) == 3) {
      uint8_t flags    = Wire.read();
      uint8_t loadHi   = Wire.read();
      uint8_t loadLo   = Wire.read();
      Serial.print(F("[0x"));
      Serial.print(addr, HEX);
      Serial.print(F("] flags=0x"));
      Serial.print(flags, HEX);
      Serial.print(F(" load="));
      Serial.println((loadHi << 8) | loadLo);
    } else {
      Serial.print(F("[0x"));
      Serial.print(addr, HEX);
      Serial.println(F("] no response"));
    }
  }
}
