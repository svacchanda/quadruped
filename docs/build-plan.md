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
| Jetson Nano + Pi Cam v2, fan + heatsink already fitted | Vision |
| Raspberry Pi 4 | Bench/development host, spare brain |
| Aluminium C-channel, flat plate, servo brackets (incl. 2020 V-slot stock) | Chassis + legs |
| **2S LiPo 5000 mAh 80C + LiPo charger** | Shoulder rail, direct |
| 25T metal horns, inline fuse + 15 A fuses, straps, threadlocker | Assembly |
| HW-316 5 A buck w/ display, LM2596 | Bench/backup 5 V |
| RUNCCI-YUN BSS138 level shifter (15x) | I2C level shifting |
| Rubber grommets + silicone pads, FSR-402B, microswitches | Feet |
| PCA9685 | Spare — could drive hips, but Teensy PWM is better (less jitter) |

### To buy
| Item | Qty | Est. € | EU source |
|---|---|---|---|
| Feetech STS3215 bus servo (6-pack + board, x1) | 6 | 200 | Amazon.fr (ordered, arrives 8 Jan) |
| Feetech STS3215 single servos, same version | 2 | 70 | Amazon.fr (ordered) |
| STS3215 U-bracket sets | 8 | 75-120 | AliExpress (IOSS VAT at checkout) |
| **3S LiPo 5000 mAh 30C+** | 1 | 40 | Local hobby shop or HobbyKing EU warehouse |
| 5V 5A UBEC (logic rail) | 1 | 10 | Amazon.fr (ordered) |
| BSS138 level shifter pack | 1 | 9 | Amazon.fr (ordered) |
| M2.5/M3 hardware, wire, XT60, connectors | — | 15 | Amazon.fr (ordered) |
| Flat bar 20x3 mm | 6 m | 20 | Brico / Hubo (hacksaw + file, or Motedis cut) |
| JST-XH balance extensions (2S 3-pin, 3S 4-pin) + XT60 panel parts | 1 set | 8 | AliExpress |
| LiPo voltage alarms 2S + 3S | 2 | 6 | AliExpress |

**Total remaining: ≈ €180-230.** Everything else is sourced or owned.

**Deliberately not bought:** dedicated servo controller (the SSC-32 stays retired); 7.4 V UBEC (shoulders run straight off the 2S pack); Lynxmotion ASB-05 brackets (own U-bracket stock + 2020 stock instead); Jetson fan (already fitted).

---

## 3. Power (12 V STS3215 version, two-battery layout)

- **3S LiPo (11.1 V)** → STS3215 bus direct, full rated torque. Fat wires, fused at the battery, power injected straight into the bus line (not through the kit board, which is only the bench ID-setter/USB gateway).
- **2S LiPo (7.4 V, the 5000 mAh 80C racing pack already owned)** → the 4 HobbyFans shoulders **directly, no UBEC needed** (servos rated 6.0–7.4 V). Fused 10 A at its XT60. The LM2596 is fine for bench-testing one leg, never the permanent shoulder rail.
- **5V 5A UBEC** off the 3S → Teensy, Nanos, Jetson Nano (needs a solid 4 A at 5 V on the barrel jack). The HW-316 buck with display is the bench/backup 5 V supply.
- All 8 STS3215 must be the 12 V version — confirm the 2 singles match the pack.
- **Star ground**: join 3S negative and 2S negative at ONE single point; all rail grounds return there. Never let servo current share the Nano/Teensy ground path or your I2C will glitch.
- **Charging in place**: each pack feeds its rail through a panel-mounted XT60; balance leads extended to the same panel. Unplug the panel XT60 to isolate, plug in the charger. See wiring-pinmap.md.
- Peak draw: shoulders ~4 A peak off the 2S, STS3215 rail ~5-6 A peak; budget ~10 A combined worst case, 3–4 A walking. The 80C 2S and a 35C 3S 5000 mAh are comfortable for ~45–60 min.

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
| 4 | Shoulder mount | own U/L bracket stock (standard servo size) | owned | 4 | Bolt to rails; 2020 T-nuts if using extrusion body |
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
- **Brico / Hubo (local)**: flat bar 20×3, the workhorse profile — cut by hand or ask them to cut.
- **Own stock**: 2020 V-slot extrusion (from Ender 3 spares/offcuts) for the body rails + cross members; U/L servo brackets for the shoulders.
- **Motedis (Austria/Luxembourg)**: backup for cut-to-length flat bar, channel, sheet. EU-internal, VAT at checkout, no customs.
- STS3215 mounting brackets: **AliExpress** (~€9-15/set, IOSS VAT at checkout, no EU stockist; order 8). Stemedu 6-pack on Amazon US is the alternative.
- Lynxmotion SES: RobotShop EU carries it, but shipping is steep on small orders — only worth it in a big combined order.

### Servos
- **STS3215**: Amazon.fr listings (~€20–23 each, shipped from EU stock) or Feetech's official distributors. The kit's controller board sets servo IDs on the bench.

### When it's back
- If the Ender 3 repair lands mid-build: printed feet, camera pan bracket and cable clips slot straight into this design without changing any dimension.
