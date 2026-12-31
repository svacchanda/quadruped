#include "comm.h"
#include <Wire.h>

namespace comm {

void begin() {
  Serial.begin(115200);          // USB to Jetson (and bench console)
  Wire.begin();                  // I2C master on 18/19
  Wire.setClock(400000);
}

void poll(GaitCommand& cmd) {
  static char line[32];
  static uint8_t idx = 0;

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[idx] = 0;
      if (idx > 0) {
        int v = 0;
        if (sscanf(line, "FWD %d", &v) == 1) {
          cmd.speed = (float)constrain(v, -100, 100) / 100.0f * MAX_SPEED_MM_S;
          cmd.gaitOn = true;
        } else if (sscanf(line, "TURN %d", &v) == 1) {
          cmd.turn = (float)constrain(v, -100, 100) / 100.0f;
          cmd.gaitOn = true;
        } else if (strncmp(line, "STOP", 4) == 0) {
          cmd.speed = 0; cmd.turn = 0; cmd.gaitOn = false;
        }
        idx = 0;
      }
    } else if (idx < sizeof(line) - 1) {
      line[idx++] = c;
    } else {
      idx = 0;   // overflow, drop the line
    }
  }
}

void sendTelemetry(const GaitCommand& cmd, uint8_t tripMask, uint8_t contactMask, int busErrors) {
  Serial.print(F("TEL "));
  Serial.print((int)(cmd.speed * 10));
  Serial.print(' ');
  Serial.print((int)(cmd.turn * 100));
  Serial.print(' ');
  Serial.print(tripMask, BIN);
  Serial.print(' ');
  Serial.print(contactMask, BIN);
  Serial.print(' ');
  Serial.println(busErrors);
}

FootState readFoot(int leg) {
  FootState f = { false, false, false, 0 };
  uint8_t buf[3];
  if (Wire.requestFrom(NANO_ADDR[leg], (uint8_t)3) == 3) {
    buf[0] = Wire.read(); buf[1] = Wire.read(); buf[2] = Wire.read();
    f.contact  = buf[0] & 0x01;
    f.endstop  = buf[0] & 0x02;
    f.overload = buf[0] & 0x04;
    f.load     = (uint16_t)(buf[1] << 8 | buf[2]);
  }
  return f;
}

void tellSwing(int leg, bool swinging) {
  Wire.beginTransmission(NANO_ADDR[leg]);
  Wire.write(0x01);
  Wire.write(swinging ? 0x01 : 0x00);
  Wire.endTransmission();
}

} // namespace comm
