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
- Power: **2S LiPo rail direct (7.4 V nominal, 8.4 V full)** — the HobbyFans are rated 6.0-7.4 V and run straight off the 2S pack. Never the 12 V rail, never the logic 5 V.
- Phase 7 arm servos: Teensy pins **6 (base yaw), 7 (arm shoulder), 8 (elbow), 9 (gripper)**, same 2S rail (add a second 2S pack or upsize to a bigger 2S when the arm is added).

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
| 11.1 V (3S) | 3S LiPo direct, fused 15 A at XT60 | STS3215 bus servos |
| 7.4 V (2S) | 2S LiPo 5000 mAh direct, fused 10 A at XT60 | 4 HobbyFans shoulders (+ arm in phase 7) |
| 5 V 5 A | UBEC from 3S | Teensy, Nanos, Jetson barrel jack |
| 5 V (bench) | HW-316 buck with display | bench backup for the 5 V rail |
| - | star ground: 3S negative AND 2S negative joined at ONE point | ALL grounds meet only there |

## Charging without removing the batteries

Both packs live on the underside of the top deck on velcro straps. To charge in place:

- Panel-mount an **XT60 female** on the rear cross member for EACH pack (3S servo rail, 2S shoulder rail). Each battery's own XT60 plugs into it; the other side of the panel connector feeds that rail's fuse and distribution.
- Extend each pack's **balance lead with a JST-XH extension** (2S: 3-pin, 3S: 4-pin) to the same panel.
- Charging = open the hatch, unplug the panel XT60 (this isolates the pack from the robot), plug the charger's main + balance into the panel connectors. The pack never leaves the robot.
- **Never charge a pack while it is still connected to the robot rails.** The isolation via the panel XT60 is the safety mechanism; charging through powered distribution wiring risks feeding servo rails charger voltage.
- Add a **voltage alarm / low-voltage buzzer on each balance lead** (2S and 3S, ~€3 each): it plugs into the panel balance connector in flight, beeps at 3.4 V/cell, doubles as a fuel gauge you can hear.
