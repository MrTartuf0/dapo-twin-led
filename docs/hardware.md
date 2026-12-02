# Hardware, LEDs and fabric

Design notes. Choices marked **to be decided** have an open issue.
The decisions already made, with diagrams, soldering, sewing and costs, are in the
[build guide](costruzione/build-guide.md) (Italian: [guida di costruzione](costruzione/guida-costruzione.md)).

## The reference dapo
Dapos on the market are 8-point stars (two overlapping squares) about 65–69 cm from tip to tip,
350–370 g, made of several layers of lycra or cotton + elastane sewn by hand, with a cord (piping) along the edge.
Our weight budget, electronics included, is therefore around 350–400 g.

## Board: Seeed XIAO nRF52840 Sense
- **LSM6DS3TR-C** IMU (accelerometer + gyroscope, no magnetometer), PDM microphone, Bluetooth LE, LiPo charging.
- Arduino core: **Seeed nRF52 mbed-enabled Boards** (Seeed recommends it for the IMU and TinyML).
- The firmware sets **±16 g** and **±2000 °/s** at 416 Hz: with the default ±2 g the accelerometer saturates as soon as the dapo spins.
  2000 °/s ≈ 5.5 rev/s; above that, the Dapo Lab shows a warning.
- With no magnetometer the rotation around the vertical (yaw) drifts slowly: **Zero** button in the Dapo Lab.

### Orientation during the spin
During spins and tosses the accelerometer measures centrifugal force or free fall, not gravity.
So the filter (Mahony) only uses the accelerometer when |a| ≈ 1 g **and** the rotation is below 300 °/s;
the rest of the time it integrates the gyro exactly. The gyro bias is calibrated at startup and
re-adjusts itself whenever the dapo is still. In the simulated test (10 s at 3 rev/s, board 5 cm from the centre)
the tilt error stays below 1°.

### Flash and updates
| Addresses | Content |
|---|---|
| 0x00000 – 0x27000 | MBR and SoftDevice space (managed by the bootloader) |
| 0x27000 – 0x8A000 | DapoIMU firmware (max 396 KB; about 343 KB today) |
| 0x8A000 – 0xED000 | staging for the Bluetooth update from the browser |
| 0xF4000 – 0x100000 | Adafruit bootloader (UF2, serial, OTA), settings at 0xFF000 |

If the firmware grows beyond 396 KB (for example with a large TinyML model) the browser update
no longer fits: the bootloader OTA mode (`u` command + nRF Connect) and USB (`.uf2`) remain.

## Layout: LEDs along spokes
- **8 spokes** towards the tips, from ~7 cm to ~30 cm from the centre, 16 LEDs per spoke (≈ 65 LEDs/m) → 128 LEDs, ~2 m of strip.
- The **centre stays free** for the finger. Board and battery on a ring at ~5 cm, **on opposite sides** for balance.
- The spokes are straight: the strips only need to bend out of plane (which they do well). In a sewn channel,
  fixed only at the centre end, so they can slide when the lycra stretches.
- **8 spokes or 4?** For POV images every spoke redraws the image: at 3 rev/s, 8 spokes = 24 passes per second
  for each point, 4 spokes = 12 (it flickers). For colour-only effects 4 are enough.

### LED type — decided (guide, section 2.3)
Two-wire 2020 LEDs: APA102-2020 or HD107S-2020 strips for the prototypes (a 1 m test piece at 144 LEDs/m first),
HD107S-2020 on a double-sided flexible circuit in version 2 (guide, section 2.10). Dense spokes (more than about
60 LEDs/m) only with HD107S, because APA102s draw 0.7–1 mA each even when dark. There is no addressable, fast LED
that lights both faces: COB filaments are single colour and have no pixels, "360°" neon uses two rows of LEDs.

| | APA102 / SK9822 | WS2812 / SK6812 |
|---|---|---|
| Data wires | data + clock | data only |
| Refresh speed | very high | ~30 µs per LED (128 LEDs ≈ 3.8 ms → ~260 fps) |
| PWM | fast: no dashed trails | slow: at medium brightness the tips (5–6 m/s) leave dashes |
| Suited to POV | ✅ | ⚠️ borderline |

### One side or two — decided: two (guide, section 2.4)
One strip per spoke folded at the tip (out on face A, back on face B), in a single zig-zag chain: 8 × 2 × 16 = 256
LEDs at 60 LEDs/m, 624 at 144 LEDs/m. A whole dapo takes about 4.4 m of strip, whatever the density.
The power draw depends on the firmware current cap; the idle current doubles and is cut with a MOSFET.

## Electrical
- LEDs powered **straight from the LiPo**, not from the XIAO's 3.3 V, through a MOSFET switch.
- 256 2020 LEDs at full white ≈ 5 A: **current limit in the firmware** (about 1 A with 2 × 600 mAh).
- A single zig-zag chain (2 pins: SPI SCK and MOSI) with **2× SN74LV1T34** powered from the LED rail.
  The 74AHCT125 is only fine with 5 V LEDs: on the LiPo (3.0–4.2 V) it is out of spec.
- The solder joints on the ring are the weak point: strain-relieve the wires, heat-shrink, padding at the centre.

## Fabric
- **Lycra/elastane** like real dapos (same behaviour when spinning), in a **light, opaque colour** over the LEDs:
  white, cream, pastel. Printed or dark fabric blocks the light. Quick test: phone torch behind the fabric.
- **Free outer skins.** In the vertical pinch you grab only the outer, stretchiest layer and twist it. So the LED
  version has two skins of very stretchy lycra joined to the rest only at the edge (and at the hole on face B), over
  a **sealed inner shell** of smooth waterproof stretch fabric that holds the diffusers and the core with the spokes.
- The **LED-to-fabric distance** matters more than the type of cloth: a thin layer of wadding or 3D spacer mesh
  inside the shell keeps the LEDs away from the fabric and cushions the catches.

## Water and wiring
- The dapo is often **sprayed with water** for grip. Every part is sealed on its own (coated strips, adhesive
  heat-shrink on the joints, conformal coating and a gasketed case for the hub, batteries in a sealed pouch); the
  shell is the second barrier.
- **No conductive thread** for power and data: stainless thread is 33–52 Ω/m, meant for under 50–100 mA, and bare
  (it shorts when wet). Stranded silicone wire laid in a zigzag instead.
- **White nylon ripstop** diffuses well even in contact, but it does not stretch: it would change the feel.

## Before soldering
Mechanical prototype: sew dummy strips of the same width into an old dapo and check that it still
opens, spins and tosses as before. The strips act like "umbrella ribs".
