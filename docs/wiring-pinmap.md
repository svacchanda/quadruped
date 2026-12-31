# Wiring pin map

## Buses at a glance

| Bus | Master | Devices | Wires |
|---|---|---|---|
| STS3215 TTL half-duplex | Teensy 4.0 | 8 bus servos | 3 (V+, GND, DATA) |
| I2C (5 V) | Teensy 4.0 (via level shifter) | 4 Nanos @ 0x08-0x11 | SDA, SCL, GND |
| PWM (shoulders) | Teensy 4.0 | 4 HobbyFans | signal only, power from UBEC rail |
| PWM (arm, phase 7) | Teensy 4.0 | 4 HobbyFans | pins 6-9, same 7.4 V rail |
| USB serial | Jetson Nano | Teensy 4.0 | commands 5 Hz: FWD/TURN/STOP/POSE |

## STS3215 bus (elbow + wrist)

- Servo power: **3S LiPo direct**, fused 15 A at the XT60, 16 AWG feed, star ground at the battery.
- Data: single half-duplex line to **Teensy pin 1 (TX) through 1 kOhm series**, **pin 0 (RX)** connected on the servo side of that resistor. TX drives the bus through the resistor, RX listens all the time.
- 120 Ohm across DATA-GND at the far end of the daisy chain.
- Servo IDs (set with the kit's controller board BEFORE mounting): see `hardware/config.h`.

## I2C ganglia

- Teensy **18 SDA / 19 SCL** -> **BSS138 (or similar) bidirectional level shifter** -> 4x Nano **A4/A5**. Teensy 4.0 pins are NOT 5 V tolerant, the shifter is not optional.
- Pull-ups: 4.7 kOhm to 5 V on the Nano side only; 4.7 kOhm to 3.3 V on the Teensy side.
- Addresses: 0x08 (FL), 0x09 (FR), 0x10 (BL), 0x11 (BR).
- I2C clock: 100 kHz first, raise to 400 kHz only after verifying zero errors.

## Shoulder PWM (HobbyFans)

- Signals from Teensy pins **2, 3, 4, 5** (FL, FR, BL, BR). 3.3 V PWM is within hobby servo signal spec.
- Power: **7.4 V 5 A UBEC rail from the 3S LiPo**, never the 12 V rail, never the logic 5 V.
- Phase 7 arm servos: Teensy pins **6 (base yaw), 7 (arm shoulder), 8 (elbow), 9 (gripper)**, same 7.4 V rail (upsize UBEC to 7-8 A when the arm is added).

## Leg ganglion (identical on each Nano)

| Nano pin | Connects to | Notes |
|---|---|---|
| A0 | FSR-402B + 10 kOhm divider to GND | sensor between 5 V and A0, resistor A0 to GND |
| A1 | spare (second FSR or arm joint switch, phase 7) | |
| D2 | microswitch COM | roller-lever endstop, NC wiring preferred (break = detect) |
| D3 | microswitch NO | only if using SPDT both ways |
| A4/A5 | I2C to Teensy (via shifter) | |
| 5V/GND | 5 V UBEC rail + common ground | do not power from USB during gait tests |

## Power rails summary

| Rail | Source | Feeds |
|---|---|---|
| 11.1 V (3S) | LiPo direct, fused | STS3215 bus servos |
| 7.4 V 5 A | UBEC from 3S | 4 HobbyFans shoulders (+ arm in phase 7) |
| 5 V 5 A | UBEC from 3S | Teensy, Nanos, Jetson barrel jack |
| - | star ground at battery negative | ALL grounds meet only there |
