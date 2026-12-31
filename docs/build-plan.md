# Quadruped Build Plan

**Goal:** a 12-DOF aluminium quadruped with a smooth crawl gait, distributed "nervous system" reflexes (Arduino Nano per leg), and Jetson Nano vision, on a €200–350 spend, using what you already own.

---

## 1. Design decisions (and why)

### Servos — hybrid strategy
Your **HobbyFans 25 kg digital servos are the right tool for the shoulder (hip pitch) joints**. Those four joints carry the most load (whole-leg lift + body weight), move the least per stride, and don't need feedback to do their job. Your instinct that hobby PWM servos are poor for robotics is right *in general*, but the specific failure modes (no feedback, jitter, cheap pots) matter most at the fast, ground-contact joints.

**Buy 8 Feetech STS3215 serial bus servos** (6-pack with controller board, plus 2 singles) for the elbow + wrist joints of each leg — chosen over the LewanSoul LX-16A:
- **12-bit magnetic encoder** instead of a potentiometer: no drift, no wear, keeps foot calibration honest over time
- Position + speed + temp + voltage + load feedback over a daisy-chained half-duplex UART bus (2 wires for 8 servos)
- **30 kg·cm at 12 V** (the 30 kg magnetic-encoder version) off the 3S rail direct — comfortably above the LX-16A class, and the encoder keeps foot calibration honest
- Stall detection protects the gearbox; the kit's controller board sets servo IDs on the bench
- Kit is 6 servos + 2 singles = the 8 leg joints exactly; no spares, so bench-test one servo before mounting. Camera head is the Freenove IMX219 with its own adjustable holder — no pan servo needed, so the spare HobbyFans stays free for the arm. Order the 2 singles from the same seller/version as the pack.

### Architecture — your distributed nervous system, made practical

```mermaid
flowchart TD
  cam["Freenove 8MP IMX219 (CSI, 120°)"] --> jetson["Jetson Nano 2GB — vision + high-level goals (built-in WiFi for SSH/dev)"]
  jetson -- "commands: walk fwd/turn, body pose, speed (USB serial)" --> teensy["Teensy 4.0 — spine / gait engine (100 Hz, leg IK)"]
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

- **Jetson Nano (2GB kit, P3541)**: single 15-pin CSI port; the Freenove IMX219 works natively (same ribbon as a Pi, use the 15-pin cable). OpenCV + a light model for obstacle detection; sends simple velocity/heading commands. Keep vision *off* the control loop. 2 GB RAM: run the camera at modest resolution alongside the nav stack, nothing heavier.
- **Teensy 4.0 (spine)**: inverse kinematics for 3-DOF legs, gait scheduler at 100 Hz. Teensy not Nano because the whole-point of the spine is fast floating-point IK and clean UART timing.
- **Arduino Nano per leg (ganglia)**: reads your 3D-printer-style microswitch (foot endstop / over-travel) and an FSR pressure pad (ground contact + load estimate), runs local reflexes, reports state over I2C. This is your distributed nervous system, and it genuinely helps: a foot that hits an unexpected obstacle triggers a retract-and-replant in ~5 ms without waiting for the spine.

### Frame — aluminium, bolt-together, no cutting
Lynxmotion-style construction, but with goBILDA pattern parts so **nothing needs sawing, drilling or tapping**:
- **Body**: two 2020 V-slot rails (own stock, measure lengths) joined by cross members; leg axes ~240 mm long × 160 mm wide apart
- **Top deck**: 1116 grid plate(s) (own stock if one exists, else 2× 88×232 from PlexRobotics) — Jetson, UBEC, fuse and terminals bolt straight to the hole grid with M4 standoffs
- **Shoulder**: metal U-brackets (own stock) + 25T metal horns so the HobbyFans servo mounts on the rail
- **Legs**: goBILDA 1102 flat beams as links (pre-drilled M4 clearance on the 8 mm grid); STS3215 U-bracket sets (ordered) for the elbow joints
- **Feet**: screw-in rubber foot (3 mm thread) through the tibia's end hole; FSR sandwiched under it. No printed feet needed.
- **Beam-to-horn joints**: servo horns are M3-threaded, beam holes are ~4 mm clearance — bolt with **M3 screw + washer on the beam side** (washer keeps the head from pulling through). Nylock on the back.
- Buy a **25T metal horn assortment** (ordered, x6 aluminium) — cross-compatibility between HobbyFans and generic 25T brackets.

---

## 2. Bill of materials

### Already owned (€0)
| Item | Use |
|---|---|
| HobbyFans 25 kg servos (x4+) | Shoulder joints |
| Arduino Nano x4 | Leg ganglia |
| Teensy 4.0 | Spine / gait engine |
| Jetson Nano 2GB (P3541, single 15-pin CSI) + fan, heatsink fitted | Vision |
| goBILDA 1116 grid plates (own frames stock, 88×232) | Top deck — Jetson, UBEC, fuse, terminals bolt to the hole grid |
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
| Feetech STS3215 bus servo (6-pack + board, x1) | 6 | 200 | Amazon.fr (ordered, arrives 8 Jan) — Stemedu 30 kg / 12 V version |
| Feetech STS3215 single servos, same version | 2 | 70 | Amazon.fr (ordered, arrives 8 Jan) — verify same firmware as pack before mixing on bus |
| STS3215 U-bracket sets | 8 | 90 | AliExpress (ordered Jan, €90, 30 kg-compatible version) |
| **3S LiPo 2200 mAh 30C+ (2 packs, hot-swap)** | 2 | 50 | HobbyKing EU — Turnigy Graphene 2200 3S 100C, 218 g, XT60, JST-XH; order when back in stock (was OOS Dec 2026). LiPo-safe charge bag with same order |
| 5V 5A UBEC (logic rail) | 1 | 10 | Amazon.fr (ordered) |
| BSS138 level shifter pack | 1 | 9 | Amazon.fr (ordered) |
| M2.5/M3 hardware, wire, XT60, connectors | — | 15 | Amazon.fr (ordered) |
| **Leg links: goBILDA 1102 beams — 96 mm (12-hole) x8 + 136 mm (17-hole) x8** | 16 | 51.30 | PlexRobotics — **ordered** (femur 88 mm axis-axis, tibia 128 mm axis-foot) |
| **Top deck: 1116 grid plates 88x232** | — | 0 | **Owned** (own goBILDA stock) — deck 176x232, seam lengthwise, plates confirmed |
| M4 standoffs + nylock/button hardware pack | 1 set | ~10 | PlexRobotics — beams and plates are M4 pattern |
| JST-XH balance extensions (2S 3-pin, 3S 4-pin) + XT60 panel parts | 1 set | 8 | AliExpress |
| LiPo voltage alarms 2S + 3S | 2 | 6 | AliExpress |
| **Camera: Freenove 8MP IMX219, 120°, with holder** | 1 | 17 | Amazon (ordered, arrives 6 Jan) — use the 15-pin ribbon; holder doubles as wrist mount later |
| **Sound: Sabrent USB card + 2x PAM8403 + 3 W 4 Ω JST-PH speaker** | 1 set | 24 | Amazon (ordered, arrives 6 Jan) |
| **Eye: GC9A01 1.28" round TFT x3** | 3 | 16 | Amazon (ordered, arrives 6 Jan) — one robot eye, two spares/future |
| **25T aluminium horns (x6), M3x8 pan heads (x90), screw-in rubber feet (x14)** | 1 set | 33 | Amazon (ordered, arrives 5 Jan) — horn upgrades + joint bolts + foot pads (3 mm thread fits tibia end hole) |
| **Inline ATC/ATO fuse holders 16 AWG (x2) + 15 A blades** | 2 | 7 | Amazon (ordered, arrives 5 Jan) — 3S rail 15 A; **10 A blades also ordered** for the 2S rail |
| **8 Jan mega-box: Nanos x5 (CH340), FSR-402B x6, microswitches x10, 22 AWG 6-col, 16 AWG silicone, XT60 x5 pairs, JST-SM kit, M2/M2.5/M3 kit, 120 Ω x100, Durlo UBEC 5 V 5 A** | 1 set | ~100 | Amazon.fr (ordered, arrives 8 Jan, with the servos) |
| USB mini microphone | 1 | 5-8 | Amazon — **3.5 mm mini/lavalier into the Sabrent's mic-in** (single sound card, preferred) or a USB-A stick mic; no TRRS headsets |

**Total remaining: ≈ €70** — HobbyKing batteries + charge bag ~€60, mic €5-8, M4 standoffs ~€10 if the frames box doesn't yield enough. Everything else is ordered (Amazon 5/6/8 Jan) or owned. Brico flat bar cancelled — the goBILDA beams replace all cut metalwork. Deck grid plates confirmed in own stock.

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
├── teensy/spine/          # gait engine (first pass written Jan 2027)
│   ├── spine.ino          # 100 Hz main loop: cmd -> gait -> IK -> servos -> reflexes
│   ├── config.h           # geometry (88/128/40 mm), pins, servo IDs, gait knobs
│   ├── gait.cpp/.h        # crawl scheduler (FL->RR->FR->RL wave, quintic swings)
│   ├── ik.cpp/.h          # 3-DOF planar IK, foot stub held vertical
│   ├── sts3215.cpp/.h     # Feetech bus protocol (write/sync/read/ping)
│   └── comm.cpp/.h        # USB serial to Jetson + I2C to ganglia
├── nano/ganglion/         # per-leg firmware (first pass written Jan 2027)
│   └── ganglion.ino       # foot.cpp+reflex.cpp merged: FSR+microswitch read,
│                          #   debounce, TRIP latch, I2C slave 0x10+legId
└── jetson/vision/
    ├── camera.py          # nvarguscamerasrc GStreamer pipeline (IMX219, 640x480@30)
    └── nav.py             # motion heuristic -> FWD/TURN/STOP over USB serial @5 Hz
```

Bring-up order (spine.ino comments match): **A** bus scan (all 8 STS3215 IDs answer) → **B** trims per leg (neutral = femur 60°, elbow -120°, stub vertical) → **C** stand pose, verify ~145 mm height and current draw → **D** crawl. Unknowns that will move code: real STS3215 register addresses vs the ones in sts3215.h (verify with the Feetech STS manual on servo day), FOOT_STUB_MM after measuring the foot, shoulder PWM us/deg scale, FSR thresholds.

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
Start minimal: OpenCV mobileNet-SSD (runs ~10 fps on the Nano) or plain color/edge masks for line following, sending one of: `FWD n`, `TURN n`, `STOP` over USB serial to the Teensy at 5 Hz. Camera on the Freenove holder — tape-mounted on the deck edge for v1, wrist-mounted on the arm at Phase 7.

---

## 5. Build phases

1. **Bench leg (week 1)** — one STS3215 pair + one HobbyFans on a bracket; verify bus comms, feedback, IK math against a ruler. Order parts in parallel.
2. **Chassis + 4 legs (week 2)** — aluminium build, wire looms, star ground, foot sensor sandwich.
3. **Stand and shift (week 3)** — poses, body lean, calibrate foot zeroes from FSR feedback (no printing needed).
4. **Crawl gait (week 3–4)** — tune swing arc and easing until it looks liquid. Expect this to take the longest; budget whole evenings for tuning.
5. **Reflexes (week 4)** — trip response, replant, stall protection. At this point it's a "nervous system", not a puppet.
6. **Vision head (week 5+)** — camera, obstacle stop, then explore.
7. **Robot arm (later)** — 4-DOF arm on the top deck: base yaw, shoulder pitch, elbow, gripper, all HobbyFans PWM servos (same microswitch homing trick as the shoulders). Camera on the arm = free pan/tilt look-around. Driven by Teensy pins 6–9 on the 7.4 V rail; keep it centred over the body, mass ~350–450 g. Lynxmotion bracket family, same order pattern as the shoulders.
8. **Voice (later)** — Sabrent USB dongle (playback + capture on one card) + PAM8403 + speaker, all ordered. Mic: 3.5 mm into the Sabrent's mic-in preferred. Wake-word (Porcupine personal tier) and speech commands after the arm is working. With arm + gripper + voice + the STS3215 protocol, LeRobot teleoperation experiments become possible later.

---

## 6. Risks and honest notes

- **STS3215 (30 kg version)** is rated at 12 V — the 3S rail feeds it direct, full torque. Fine for this robot's mass (~1.3 kg with battery); the encoder feedback will tell you before anything strains.
- **HobbyFans pots drift.** Shoulders tolerate it; re-zero shoulders at each power-up using the microswitch as the mechanical reference (same trick as printer homing — your idea is genuinely good here).
- **Bus length**: keep the STS3215 daisy chain under ~1 m total with 22 AWG; add the recommended 120 Ω termination if you see frame errors. Confirm all 8 servos are the same voltage version before mixing them on one bus.
- **Jetson Nano cooling**: fit a fan before running vision, it throttles fast on the stock heatsink.
- **No 3D printing** is fine for v1; when the Ender 3 is back, printed foot pads and cable clips are the first things worth adding.

---

## 7. Frame parts list (exact measurements — no cutting required)

### Target geometry
- **Leg**: shoulder pitch (HobbyFans) → femur link **88 mm** axis-to-axis (goBILDA 1102 beam, 12-hole/96 mm) → elbow (STS3215) → tibia link **128 mm** axes-to-foot (goBILDA 1102 beam, 17-hole/136 mm) → compliant foot. Standing height ≈ 145 mm at mid-stroke.
- **Body**: 240 mm long × 160 mm wide between leg axes, top deck at ~60 mm above ground clearance line.
- Estimated all-up mass with battery: 1.3–1.6 kg.

### Cut list

| # | Part | Profile | Cut length | Qty | Holes / notes |
|---|---|---|---|---|---|
| 1 | Body rail | 2020 V-slot extrusion (own stock) | ~240 mm | 2 | Measure stock; T-nuts + corner brackets; buy cut-to-length from V-Slot Poland if short |
| 2 | Cross member | 2020 V-slot extrusion (own stock) | ~160 mm | 4 | T-nuts; carries shoulder mounts |
| 3 | Top deck | 1116 grid plate (own stock) or 2× 88×232 | — | 1-2 | M4 standoffs; Jetson + UBEC + fuse + terminals here |
| 4 | Shoulder mount | own U/L bracket stock (standard servo size) | owned | 4 | Bolt to rails; 2020 T-nuts |
| 5 | Femur link | goBILDA 1102 flat beam, 96 mm (12-hole) | ordered (8 pcs) | 8 | Axis-to-axis 88 mm (8 mm hole grid); horn bolts via end holes |
| 6 | Elbow mount | STS3215 U-bracket set (30 kg version) | ordered (8 sets) | 4 | Includes horn hub + axis bolt |
| 7 | Tibia link | goBILDA 1102 flat beam, 136 mm (17-hole) | ordered (8 pcs) | 8 | Axis-to-foot 128 mm; screw-in rubber foot at end hole |
| 8 | Foot | 3 mm rubber screw foot (x14 ordered) + Ø8 grommet + FSR | — | 4 | FSR sandwiched between two small 20×3 pads |

Notes:
- **Zero-cut build**: every part is pre-drilled. The only "machining" left is tightening bolts — no hacksaw, drill or tap anywhere.
- Beam holes are M4 clearance (~4 mm): horn joints use M3 screws + washers through them; everything structural is M4.
- Bracket order includes the horn hub and axis bolt — dry-fit one bracket set to one beam end before building all four legs, to confirm hole pitch matches.
- If the own-stock channel turns out nicer than 2020 for the rails, use it — but measure before committing.

### Mass placement (top-heaviness check, Jan 2027)
Batteries under the deck (3S forward, 2S rear, shuffle to centre the CG), Jetson on the deck, legs below — CG lands ~60-80 mm up on a 145 mm robot, well under half standing height. Tip test by hand on a flat surface before first gait tuning; keep the stance at ~145 mm, don't raise it for looks until the gait is solid. The Phase 7 arm (~400 g) parks flat along the deck when idle and mounts centred or slightly rearward, with batteries shuffled forward to compensate.

---

## 8. Where to buy (EU-verified)

### Aluminium + brackets
- **PlexRobotics (Romania, ships EU-wide)**: goBILDA stock at ~US prices, VAT at checkout, no customs — leg beams ordered (€51.30); M4 standoffs/hardware as the only possible follow-up (deck plates owned). The EU source for goBILDA.
- **V-Slot Poland (vslot.pl)**: backup for 2020 extrusion + T-nuts if own stock runs short.
- **Own stock (measure first)**: 2020 V-slot offcuts for body rails + cross members; goBILDA channel stock — check for a grid plate before buying the deck.
- STS3215 U-brackets: **AliExpress** (ordered, €90, 8 sets, 30 kg-compatible).
- Lynxmotion SES via RobotShop EU: only worth it in a big combined order.

### Servos
- **STS3215**: Amazon.fr listings (~€20–23 each, shipped from EU stock) or Feetech's official distributors. The kit's controller board sets servo IDs on the bench.

### When it's back
- If the Ender 3 repair lands mid-build: printed feet, camera pan bracket and cable clips slot straight into this design without changing any dimension.
