# Quadruped Build Plan

**Goal:** a 12-DOF aluminium quadruped with a smooth crawl gait, distributed "nervous system" reflexes (Arduino Nano per leg), and Jetson Nano vision, on a €200–350 spend, using what you already own.

---

## 1. Design decisions (and why)

### Servos — hybrid strategy
Your **HobbyFans 25 kg digital servos are the right tool for the shoulder (hip pitch) joints**. Those four joints carry the most load (whole-leg lift + body weight), move the least per stride, and don't need feedback to do their job. Your instinct that hobby PWM servos are poor for robotics is right *in general*, but the specific failure modes (no feedback, jitter, cheap pots) matter most at the fast, ground-contact joints.

**Buy 8 Feetech STS3215 serial bus servos** (6-pack with controller board, plus 2 singles) for the elbow + wrist joints of each leg — chosen over the LewanSoul LX-16A:
- **12-bit magnetic encoder** instead of a potentiometer: no drift, no wear, keeps foot calibration honest over time
- Position + speed + temp + voltage + load feedback over a daisy-chained half-duplex UART bus (2 wires for 8 servos)
- 19 kg·cm class torque at full voltage; still stronger than the LX-16A at 7.4 V
- Stall detection protects the gearbox; the kit's controller board sets servo IDs on the bench
- Kit is 6 servos + 2 singles = the 8 leg joints exactly; no spares, so bench-test one servo before mounting. Camera head uses a spare HobbyFans on PWM (fine for slow pan, needs no feedback). Order the 2 singles from the same seller/version as the pack.

### Architecture — your distributed nervous system, made practical

```mermaid
flowchart TD
  cam["Pi Camera v2 (CSI)"] --> jetson["Jetson Nano — vision + high-level goals (WiFi link to Teensy)"]
  jetson -- "commands: walk fwd/turn, body pose, speed" --> teensy["Teensy 4.0 — spine / gait engine (100 Hz, leg IK)"]
  teensy -- "half-duplex UART bus" --> bus["STS3215 x8 (elbow+wrist, daisy chain, feedback)"]
  teensy -- "4x PWM" --> hips["HobbyFans 25kg x4 (shoulders)"]
  teensy -- "I2C" --> n1["Nano leg 1"]
  teensy -- "I2C" --> n2["Nano leg 2"]
  teensy -- "I2C" --> n3["Nano leg 3"]
  teensy -- "I2C" --> n4["Nano leg 4"]
  n1 -- "reads" --> s1["microswitch (endstop) + FSR foot pad"]
  n2 -- "reads" --> s2["microswitch + FSR"]
  n3 -- "reads" --> s3["microswitch + FSR"]
  n4 -- "reads" --> s4["microswitch + FSR"]
  n1 -- "local reflex: retract/replant leg, e-stop on stall" --> teensy
```

- **Jetson Nano**: Pi Camera v2 works natively on the Nano's CSI port (same ribbon as a Pi). OpenCV + a light model for obstacle detection; sends simple velocity/heading commands. Keep vision *off* the control loop.
- **Teensy 4.0 (spine)**: inverse kinematics for 3-DOF legs, gait scheduler at 100 Hz. Teensy not Nano because the whole-point of the spine is fast floating-point IK and clean UART timing.
- **Arduino Nano per leg (ganglia)**: reads your 3D-printer-style microswitch (foot endstop / over-travel) and an FSR pressure pad (ground contact + load estimate), runs local reflexes, reports state over I2C. This is your distributed nervous system, and it genuinely helps: a foot that hits an unexpected obstacle triggers a retract-and-replant in ~5 ms without waiting for the spine.

### Frame — aluminium, no 3D printing
Lynxmotion-style C-channel construction with your existing stock:
- **Body**: two C-channel rails ~220 mm joined by flat plate, electronics on top deck
- **Shoulder**: metal U-brackets (25T metal servo horns) so the HobbyFans servo mounts in the channel
- **Legs**: two aluminium brackets per leg (elbow and wrist); STS3215 brackets are the U-bracket type made for that servo (not Lynxmotion pattern)
- **Feet**: M3 bolt through a rubber grommet = compliant, adjustable foot. FSR sandwiched under the grommet. This replaces printed feet entirely.
- Buy a **25T metal horn assortment** (€10) — cross-compatibility between HobbyFans and generic 25T brackets.

---

## 2. Bill of materials

### Already owned (€0)
| Item | Use |
|---|---|
| HobbyFans 25 kg servos (x4+) | Shoulder joints |
| Arduino Nano x4 | Leg ganglia |
| Teensy 4.0 | Spine / gait engine |
| Jetson Nano + Pi Camera v2 | Vision |
| Aluminium C-channel, flat plate, servo brackets | Chassis + legs |
| PCA9685 | Spare — could drive hips, but Teensy PWM is better (less jitter) |
| Microswitches (3D printer endstop type) | Foot endstops |
| LM2596 buck | Bench testing |
| Raspberry Pi 4 | Bench/development host, spare brain |

### To buy (~€300)
| Item | Qty | Est. € | EU source |
|---|---|---|---|
| Feetech STS3215 bus servo (6-pack + board, x1) | 6 | 200 | Amazon.fr |
| Feetech STS3215 single servos, same version | 2 | 70 | Amazon.fr (same seller as the pack) |
| FSR 400 / thin-film pressure sensor (QUARKZMAN FSR-402B packs) | 4-6 | 25 | Amazon.fr |
| 3S LiPo 5000 mAh + charger | 1 | 50 | Local hobby shop or RobotShop EU |
| 7.4V 5A UBEC (shoulder rail) | 1 | 10 | RC hobby EU |
| 25T metal servo horn set | 1 | 10 | Amazon.de / Banggood EU |
| STS3215 U-brackets (2x 6-packs) | 12 | 40 | Amazon.fr / RobotShop EU |
| Aluminium servo U-brackets + angle stock | 6–8 | 40 | Amazon.de / RobotShop EU |
| 5V 5A UBEC (logic rail, cleaner than LM2596 for Nano+Jetson) | 1 | 10 | RC hobby EU |
| M2.5/M3 hardware, wire, XT60, connectors | — | 15 | Any |

**Total: ≈ €300-350.**

**Deliberately not bought:** dedicated servo controller (the SSC-32 stays retired). All 8 leg feedback joints are STS3215; the HobbyFans shoulders stay PWM.

---

## 3. Power (12 V STS3215 version)

- **3S LiPo (11.1 V)** → STS3215 bus direct, full rated torque. Fat wires, fused at the battery, power injected straight into the bus line (not through the kit board, which is only the bench ID-setter/USB gateway).
- **7.4 V 5 A UBEC** off the 3S → the 4 HobbyFans shoulders (6.0–7.4 V max, never feed them 12 V). The spare LM2596 is fine for bench-testing one leg, not the permanent shoulder rail.
- **5V 5A UBEC** → Teensy, Nanos, Jetson Nano (needs a solid 4 A at 5 V on the barrel jack).
- All 8 STS3215 must be the 12 V version — confirm the 2 singles match the pack.
- Wire legs as **star grounds** at the LiPo terminal; never let servo current share the Nano/Teensy ground path or your I2C will glitch.
- Peak draw: budget ~8–10 A peak, 3–4 A walking. A 35C 5000 mAh 3S pack is comfortable for ~45–60 min.

---

## 4. Software architecture

```
quadruped/
├── teensy/spine/          # gait engine
│   ├── gait.cpp           # crawl gait scheduler (phase per leg)
│   ├── ik.cpp             # 3-DOF leg IK (coxa/femur/tibia)
│   ├── lx16a.cpp          # bus servo protocol (write pos, read pos/volt/temp)
│   └── comm.cpp           # I2C to Nanos, serial to Jetson
├── nano/ganglion/         # per-leg firmware
│   ├── foot.cpp           # microswitch + FSR read, debounce, load estimate
│   └── reflex.cpp         # retract-on-trip, stall report, contact events
└── jetson/vision/
    ├── camera.py          # OpenCV capture (GStreamer pipeline)
    └── nav.py             # obstacle detect → walk/turn commands over serial
```

### Gait: crawl (statically stable)
Crawl gait with 4 phases, one leg swinging at a time — always 3 feet down. It's the smoothest gait you can get without dynamic balancing, and feedback from the FSR lets the spine shift body weight *before* each swing leg lifts (that's what makes cheap servos look smooth).

Key numbers per leg (tunable in `gait.cpp`):
- Cycle: 2.0 s, duty 0.75 (swing = 0.5 s)
- Swing trajectory: lift 25 mm, half-ellipse, quintic ease in/out (this is where "smooth" is won — never step with linear ramps)
- Body shift: lean away from swing leg 10 mm over 0.3 s before lift

### Spine loop sketch (Teensy)
```cpp
// 100 Hz
for each leg: phase = gaitPhase(leg, t);
  if swinging: foot_target = swingArc(t);            // in body frame
  else:         foot_target = stanceVelocity(cmd);    // moves with body
  joint_target[leg] = legIK(foot_target, legConfig[leg]);
stsWriteAllPositions(joint_targets, elapsed_ms);   // speed-limited writes
readFootStates();                                      // from Nanos, I2C @ 100 Hz
if (anyFoot.trip or !anyFoot.contact) adaptGait();     // slow cycle, replant
```

### Ganglion reflex sketch (Nano, one per leg)
```cpp
// 500 Hz
bool endstop = debounce(microswitch);
uint16_t load = analogRead(FSR);
// contact = load above floor AND endstop released at expected travel
if (swingingExpected && endstop) i2cReport(TRIP);     // spine replants leg
if (load > STALL_FSR && servoTempHigh()) i2cReport(OVERLOAD);
```

### Vision (Jetson)
Start minimal: OpenCV mobileNet-SSD (runs ~10 fps on the Nano) or plain color/edge masks for line following, sending one of: `FWD n`, `TURN n`, `STOP` over USB serial to the Teensy at 5 Hz. The camera on a small pan bracket driven by a spare HobbyFans servo makes a nice "head" later.

---

## 5. Build phases

1. **Bench leg (week 1)** — one STS3215 pair + one HobbyFans on a bracket; verify bus comms, feedback, IK math against a ruler. Order parts in parallel.
2. **Chassis + 4 legs (week 2)** — aluminium build, wire looms, star ground, foot sensor sandwich.
3. **Stand and shift (week 3)** — poses, body lean, calibrate foot zeroes from FSR feedback (no printing needed).
4. **Crawl gait (week 3–4)** — tune swing arc and easing until it looks liquid. Expect this to take the longest; budget whole evenings for tuning.
5. **Reflexes (week 4)** — trip response, replant, stall protection. At this point it's a "nervous system", not a puppet.
6. **Vision head (week 5+)** — camera, obstacle stop, then explore.
7. **Robot arm (later)** — 4-DOF arm on the top deck: base yaw, shoulder pitch, elbow, gripper, all HobbyFans PWM servos (same microswitch homing trick as the shoulders). Camera on the arm = free pan/tilt look-around. Driven by Teensy pins 6–9 on the 7.4 V rail; keep it centred over the body, mass ~350–450 g. Lynxmotion bracket family, same order pattern as the shoulders.
8. **Voice (later)** — USB soundcard dongle + small speaker + USB mic on the Jetson (its I2S/GPIO audio HATs are a Pi thing, don't buy those). Wake-word and speech commands after the arm is working. With arm + gripper + voice + the STS3215 protocol, LeRobot teleoperation experiments become possible later.

---

## 6. Risks and honest notes

- **STS3215 output gear is metal**, but the 19 kg·cm rating assumes full voltage. Fine for this robot's mass (~1.3 kg with battery); the encoder feedback will tell you before anything strains.
- **HobbyFans pots drift.** Shoulders tolerate it; re-zero shoulders at each power-up using the microswitch as the mechanical reference (same trick as printer homing — your idea is genuinely good here).
- **Bus length**: keep the STS3215 daisy chain under ~1 m total with 22 AWG; add the recommended 120 Ω termination if you see frame errors. Confirm all 8 servos are the same voltage version before mixing them on one bus.
- **Jetson Nano cooling**: fit a fan before running vision, it throttles fast on the stock heatsink.
- **No 3D printing** is fine for v1; when the Ender 3 is back, printed foot pads and cable clips are the first things worth adding.

---

## 7. Aluminium cut list (exact measurements)

### Target geometry
- **Leg**: shoulder pitch (HobbyFans) → femur link **90 mm** between axes → elbow (STS3215) → tibia link **120 mm** axes-to-foot → compliant foot. Standing height ≈ 135 mm at mid-stroke.
- **Body**: 240 mm long × 160 mm wide between leg axes, top deck at ~60 mm above ground clearance line.
- Estimated all-up mass with battery: 1.3–1.6 kg.

### Cut list

| # | Part | Profile | Cut length | Qty | Holes / notes |
|---|---|---|---|---|---|
| 1 | Body rail | C-channel 15×15×1.5 mm, 6063 | 240 mm | 2 | M3 holes every 30 mm on one face for cross members + leg mounts |
| 2 | Cross member | flat bar 20×3 mm | 160 mm | 4 | M3 at each end (2 to rails, 2 for electronics deck) |
| 3 | Top deck | sheet 2 mm | 200×140 mm | 1 | Corner M3s + vents; Jetson + wiring mount here |
| 4 | Shoulder mount | Lynxmotion ASB-05 long "C" bracket (51×24×57) | buy | 4 | Fits standard-size servos: matches HobbyFans |
| 5 | Femur link | flat bar 20×3 mm | 100 mm | 8 | Axis-to-axis 90: M3 hole pair at each end, 4× Ø6 lightening holes between |
| 6 | Elbow mount | Hiwonder STS3215 aluminium U-bracket | buy | 4 | M2.5 flange bolts |
| 7 | Tibia link | flat bar 20×3 mm | 130 mm | 8 | Axis-to-foot 120: M3 pair top, Ø3.2 foot hole 20 mm from bottom |
| 8 | Foot | M3×20 bolt + Ø8 rubber grommet + FSR | — | 4 | FSR sandwiched between two small 20×3 pads |

Notes:
- Order #4 and #6 as brackets, don't make them: the C-brackets carry the bearing load and bought ones are €4–7. Machining them without a mill is misery.
- Flat bar 20×3 is your workhorse: **6 m total covers every link with spares** (16 cut pieces needed). Cut with a hacksaw + file, or ask the supplier to cut to length.
- If your existing channel stock is close to 15×15, use it; anything 12–20 mm wide and reasonably rigid works for #1.
- Drill M2.5 for the STS3215 flange (undersize 2.4 mm, tap or use self-tapping M2.5); everything else M3 (drill 2.5, tap 3, or clearance 3.2 with nuts).

### 2020 extrusion alternative (as good, arguably better)
For the body only, swap #1–2 for **2020 V-slot extrusion, 4× 240 mm + 4× 160 mm**, joined with M5 T-nuts and 3D-printer-style corner brackets. stiffer, infinite adjustment of leg mounting positions, and every supplier cuts it to length free. Legs stay flat bar (extrusion is too chunky for leg links). Cost ~€25.

---

## 8. Where to buy (EU-verified)

### Aluminium + brackets
- **RobotShop EU — Lynxmotion SES brackets** (France/EU warehouse): ASB-05 long C brackets for the shoulders, ASB-06 L-connector brackets, and SES channel if you want it all to match. The system is sized for standard servos, so HobbyFans fit.
- **Motedis (Luxembourg)**: 2020 extrusion cut to length, flat bar, sheet — the cheap option for #2, #3, #5, #7 and the 2020 alternative. Ships EU-wide.
- **Ratrig (Portugal)** or any EU 3D-printer parts shop: 2020 extrusion + T-nuts + corner brackets.
- **Amazon.de / .com.be**: generic aluminium servo brackets, flat bar, and the 25T horn sets; fastest delivery.
- STS3215 mounting brackets: **Stemedu 6-pack U-bracket kit** on Amazon.fr (same seller as the servos), or RCmall/DIYmill compatible ones. Buy two 6-packs (12 sets): 8 for the robot plus spares for the arm.

### Servos
- **STS3215**: Amazon.fr listings (~€20–23 each, shipped from EU stock) or Feetech's official distributors. The kit's controller board sets servo IDs on the bench.

### When it's back
- If the Ender 3 repair lands mid-build: printed feet, camera pan bracket and cable clips slot straight into this design without changing any dimension.
