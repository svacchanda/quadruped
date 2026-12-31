// teensy/spine/spine.ino - gait engine skeleton (Phase 1: bench leg)
// 100 Hz loop: gait phase -> foot targets -> IK -> bus writes + shoulder PWM.

#include <Wire.h>
#include "../../hardware/config.h"

elapsedMillis gaitClock;

void setup() {
  // Bus UART: half duplex, STS3215 default 115200 8N1
  Serial1.begin(115200);
  pinMode(PIN_BUS_RX, INPUT);
  pinMode(PIN_BUS_TX, OUTPUT);
  Wire.begin();                       // spine is I2C master
  Wire.setClock(100000);
  for (uint8_t p = PIN_SHOULDER_FL; p <= PIN_SHOULDER_BR; p++) {
    pinMode(p, OUTPUT);
  }
  // Phase 1 bench test: home shoulders via microswitch, then sweep one STS3215
  benchLegTest();
}

void loop() {
  // Phase 4+: full gait scheduler lives here.
  // 1. phase[i] = gaitPhase(i, gaitClock)
  // 2. footTarget[i] = swing arc or stance velocity, quintic eased
  // 3. joints[i] = legIK(footTarget[i], config)
  // 4. stsWriteAll(joints, dt)  +  shoulderWriteAll(joints)
  // 5. readFootStates() from ganglia over I2C
  // 6. adapt gait on TRIP / loss of contact
}

// ---- STS3215 protocol skeleton ----
// Frame: [0xFF 0xFF id len cmd params... checksum]
// Key commands: CMD_SERVO_MOVE (1, write pos+speed), CMD_SERVO_POS_READ (28),
//               CMD_SERVO_LOAD (40), CMD_SERVO_TEMP (26), CMD_SERVO_VID (27).
void stsWritePos(uint8_t id, uint16_t pos100, uint16_t speed100) {
  // pos100/speed100 in 0.01 deg and 0.01 deg/s units
  // TODO: frame build + checksum + Serial1 write
}

void benchLegTest() {
  // 1. Power one leg from bench supply.
  // 2. Sweep elbow 2000..8000 (0.01 deg), verify read-back matches commanded.
  // 3. Verify FSR divider on the Nano prints sensible contact/no-contact values.
  // 4. Record idle values of all 4 FSRs in docs/test-data.
}
