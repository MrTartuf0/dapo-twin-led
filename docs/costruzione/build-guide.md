# Dapo Twin — build guide and analysis

**Version 0.2 · 2 December 2026 · research and development document**

This guide collects everything you need to go from the current prototype (XIAO + battery) to a dapo with reactive
LEDs sewn from scratch: electronics, soldering, sewing for beginners, materials, costs and a first look at selling
it. Choices marked **to be verified** must be confirmed with a bench test or a prototype: that's normal, this is
research and development. When something is unclear, write it down: version 0.2 starts from there.

> **Correction to my earlier messages.** I had suggested the 74AHCT125 as the level shifter for the LEDs. With the
> LEDs powered straight from the LiPo (3.0–4.2 V) it is **out of spec**: that chip needs 4.5–5.5 V.
> The right part is the **SN74LV1T34** (one for the clock, one for the data). Section 2.2 explains why.

> **New in version 0.2.**
> - **Vertical pinch and water.** In the vertical pinch you grab only the outer, stretchiest layer, and before a
>   session the dapo is often sprayed with water for grip. So the LED version gets **free outer skins** over a
>   **sealed inner shell** (sections 0, 4.6 and 5), and every electronic part is sealed on its own (section 2.9).
> - **No conductive thread** for power and data: it's too resistive and it's bare (section 2.9).
> - **LEDs:** there is no addressable, fast LED that lights both faces; one strip per spoke folded at the tip is
>   enough (8 pieces, not 16). Denser spokes, what's on sale and how much is needed for a whole dapo: section 2.3.
> - **Version 2:** spokes on a double-sided flex circuit, already assembled, nothing to solder (section 2.10).
> - **POV compared with pixel poi**, and how to get sharper images (section 3).
> - **Plan:** the cheap tests that decide the design, and the fast track to version 2 with the trip to Shenzhen
>   in January, before Chinese New Year (section 8).

## 0. The decisions on one page

| Topic | Recommended choice | Why | To be verified |
|---|---|---|---|
| LEDs | **Prototype:** two-wire 2020 strip (APA102-2020, or HD107S-2020 if the quote is reasonable), **one piece per spoke folded at the tip**. **Version 2:** a double-sided flex circuit per spoke with HD107S-2020, already assembled (section 2.10) | fast PWM (≥ 19 kHz): no dashed trails while spinning, suitable for POV images | operation at 3.3–4.2 V; idle current; the fold at the tip |
| How many LEDs | 8 spokes × 2 faces × 16 LEDs = **256** at 60 LEDs/m; up to 39 per face = **624** at 144 LEDs/m, only with HD107S | denser spokes = sharper POV images | idle current |
| LED power | **straight from the LiPo** (3.0–4.2 V) | about +45% runtime compared with a 5 V boost converter | colours below 3.6 V |
| Level shifter | **2× SN74LV1T34** powered from the LED rail | works from 1.65 to 5.5 V; the 74AHCT125 doesn't | — |
| LED switch | P-MOSFET AO3401A + BSS138 | LEDs that are off still draw up to 0.2 A: the power must be cut | — |
| Battery | **2 protected 600 mAh LiPo cells** in parallel, facing each other | balance; ~1.6 h in normal use | maximum cell current |
| Charging | 500 mA charger with its own USB-C | the XIAO charges at 50–100 mA: 12–24 hours | temperature in the pocket |
| Power on/off | **no external button**: wake on motion + gesture, automatic and app switch-off, plug hidden in the pocket | no accidental switch-off during tricks | gesture thresholds |
| Fabric | **free outer skins** in very stretchy lycra over a **sealed inner shell** (waterproof stretch fabric) holding the diffusers and the power mesh "core" with the spoke channels | the vertical pinch grabs only the skin; the water spray wets only the skin | pinch map, skin sample, diffusion samples dry and wet |
| Water | every part sealed on its own (coated strips, coated hub board in a TPU case with a gasket, batteries in a sealed pouch); the shell is the second barrier | the dapo gets sprayed for grip | spray test with the LEDs on |
| Wiring | stranded silicone wire laid in a zigzag; **no conductive thread** for power and data | thread is 33–52 Ω/m and bare: it drops voltage and shorts when wet | — |
| Size | 67 cm tip to tip, final weight 300–340 g | like commercial dapos | how it feels in the hand |
| Access to the electronics | central lid on face B, closed with snaps | replaceable battery (EU requirement from 2027); the dapo is turned through the hole | comfort on the finger |

**The recommended path:** first the cheap tests that decide the design (where you pinch, how much water, how the
skin slides: section 8, phase 0b), then learn to sew a plain dapo (prototype P1), then make one with dummy weights
for the electronics (P2); meanwhile build and test a complete LED spoke on the bench, then half an LED dapo (P3) and
finally the complete one (P4). The detailed plan is in section 8.

## 1. The project in brief

![Block diagram of the electronics](img/en/fig-blocchi.svg)

The dapo is an 8-pointed lycra star. In the middle, in four alternate "valleys", sit two batteries, the XIAO and a
small power board. From there, 8 LED spokes run towards the tips. Each spoke is a single strip folded at the tip:
it goes out on face A and comes back on face B, with the LEDs facing the other way (in version 2, a flex circuit
with LEDs on both faces).
All the LEDs (256 at 60 LEDs/m) form a single chain: the firmware knows where each LED is and colours it according
to the motion measured by the IMU. On the outside, two very stretchy lycra skins, free over a sealed inner shell:
the skins are what you pinch and what gets wet.

**Weight budget (estimate):**

| Part | Weight |
|---|---|
| Skins A and B (190 g/m² lycra, 0.263 m² each) | ~100 g |
| Shells A and B (waterproof stretch fabric, ~120 g/m²) | ~63 g |
| Thin batting diffusers (80 g/m², with a central hole), power mesh core | ~60 g |
| Lid, hole binding, snaps, channels, seam tape, thread | ~28 g |
| LED strips (4.4 m of 4–5 mm strip) and wires | ~30 g |
| 2 × 600 mAh batteries | ~24 g |
| XIAO, power board, sealed cases | ~25 g |
| **Total** | **~330 g** |

Commercial dapos weigh 350–370 g, so the shell brings us close to them. If it feels "empty" in the hand, weight is
added where it helps (heavier lycra, or a cord in the edge that puts 15–20 g on the perimeter and makes the spin more
stable); if it feels heavy, the shell and the diffusers are where to save. This is decided with the prototypes, not
on paper.

## 2. Electronics

### 2.1 How everything is connected

- The **two batteries** are in parallel on the power board. From there they go through a **resettable fuse**
  (PTC) and become the **VBAT** rail.
- **VBAT** powers three things: the **XIAO** (from the BAT+ and BAT− pads under the board), the **charger** (which
  fills the batteries when you plug in USB-C) and the **LED switch**.
- The switch creates the **VLED** rail, on only when the LEDs are needed. VLED powers the LEDs and the two
  **level shifters**, which bring the XIAO's signals (3.3 V) to the right level for the LEDs.
- Golden rule: the LED current (up to 1–2 A) **never flows through the XIAO**. It goes from the batteries to the
  power board and from there to the spokes' power ring, through suitable wires.

### 2.2 Why a level shifter is needed (and why not the 74AHCT125)

A digital chip reads a "1" when the voltage on its input rises above a threshold called **VIH**. In addressable
LEDs such as the APA102 the threshold is about **70% of their supply voltage**. The XIAO, however, always outputs
**3.3 V**, whatever the LED supply.

- **LEDs at 5 V:** threshold ≈ 3.5 V. The XIAO's 3.3 V isn't enough: the first LED may read wrong bits.
  The HD108 datasheet says it explicitly: at 5 V it wants at least 3.4 V for a "1".
  Here you need a level shifter, and the classic one is the **74AHCT125**: powered at 5 V, it has "TTL" inputs
  that read a "1" from as little as 2 V, so it understands the XIAO's 3.3 V and repeats it at 5 V. That's why you
  find it in every tutorial.
- **LEDs straight from the LiPo (our case):** the supply goes from 4.2 V (charged) to 3.0 V (empty).
  The 74AHCT125 is only guaranteed between 4.5 and 5.5 V: below that it works badly or not at all. **That was my
  mistake.**
- Without a level shifter, with a full battery the APA102 threshold is about 2.9 V against the XIAO's 3.3 V: only
  0.4 V of margin. With long wires, fast edges and the ground noise of LEDs switching on, that margin disappears and
  you get **random colours and flicker**, especially at high clock speeds.

**The solution: SN74LV1T34** (Texas Instruments, or Nexperia's 74LV1T34). It's a single buffer that runs from 1.65
to 5.5 V and has input thresholds lowered precisely for level translation: powered from the LED rail, it reads the
XIAO's 3.3 V as a "1" at any battery voltage and repeats it at the LED level. It costs about €0.26 each. You need
**two** (clock and data). Besides translating, it drives the wire to the first spoke more strongly and protects the
XIAO's pins from short circuits and static on the wires.

Tips:

- Power them from **VLED**, so they switch off together with the LEDs. Before removing VLED the firmware pulls the
  clock and data pins to 0 (good habit).
- Put a 100 nF capacitor between VCC and GND of each one, right next to the chip.
- A 33 Ω series resistor on each output damps ringing on the wire.
- If one day you moved to a 5 V boost converter, the 74AHCT125 (or the 74HCT245) would become the right choice again.

**Why not a 5 V boost converter?** The LEDs have constant-current drivers: with more voltage they don't make more
light, they make heat. For the same light, at 5 V with a 90%-efficient boost converter the battery delivers
5 ÷ 0.9 ≈ 5.6 W per ampere of LED current; straight from the LiPo (3.8 V on average) it delivers 3.8. That's about
**45% more energy** wasted as heat. The price of running straight from the LiPo: below about 3.6 V blue and green get
a little dimmer. The firmware compensates and switches the LEDs off at about 3.4 V, before the cells' protection
kicks in.

### 2.3 Which LEDs for the best effect

What matters on an object that spins:

1. **PWM frequency.** LEDs set their brightness by switching on and off thousands of times per second.
   At 3 turns per second an LED 30 cm from the centre moves at 5.7 m/s. In each PWM cycle it travels:
   0.2 mm at 27 kHz (HD107S/HD108), 0.3 mm at 19 kHz (APA102), 1.2 mm at 4.7 kHz (SK9822), **13 mm** at about 430 Hz
   (WS2812). With WS2812s the trail becomes a dashed line; with the others it's a continuous line. It also matters
   when you film with your phone.
2. **Data speed.** Two-wire LEDs (clock + data) update much faster than one-wire LEDs.
   That's what you need to react instantly to movement and for POV images (section 3).
3. **Colour depth.** 8 bits per channel are almost always enough. The HD108's 16 bits show in slow fades at low
   brightness, where 8 bits make visible "steps".

| Chip | PWM | Max clock | Colour | Global brightness | Draw when off | 4 mm format | Verdict |
|---|---|---|---|---|---|---|---|
| APA102-2020 | ~19–20 kHz | ~20–30 MHz | 8 bit | via a second, slow PWM: keep it at maximum | ~0.7–1 mA per LED | **strip on sale** | prototype |
| SK9822-2020 | 4.7 kHz | 30 MHz | 8 bit | current-based (good) | similar | a few strips | borderline PWM |
| HD107S-2020 | ~26–27 kHz | 40 MHz | 8 bit | constant current | ~0 per datasheet | 4–5 mm strips listed, price on request | **version 2**, or prototype if the quote is reasonable |
| HD108 | 27–28 kHz | 32–40 MHz | **16 bit** | 5 bits per channel | ~0 per datasheet | 5050 strips; 2020 announced | to be tried |
| WS2812 / SK6812 (including "side fire") | ~0.4–1 kHz | 0.8 Mbit/s | 8 bit | — | ~1 mA | many | **no** |

The concrete choice:

- **Prototype (now):** a **1 m test piece at 144 LEDs/m** (the 5 mm APA102-2020 in the table below) to judge the
  density, the fold at the tip, operation at 3.7 V and the idle draw; at the same time ask hd107s-led.com for a
  quote on 5 m of HD107S-2020. For the complete dapo: **5 m of HD107S-2020** if the price is reasonable, otherwise
  **5 m of APA102-2020 at 60 LEDs/m** (256 LEDs, less dense images). With APA102s the firmware leaves global
  brightness at 31 and only adjusts the colours: their "global" is a second PWM at a few hundred hertz, which would
  be visible while spinning.
- **Version 2 (the nicest):** spokes on a **custom flex circuit** with LEDs on both faces (section 2.10) and
  **HD107S-2020** chips (~€0.25 each in packs of 500) or **HD108** if you can find it in 2020. Advantages: 27 kHz PWM, constant-current
  global brightness (clean fades), almost no draw when off, tip turn already in the circuit, the same pitch on all
  faces, and the option to offset the spokes for POV.
- **Diffusion:** it's set by the fabric, not by the strip. A "more diffused" strip (COB, side fire) uses slow
  one-wire chips: worse for motion. Better to use sharp, fast LEDs and soften the light with the distance from the
  fabric (section 4.6). There's a trade-off: more diffusion = softer glow but less sharp POV pixels.
  You choose with the samples.

**To be verified on the bench:** the HD107S and HD108 are specified for 4.5–5.5 V. At 3.3–4.2 V they need to be
tested (section 8): if they don't work well, stay with the APA102s or move to 5 V with the boost converter.

**Is there a single LED that lights both faces?** Not one that is addressable and fast:

- A normal SMD LED emits from one side only, over about 120°.
- **COB filaments** (the "filament" of fake incandescent bulbs) glow all round, but each filament has one colour and
  lights up all at once: no pixels, so no images.
- **Addressable "360°" neon** has two rows of LEDs inside, one per side, in a 20 mm silicone tube, with one chip
  every 3 LEDs and slow one-wire protocols: too thick, too slow, pixels too coarse.
- **RGBIC strips** control segments of several LEDs, not single LEDs.

Even the "360°" products put LEDs on two sides. For us that means **one strip per spoke, folded at the tip**
(section 2.4) or, in version 2, a flex circuit with LEDs on both faces (section 2.10).

**What's on sale (2 December 2026):**

| Strip | Chip | Width | LEDs/m | Price |
|---|---|---|---|---|
| Superlightingled APA102-2020-60W4 | APA102 | 4 mm | 60 | $19.98 per metre, **sold out** at the time of writing; transparent IP67 heat-shrink +$1 |
| Superlightingled APA102-2020-200W5 | APA102-2020, 27 kHz PWM declared | 5 mm | 120 / 144 / 200 | $50.98 per metre at 200 LEDs/m (the other densities are not priced) |
| hd107s-led.com, HD107S-2020 tapes | HD107S | 4 mm / 5 mm | 60 / 200 | on request |
| HD107S-2020 loose chips (Superlightingled) | HD107S | — | — | $134.98 per 500, for version 2 |

**How much strip for a whole dapo.** The length is set by the shape, not by the density: each spoke runs from 4.8
to 32.2 cm from the centre, 27.4 cm per face, so 8 spokes × 2 faces × 27.4 cm = **4.4 m**, plus a little for the
folds. Buy **5 m**, and 1 m first for the tests.

**How dense.** Density changes the number of LEDs, the update rate and, with APA102s, the idle draw:

| LEDs/m | LEDs per face per spoke | LEDs in total | Updates per second (16 MHz) | Idle draw with APA102 |
|---|---|---|---|---|
| 60 | 16 | 256 | ~1,900 | ~0.2 A |
| 100 | 27 | 432 | ~1,150 | ~0.3–0.4 A |
| 144 | 39 | 624 | ~800 | ~0.4–0.6 A |
| 200 | 54 | 864 | ~580 | ~0.6–0.9 A |

At 60 LEDs/m the APA102s are fine. Dense spokes only make sense with **HD107S**, whose idle draw is close to zero
according to the datasheet (to be measured): with 2 × 600 mAh, 864 APA102s would cut the runtime by more than half
just by staying on in the dark. The runtime itself is set by the firmware's current cap (section 2.5), not by the number of
LEDs: more LEDs share the same budget.

### 2.4 LEDs on two faces: how it works and how much they draw

Each spoke is **one strip folded at the tip**: centre → tip on face A, a gentle U-turn, tip → centre on face B with
the LEDs facing the other way, then on to the next spoke. That way the dapo has **8 pieces** (not 16), **a single
chain** and two signal wires. Two strips glued back to back and joined at the tip by four short wires also work
(section 2.8), at the cost of 16 pieces and eight joints per spoke. In version 2 the spoke is a flex circuit with
LEDs on both faces (section 2.10).

**Controlling the faces separately costs nothing:** every LED has its own address, so the firmware can show the
same colour on the two twin LEDs (the normal setting) or do different things on the two faces. For example POV text
that's readable from both sides, or one colour for the face pointing up and another for the face pointing down.
You decide from the app, not with the wiring.

**Do they draw twice as much?** It depends on how you set the budget:

- Each LED draws in proportion to how bright it is. Twice the LEDs at the **same brightness** = twice the current.
  The light from one face doesn't reach the other.
- The firmware, however, has a **total current cap** (for example 1 A). With both faces under the same cap, each
  LED works at half. The eye isn't linear: half the light looks like about **70%**. In practice the dapo lasts the
  same and each face looks a bit less bright. Or you keep the brightness and accept half the runtime. It's a slider
  in the app.
- "**Audience mode**" trick: the IMU knows which face is pointing down (towards whoever is watching when you spin it
  above your head) and can give it more of the budget.
- **The idle draw really does double:** an APA102 that's on but black draws about 0.7–1 mA. With 256 LEDs that's
  about **0.2 A even with the LEDs dark**, i.e. a 1.2 Ah battery goes flat in 6 hours without making any light.
  That's why the LED rail has a **MOSFET switch** that cuts it completely. The HD107S/HD108 claim almost zero static
  draw: one more reason for version 2 (to be measured). With 624 APA102s (144 LEDs/m) the idle draw would be
  0.4–0.6 A: dense spokes need HD107S (section 2.3).
- The data doubles too: with 256 LEDs and a 16 MHz clock you still get about 1,900 updates per second, more than
  enough.

### 2.5 The battery: how big, which one, where

**How much current you need.** At full white a 2020 LED draws about 20 mA (the 4 mm APA102-2020 strips are rated at
6 W/m at 5 V with 60 LEDs/m). 256 LEDs at full white would draw 5.1 A: impossible and pointless, because the fabric
diffuses the light and at night much less is enough. The firmware limits the average current and keeps track of how
much it's using.

**Estimated runtime** with 2 × 600 mAh (about 1 Ah usable):

| Use | Average load (% of full white) | APA102 (+0.21 A idle) | Runtime | HD107S (idle ~0) | Runtime |
|---|---|---|---|---|---|
| Night, soft effects | 3% | 0.36 A | ~2.8 h | 0.16 A | ~6 h |
| Normal, reactive | 8% | 0.62 A | ~1.6 h | 0.42 A | ~2.4 h |
| Show, full colours | 20% | 1.23 A | ~0.8 h | 1.03 A | ~1 h |

"Show" is at the limit of the continuous discharge of two ordinary cells (1C = 1.2 A): for that use you need 2C cells
or 2 × 1000 mAh. In the firmware the current cap is set for the battery you've fitted.

**Which battery.** **Single-cell (3.7 V) LiPo cells with a protection circuit (PCM)** from a manufacturer that
provides datasheets and UN 38.3 transport tests (Jauch, EEMB, PKCELL and similar). Example:
**Jauch LP503040JH+PCM, 600 mAh, 42 × 30.5 × 5.4 mm**, about €7.70 at DigiKey (€6 from 25 pieces).
No unprotected RC-hobby LiPos: in an object that gets thrown and squashed, protection is mandatory.

**Why two cells and not one big one.** The centre must stay free for the finger, so the battery sits off-axis.
A single cell would need a useless counterweight on the other side. Two identical cells facing each other balance
themselves, and in parallel they double the capacity and the available current.

**How big at most.** Up to 2 × 1000 mAh (about 20 g and 50 × 34 × 6 mm each) the weight stays acceptable.
Before buying, **test with coins**: a €1 coin weighs 7.5 g, a €2 coin 8.5 g. Fix 12 g or 20 g per side in the
valleys of dapo P2 and feel how the spin and the throw change.

**Balance.** The centre of mass must stay within about 1 mm of the centre. With a 300 g dapo that means at most
30 g·cm of imbalance: 3 extra grams 10 cm from the centre are already noticeable. The batteries balance each other,
the XIAO and the power board (3–5 g each) face each other, and any difference is corrected with a washer. Final test:
rest the finished dapo by its centre on a pencil eraser: it must stay level.

**Rules for the parallel connection:** same cells, same batch, and **charge both to the same voltage** (difference
below 0.05 V) before connecting them together. Never connect a charged cell to a flat one.

**Charging.** The XIAO's charger gives 50 mA (100 mA by setting a pin): 1200 mAh would take 12–24 hours. You need a
**dedicated 500 mA charger** (MCP73831 chip) with its own USB-C socket: about 2.5–3 hours. For the prototype a
ready-made module is fine (for example the SparkFun LiPo Charger Basic, about $10); in version 2 the same chip sits on
the hub board. The XIAO's USB-C stays for programming over a cable (rarely needed by now, because the firmware
updates from the browser).

**Battery safety:**

- Each cell in its own semi-rigid case (3D-printed TPU) with a thin layer of padding. **Never sew near a cell**,
  never put a needle or pin in the battery area.
- No charging inside a closed bag or under a cushion; charge on a non-flammable surface.
- If a cell swells, replace it. For long periods of non-use, leave it half charged.
- Double electrical protection: a PCM in each cell, a PTC fuse on the board, a current limit and low-voltage cut-off
  in the firmware.

### 2.6 Switching on without an external button

A button on the dapo would get pressed by accident during tricks. So **no external button**:

| State | What happens | Draw |
|---|---|---|
| **Off** | XIAO in System OFF; the IMU stays awake in low-power mode and watches for movement | tens of µA: months on standby |
| **Awake** | after the right movement: Bluetooth on, LEDs still off | ~10 mA |
| **On** | LEDs on, reactive effects | depends on the effects |
| **Transport** | batteries disconnected at the plug in the pocket | zero |

- **Switching on:** the XIAO Sense's IMU has an interrupt pin (INT1) that wakes the processor, for example with a
  double tap. The firmware then asks for a confirmation, for example one spin on the finger or two more taps. If it
  doesn't arrive within 10 s it goes back to sleep, so the dapo doesn't switch on while being shaken in a backpack.
- **Switching off:** from the app, or automatically if it stays still for a time you choose (for example 3 minutes),
  or with a gesture (face down on the table for 5 s). In "show mode" the gesture is disabled: it only switches off
  from the app or after inactivity.
- **Transport switch:** for flights, shipping and long periods, just unplug the battery connector inside the central
  pocket. In version 2 it becomes a small hidden slide switch driving a MOSFET.
- The XIAO's tiny reset button stays inside the pocket, in a case. Even if it got pressed, the dapo restarts in a
  second: it doesn't switch off.

### 2.7 Circuit diagram of the hub board

The complete diagram is on the next page (rotated in the PDF so it reads larger). The components:

| Ref. | Component | Notes |
|---|---|---|
| J1, J2 | 2-pin JST-PH connectors | one per battery; unplugging them switches everything off |
| F1 | PTC 1812, 1.5 A hold | protects the wires from a short in a spoke |
| U3 | MCP73831 charger with USB-C | R_PROG 2 kΩ = 500 mA; ready-made module in the prototype |
| Q1 | AO3401A (P-MOSFET, SOT-23) | LED rail switch |
| Q2 | BSS138 (N-MOSFET, SOT-23) | drives Q1 from the XIAO's D1 pin |
| R1, R3 | 100 kΩ | keep everything off while the XIAO sleeps |
| R2, C1 | 10 kΩ and 470 nF | soft start in ~4 ms: no surge to trip the protection |
| C2, C3 | 470 µF low-ESR electrolytic (6.3 V) + 10 µF ceramic | reserve for LED current peaks |
| U1, U2 | SN74LV1T34 (SOT-23-5) + 100 nF each | clock and data level shifters |
| R4, R5 | 33 Ω | in series with the outputs to spoke 1 |

**XIAO pins:** D8 (SCK) = clock, D10 (MOSI) = data, D1 = LED enable. The battery voltage is read through the XIAO's
internal divider. The IMU is already inside the XIAO.

For the prototype the board is built on perfboard. The SOT-23 parts are easy to solder onto **SOT-23 → 2.54 mm pitch
adapters** (a few euros): it's the easiest way if you've never soldered SMD parts.

![Circuit diagram of the hub board](img/en/fig-schema.svg)

### 2.8 Wiring and soldering

![Layout of the centre of the dapo](img/en/fig-hub.svg)

**The chain.** It starts at the level shifters next to the XIAO, enters spoke 1 on face A, comes back on face B,
hops to spoke 2 with two short wires (clock and data), and so on up to spoke 8, which ends again next to the XIAO.
Power, instead, reaches each spoke from a **ring** of two wires (VLED and GND) around the centre: that way no spoke
has to carry the current of the others.

**The distances** (from the centre):

| Zone | Radius | What's there |
|---|---|---|
| Finger | 0–3.3 cm | nothing at all |
| Ring | 3.8 and 4.2 cm | VLED and GND, 24 AWG silicone wire |
| Data hops | ~4.5 cm | pairs of 30 AWG wires between one spoke and the next |
| Electronics | 5.6–10 cm | in the valleys: battery A at 22.5°, XIAO at 112.5°, battery B at 202.5°, power board at 292.5° |
| LEDs | 5.6–30.6 cm | 16 LEDs per face, 16.7 mm pitch; the strip runs from 4.8 to 31.4 cm |
| Edge | 33.5 cm | seam: at least 2 cm free beyond the end of the strip |

![Detail of a double-sided spoke](img/en/fig-raggio.svg)

**Wires and colours** (always use stranded silicone wire: soft and heat resistant):

| Connection | Gauge | Colour |
|---|---|---|
| Batteries → power board | 22 AWG | red / black |
| VLED and GND ring | 24 AWG | red / black |
| Ring → each spoke | 26 AWG | red / black |
| Clock and data, hops between spokes, tip turn | 30 AWG | yellow (clock) / green (data) |
| XIAO ↔ power board | 28–30 AWG | red, black, blue (LED_EN) |

**Soldering kit:** temperature-controlled soldering iron with a fine tip (conical or 1 mm chisel), 0.5 mm flux-core
solder (leaded solder is easier to learn with: work with the window open and wash your hands), flux pen, tweezers,
"helping hands" with a magnifier, multimeter, bench power supply with current limit (the most useful tool for testing
LEDs without burning them), heat gun or hobby hot-air tool.

**Building a spoke, step by step:**

1. **Cut** two pieces of 16 LEDs (26.7 cm) on the cut lines, through the middle of the pads. Mark with a bit of tape
   which will be A and which B, and check the printed **arrows**: they show the data direction.
2. **Test the pieces before soldering** anything: bench supply at 3.7 V with a 0.3 A limit and the LED test sketch
   on the XIAO. A faulty LED is found now, not after sewing.
3. **Tin** the pads and the wires: a touch of flux, a little solder. Strip the wires by 1.5–2 mm, twist and tin them.
4. **Solder the centre-side wires:** four wires of about 8 cm on the input of strip A (5V, CI, DI, GND) and four on
   the output of strip B (5V, CO, DO, GND). Each joint takes at most 2–3 seconds: the 2020 LED datasheet sets
   5 seconds as the limit beyond which the LED gets damaged. If it doesn't work, let it cool and try again.
5. **Solder the tip turn:** four ~15 mm wires from the output of A (5V, CO, DO, GND) to the input of B (5V, CI,
   DI, GND).
6. **Check** with a magnifier and a multimeter that there are no bridges between neighbouring pads. **Test the pair**
   (32 LEDs).
7. **Stick** the strips back to back with their own double-sided tape, LEDs aligned. Bend the tip turn gently,
   never into a sharp crease.
8. **Strain relief:** a drop of flexible glue (for example E6000 or neutral-cure silicone) over the joints, with the
   wires laid along the strip; when it's dry, clear heat-shrink over both ends. Heat with moderate hot air, from a
   distance.
9. **Test again** and write the spoke number on the heat-shrink.

**Variant: one strip folded at the tip.** Cut a single piece of 32 LEDs (53.3 cm at 60 LEDs/m). Solder only the
centre-side wires (input at one end, output at the other), test it, then fold it at the bare section between LEDs
16 and 17 into a gentle U, **LEDs facing outwards**, never a sharp crease: a radius of 2–3 mm takes about 1 cm of
strip. Hold the fold with a drop of flexible glue and clear heat-shrink. No wires at the tip: eight fewer joints per
spoke. The returning LEDs end up slightly offset from those on face A, which doesn't matter.

**Assembling the centre:**

1. Build the power board and test it **without LEDs**: with D1 low VLED must be 0 V, with D1 high it must reach VBAT
   within a few milliseconds.
2. Connect the VLED/GND ring and **just one spoke**. Test it. Add the spokes one at a time: if something stops
   working you know straight away where.
3. The data hops between spokes are pairs of twisted 30 AWG wires: short and away from the battery wires.
4. Always leave a **service loop** (1–2 cm of extra wire) at every connection: when the dapo bends, the loop takes
   the pull, not the joint.
5. Durability test before sewing: bend each spoke 200 times by hand over a wide radius and repeat the test.

### 2.9 Water and wiring

Before a session the dapo is often sprayed with water: damp fabric grips better for the tricks. That's light rain,
not immersion, so **every part is sealed on its own** instead of trusting a single bag:

- **Strips:** a silicone-coated (IP65) or clear heat-shrink (IP67) version, or clear heat-shrink added over the spoke.
- **Joints:** adhesive-lined heat-shrink plus a drop of neutral-cure silicone.
- **Hub:** conformal coating on the board, a TPU case with a gasket, the batteries in a sealed pouch; the USB-C socket
  stays inside the case, under the lid, and you charge only with the dapo dry.
- **Shell:** the waterproof stretch shell (section 4.6) keeps the inside dry, but it's the second barrier, not the
  only one: water gets in through the needle holes of its seams and through the lid.
- **Drying:** after a session, leave the dapo flat with the lid open if the inside got damp.

**No conductive thread for power and data.** Stainless conductive thread is 10–16 Ω per foot (33–52 Ω/m) and is
meant for components drawing less than 50–100 mA. Our LEDs draw up to 1 A in total and the clock runs at several
MHz: you would lose voltage and data. It's also bare, so with the spray two neighbouring threads short. Use
stranded silicone wire (section 2.8) laid in a **zigzag**, so it stretches with the fabric instead of pulling on the
joints. Conductive thread can be useful later for touch zones sewn into the fabric, keeping in mind that water
disturbs them.

### 2.10 Version 2: spokes on a double-sided flex circuit

The aim: eight spokes and one hub board **already assembled**, with nothing to solder.

- **One flex circuit per spoke**, about 30 × 0.5 cm, with HD107S-2020 LEDs on **both faces** at the same positions,
  at about 144 LEDs/m. The chain goes towards the tip on face A and comes back on face B, so the faces stay
  independent; the turn at the tip is made by the copper, with no fold.
- **Not one star-shaped circuit:** JLCPCB makes flex circuits up to 234 × 490 mm and doesn't make rigid-flex yet; a
  67 cm star doesn't fit, a spoke does. A broken spoke is also replaced on its own.
- **Plug-in connections:** each spoke ends in a tail with a stiffener that goes into an FPC connector on the hub
  board; the XIAO sits on sockets, the batteries on JST connectors. Only the waterproof coating is left to do.
- **Flex design rules:** components away from the parts that bend or twist (here: LEDs yes, tail no), and the traces
  on the two faces staggered, not stacked.
- **To confirm with the quote:** assembly on both faces of a flex circuit (JLCPCB declares it for boards in
  general), and the HD107S in the assembler's parts catalogue; otherwise you send your own chips, or ask an LED
  strip factory, which already makes double-sided strips.
- **For POV:** stagger the spokes radially (section 3).

Stretchable circuits are the step after that: research prototypes with flexible strips wound in a helix around an
elastic cord have stretched by more than 100% before breaking and survived more than 3,000 cycles at 30%, and IMEC
has embedded an LED matrix with serpentine copper tracks in silicone into a textile. Not needed now, because the
spokes slide in their channels and the vertical pinch doesn't fold them.

## 3. Images in motion (POV)

![How POV works](img/en/fig-pov.svg)

When the dapo spins, every spoke passes over every point of the circle. If the firmware knows the angle of each spoke
at every instant, it can light the LEDs with the colour of the "pixel" they're passing over: the eye merges the
trails and sees a still or animated image. This is persistence of vision (POV), the same as pixel poi.

**Why the dapo is a good fit:** with **8 spokes** every point is redrawn 8 times per turn. At 3 turns per second that's
24 redraws per second, like a two-blade POV fan spinning at 12 turns/s. With a single spoke it would flicker a lot.

**What's needed, and where we are:**

| Requirement | Value | Status |
|---|---|---|
| High PWM | ≥ 19 kHz | APA102 yes; HD107S/HD108 better |
| LED updates | 500–2,000 per second | with 256 LEDs at 16 MHz about 1,900/s (HD108 about half) |
| Real-time angle | gyroscope read and integrated at 1 kHz or more | today the firmware reads at 416 Hz: it goes up to 1.66 kHz |
| Maximum speed | the gyroscope reaches ±2000 °/s = **5.5 turns/s** | **to be measured**: how fast does your dapo really spin? |
| Absolute reference | in vertical (wheel) spins, gravity; in horizontal spins you need a magnetometer | without a magnetometer the image rotates slowly: fine for mandalas, spirals, rings |

**Resolution.** With 16 LEDs per spoke the image has 16 rings, 16.7 mm wide. With 2° angular steps the "pixels"
towards the edge are about 1 × 1.7 cm. Enough for shapes, symbols, short words and abstract animations, not for
photographs. To double the rings you can **offset the even spokes by half a pitch** (8 mm): 32 rings, but each ring
is redrawn 4 times per turn instead of 8. It's a choice to make **before sewing**, trying it in the simulator (next
step, section 8).

With denser spokes (section 2.3) the rings multiply: at 144 LEDs/m there are 39 rings about 7 mm wide, and at 3
turns per second about 800 updates per second give about 266 columns per turn, so the pixels at the edge are almost
square (about 7 × 7.5 mm).

**Compared with pixel poi.** The Ignis Pixel Tech 80 HD poi has 80 pixels (160 LEDs, two per pixel, one per side)
over 17 cm and draws 3,000 rows per second. Where each wins:

| | Ignis Tech 80 HD (poi) | Dapo at 144 LEDs/m |
|---|---|---|
| Pixels per line | 80 over 17 cm (~2 mm) | 39 over 27 cm (~7 mm) |
| Lines drawing | 1 | 8 spokes |
| Redraws of each point | 1 per turn | 8 per turn, ~24 per second at 3 turns/s |
| Image area | a 17 cm band | the whole disc, except the central hole |
| In front of the LEDs | clear plastic | fabric and diffuser |

The dapo wins on **stability** (live, a poi image flickers and looks best on camera; the dapo's is redrawn almost
like video), **brightness** and **area**. The poi wins on **sharpness**: denser pixels, and no fabric softening them.
To close the gap:

1. **Staggered spokes:** each spoke shifted by 1/8 of the pitch from the previous one; over a turn the eight spokes
   fill the gaps between pixels, and in theory the resolution along the radius becomes 8 times finer. In practice
   the limits are the size of the LED (2 mm) and the blur of the fabric.
2. **Less diffusion over the spokes:** a thinner diffuser, or none; decided with the samples.
3. **Faster clock:** the HD107S reach 40 MHz, about 2,000 updates per second with 624 LEDs.
4. **200 LEDs/m**, if the samples show it's worth it.

**Honest limits:**

- The image reads well face on: when you spin the dapo as a wheel towards the audience, or from below when it spins
  above your head. Edge on, it gets squashed.
- Each LED covers a small part of the circle, so the image is much darker than a steadily lit LED. POV is an evening
  or darkness effect.
- The fabric deforms: towards the tips the image wobbles a little. That's part of the charm.
- During throws with odd rotations there's no stable plane of rotation: normal effects are used there, and POV
  resumes when the spin settles.
- With independent faces, text can be shown **readable from both sides** (mirrored on the back).

**Recommended development sequence:** first measure real spins with the current firmware and the Dapo Lab (turns per
second, wobble); then add a **persistence simulation** and an image → polar coordinates converter to the simulator;
then the fast LED driver in the firmware; last, if needed, the magnetometer (an external sensor costing €1–3).

## 4. Sewing the dapo from scratch

You've never sewn: that's absolutely fine. The dapo is a simple shape with straight seams. The real difficulty is the
lycra, which slips and stretches, and the corners (8 tips and 8 valleys). You can learn it in an afternoon, making
your mistakes on cheap fabric.

### 4.1 Tools and materials

**Sewing machine.** You need a machine with a **zigzag stitch** (almost all have one). Options: borrow one, use one at
a makerspace or a tailoring workshop, or buy a basic one (roughly €130–250 new, €50–100 used). You don't need a serger
(overlock). Sewing by hand is possible, but slow.

| Tool | Notes | Approximate cost |
|---|---|---|
| **Stretch 75/11** needles (or jersey 80/12) | ordinary needles skip stitches on lycra | €4–6 |
| All-purpose polyester thread | not cotton: it snaps when the lycra stretches | €3–5 per spool |
| Sewing clips (~30) | better than pins on lycra | €6–10 |
| 45 mm rotary cutter + mat + ruler | accurate cutting without moving the fabric | €35–60 |
| or fabric scissors | to be used **only** on fabric | €15–25 |
| Tailor's chalk or erasable marker | for marking on the wrong side | €3–5 |
| Pattern paper or brown kraft paper | for the pattern | €5–10 |
| Tape measure, set square, string and a pushpin | the string and pushpin work as a compass | — |
| Point turner (or a bamboo skewer) | to push the tips out neatly | €3 |
| Seam ripper | you'll use it, that's normal | €2 |
| Snap pliers and plastic snaps | for the lid of the LED version | €15–20 |

**Fabrics:**

| Material | What it's for | How much |
|---|---|---|
| **Lycra** (polyamide or polyester + elastane, 180–220 g/m², 150 cm wide) | the two faces of P1 and P2; light-coloured and opaque over the LEDs | 1 m = 2 layers |
| **Very stretchy lycra** (nylon + elastane 80/20, the kind used for swimwear), light-coloured | the two outer skins of the LED version: the layer you pinch | 1 m = 2 skins |
| **Waterproof stretch fabric**, white (stretch PU, or PUL with elastane) | the inner shell of the LED version: keeps the inside dry and is smooth, so the skins slide over it | 1 m |
| Seam-sealing tape for PU fabrics | the seams of the shell | 3 m |
| Sublimation-printed lycra with your own graphics | decorated faces (on a white base the light shines through) | about €23/m |
| White power mesh (stretch net) | the "core" of the LED version, with the channels | 0.8 m |
| Thin polyester batting (80 g/m²) or 2–3 mm 3D spacer mesh | light diffuser, inside the shell (it stays dry) | 1 m |
| Lightweight tape or white bias tape, 2 cm | the spoke channels | 10 m |
| Fold-over elastic, 1.5–2 cm | binding for the central hole | 1 m |

A tip for the shop: ask for "matte lycra for dance or costumes", and for the first prototype take the cheapest
colour. Each layer is cut from a 70 × 70 cm square, so 1 m of 150 cm wide fabric gives two layers side by side.

### 4.2 The pattern

![Pattern geometry](img/en/fig-cartamodello.svg)

The dapo is the union of **two identical squares rotated by 45°** around the same centre. For 67 cm tip to tip:

| Measurement (seam line) | Value |
|---|---|
| Tip-to-tip distance | 67 cm (tips 33.5 cm from the centre) |
| Side of each square | 47.4 cm |
| Distance of the valleys from the centre | 25.6 cm |
| Edge between a tip and a valley | 13.9 cm |
| Seam allowance | 1 cm (already included in the printable pattern) |

**Method A, the simplest: compass and ruler.**

1. On a sheet of kraft paper at least 72 × 72 cm, mark the centre and draw two perpendicular lines, then the two
   45° diagonals. You now have 8 directions.
2. With a string tied to a pencil and fixed at the centre with a pushpin, mark a point **33.5 cm** from the centre on
   each of the 8 lines: these are the tips.
3. Join each tip to the one **two places away** (1→3→5→7→1 and 2→4→6→8→2). You get two overlapping squares: their
   outer outline is the seam line.
4. Draw a second line **1 cm further out**, parallel to each edge: this is the cutting line. At the tips the two
   parallels meet a little beyond the tip: that's fine.
5. Cut along the outer line. Write on the pattern "67 cm, 1 cm allowance included".

**Method B: print the quarter at 1:1 scale** from appendix D (4 A4 sheets). Print at **100%, "actual size"**, check
the 5 cm square with a ruler, join the sheets with tape on the marks and cut out.
Then trace the quarter four times on a large sheet, rotating it by 90° around the centre, or fold the fabric in four
and lay the red lines on the folds (quick, but less accurate on lycra).

### 4.3 Before you start: ten minutes of tests on scraps

1. Fit a **new stretch needle** and polyester thread on top and in the bobbin.
2. Set a **narrow zigzag**: width 0.8–1.5 mm, length 2–2.5 mm.
3. On two overlapping scraps of lycra, sew a straight seam 1 cm from the edge. Try turning a corner:
   needle down, lift the presser foot, turn the fabric, lower the presser foot, carry on.
4. **Pull the seam** firmly: the thread must not snap. If it snaps, widen the zigzag or reduce the top thread
   tension.
5. If the thread loops or puckers, adjust the tension (usually between 3 and 5) and try again until the top and the
   underside are clean.
6. Golden rule: **don't pull the fabric**. Guide it and let the machine feed it. If it ripples, reduce the presser
   foot pressure or put a sheet of tissue paper underneath and tear it away afterwards.

### 4.4 Prototype P1: a plain two-layer dapo

Time for a beginner: 2–4 hours. It's for learning the "bag" technique (sew it inside out, then turn it right side
out), the same for every version.

![The four moves of the bag method](img/en/fig-cucitura.svg)

**Cutting**

1. Lay the lycra on a large table or on the floor, **without stretching it**. The right side is the nicer side.
2. Place the pattern on the wrong side and hold it down with weights (cans, books), not pins. Trace the outline with
   chalk.
3. Cut with the rotary cutter on the mat, or with scissors in long strokes, without lifting the fabric.
4. Cut the second layer **with the pattern facing the same way**: mark on the wrong side, with an arrow, the
   direction in which the fabric stretches the most.

**Sewing**

1. Put the two layers **right sides together**, tips aligned. A clip on every tip and every valley, then one or two
   per edge.
2. On an edge between a tip and a valley, mark the **turning opening**: two chalk notches about 10 cm apart.
3. Start at one notch: two or three stitches forwards and backwards to lock the thread, then sew **1 cm from the
   edge**. Use the 1 cm guide on the machine's needle plate.
4. **At the tips:** stop exactly where the two 1 cm lines cross, needle down, lift the presser foot, turn the fabric
   by 90°, lower the presser foot, carry on.
5. **At the valleys:** the same move, but turn by 45° the other way.
6. Reach the other notch and lock the thread with two or three stitches forwards and backwards. Remove the clips.

**Finishing and turning**

1. **Tips:** cut off the corner diagonally, 2–3 mm from the seam. Less fabric = a sharper tip.
2. **Valleys:** make a small snip in the allowance towards the pivot point, up to **2 mm** from the seam. Don't cut
   the seam!
3. Trim all the allowance to about 6 mm, except at the opening.
4. **Turn** the dapo right side out through the opening, one tip at a time. Push the tips out with the point turner,
   gently: lycra punctures easily.
5. Roll the edge between your fingers until the seam sits exactly on the edge. Fold the allowances of the opening
   inwards and close it with a clip.
6. **Topstitching:** sew all around the edge at 4–5 mm, turning at the tips and valleys as before. It closes the
   opening and makes the edge flat and neat.
7. Spin it! Note down what you would change (weight, stiffness, tips).

### 4.5 Prototype P2: four layers, test weights, lid

Goal: feel the weight and balance of the LED version **before** having the electronics, and try out the central lid.

1. **Inner layers.** Cut two more layers (lycra or thin batting; the batting 1.5 cm smaller at the edge).
   Stack from the bottom: inner layers, face A right side up, face B right side down. Sew as in P1, catching all the
   layers. Before turning, trim the inner layers very close to the seam to reduce bulk. When you turn it, the inner
   layers end up between the faces.
   **Skin test:** if you can, make the faces from the very stretchy lycra and the two inner layers from the
   waterproof stretch fabric. Try the vertical pinch: you must be able to grab the face alone. If your fingers also
   catch the inner layers, the face is too tight, or the inner layer too rough.
2. **Hole and lid** (here it replaces the opening in the edge, so there's no opening on the perimeter):
   - On face B, **before assembling**, cut a circle of **10.8 cm** radius in the centre and bind the edge with
     **fold-over elastic**: it folds over the edge and is sewn with zigzag, stretching it just slightly.
     It's the easiest way to finish a curve.
   - Assemble, sew the whole perimeter without breaks and **turn the dapo through the hole**.
   - The **lid** is a double disc: two lycra circles of 13.8 cm radius, right sides together, sewn at 1 cm leaving
     6 cm open. Cut small V notches in the allowance along the curve, turn, topstitch the edge.
     It becomes a 12.8 cm disc that covers the hole with a 2 cm overlap.
   - **Snaps:** eight, 11.8 cm from the centre, in the directions of the valleys. Behind each snap put a small square
     of non-stretch fabric, otherwise the lycra tears.
3. **Test weights.** In the four alternate valleys, under the lid, fix with masking tape: 12 g per side where the
   batteries will go (20 g for the 2 × 1000 mAh option), 4–5 g for the XIAO and for the power board.
   Test spins, throws, catches. Try the plain P1 dapo too, for comparison.
4. If you want to record real data, use the temporary XIAO and battery mount in the same positions, and the Dapo Lab.

### 4.6 Prototypes P3 and P4: the LED version

![Cross-section of the layers of the LED version](img/en/fig-strati.svg)

**The layers, from the outside of face A to the outside of face B:** skin A (very stretchy light lycra), shell A
(waterproof stretch fabric, smooth side out), diffuser (thin batting, with a central hole of 11 cm radius), **core**
(white power mesh with the channels and pockets), diffuser, shell B, skin B (shell B and skin B with the hole and the
lid).

**Why the skins are free.** In the vertical pinch your fingers grab only the outer, stretchiest layer and twist it,
without taking the inner ones. So the skins are joined to the rest **only by the edge seam** and, on face B, by the
binding of the hole: no quilting goes through them. That way the pinch stretches and twists the skin without moving
the spokes, and the water spray for grip wets the skins while the shell keeps the inside dry.

**Two ways to build it**, to be tried with P2:

- **(a) Everything in one edge seam** (the bag method, below). Simple; the shell's weak point is its edge seam.
- **(b) A sealed pillow plus a cover:** shells, diffusers and core make a pillow with taped seams; the two skins with
  the piping make a cover around it, held at the centre by the lid snaps. The shell stays sealed better, and the
  skins become replaceable and washable.

**First: the diffusion samples.** On a scrap, put a lit LED strip under these combinations and photograph them lit,
in the dark, still and moving: (a) lycra only; (b) lycra + 80 g/m² batting; (c) lycra + 3 mm 3D mesh; (d) two layers
of lycra; (e) the best one with the shell fabric added; (f) the best one with the skin wet. Choose the glow you like
best, keeping in mind the trade-off with POV.

**The core with the channels (P3 with 2 spokes, P4 with 8):**

1. Cut the power mesh core with the same pattern as the faces.
2. With the erasable marker, mark the centre, the 8 spokes (from the centre towards the tips), the 4 pockets in the
   alternate valleys, and the start (4.8 cm) and end (32.2 cm) points of the channels.
3. **Channels:** on each spoke, sew a 2 cm white tape with two parallel straight seams 5 mm either side of the line
   (a 10 mm wide channel), on the same side of the core where the pockets will go. Close the tip end with a short seam
   across it. Leave **the centre end open**: that's where you'll slide the spoke in.
4. **Pockets:** four lycra rectangles sewn on three sides, open towards the centre, as big as the cases.

**Assembly** (still the bag method, but you turn it through the central hole):

1. Face B: hole and fold-over elastic binding as in P2.
2. Stack from the bottom: shell B, diffuser B, core (pocket side down), diffuser A, shell A, skin A right side up,
   skin B right side down. Shell B has the same central hole as skin B. The diffusers are 1.5 cm smaller at the
   edge: the seam only catches the skins, the shells and the core.
3. Sew the whole perimeter at 1 cm, trim, cut the tips and snip the valleys as in P1.
4. Turn it through the hole. Now the order, starting from face A, is: skin A, shell A, diffuser A, core, diffuser B,
   shell B, skin B. The pockets and the channel openings face the hole. Join the edge of the hole in shell B to the
   binding of skin B with a few hand stitches.
5. Topstitch the edge at 4–5 mm. **No quilting:** the skins must stay free for the pinch, and every seam through the
   shell lets water in.
6. **Only now the electronics:** through the hole, slide each spoke into its channel, fix the centre end to the core
   with two hand stitches around the wires (never through them), put the batteries, XIAO and power board in the
   pockets, connect, test, close the lid. The tip of the spoke stays free to slide: the lycra stretches, the strip
   doesn't.

The advantage of this order: the electronics never go under the needle, and they can always be taken out for repair.

### 4.7 Common mistakes and fixes

| Problem | Likely cause | Fix |
|---|---|---|
| Skipped stitches | wrong or worn needle | new stretch needle |
| Wavy seam | fabric pulled, presser foot pressing too hard | don't pull; less pressure; tissue paper underneath |
| The thread snaps when you stretch the seam | straight stitch or zigzag too narrow | wider zigzag; polyester thread |
| Rounded tips | too much allowance in the tip | trim it closer; one stitch across the tip |
| Puckered valleys | snip not deep enough | snip up to 2 mm from the seam |
| Layers slipping | too few clips | more clips; baste by hand with long stitches |
| A punctured tip | point turner used with force | mend by hand with small stitches from the wrong side |

## 5. Nice to hold

- **The centre is sacred:** nothing rigid within 5.5 cm, only soft wires between 3.3 and 5.5 cm. The finger must
  feel only fabric, on both faces (on side B it touches the centre of the lid, which is smooth).
- **Soft cases:** 3D-printed TPU with rounded edges, a layer of felt underneath.
- **No hard bits at the edge:** the spokes end 2 cm before the seam; the tip turn is bent softly.
- **Weight and balance** decided with P2, not on paper (section 2.5).
- **Temperature:** at normal brightness the LEDs in the fabric stay lukewarm; the charger gets a little warm while
  charging: its pocket must not be padded.
- **Pinching:** nothing rigid under the skin where you pinch; the skin must lift off the shell easily.
- **Water:** spray only the skins. After a session leave the dapo flat to dry, with the lid open if the inside got
  damp.
- **Washing:** by hand with the dapo open, after taking the electronics out of the pockets. The spokes can stay in the
  channels only if they're protected: in version 2 they come out too. With the pillow-and-cover build (section 4.6)
  only the cover is washed.
- **Storage:** flat or loosely rolled, **never folded into a crease** over a spoke. A flat round case is the perfect
  companion for the finished product.

## 6. Materials and costs

Approximate prices excluding VAT, November 2026 (with a VAT registration you can reclaim it). Items with a source are
listed in appendix C.

### 6.1 Electronics prototype (one piece, maker prices)

| Item | Quantity | Price | Total |
|---|---|---|---|
| Seeed XIAO nRF52840 Sense (102010469) | 1 (you already have it) | €13.81 (DigiKey) | (€13.81) |
| Test piece: APA102-2020 strip, 5 mm, 144 LEDs/m | 1 m | ~€47 ($50.98, the price shown for 200 LEDs/m) | ~€47 |
| APA102-2020 strip, 4 mm, 60 LEDs/m (or HD107S-2020 on quote) | 5 m (4.4 + spare) | ~€18.50 ($19.98), sold out on 2 December 2026 | ~€92 |
| Shipping and customs for the strips | — | — | ~€15–25 |
| Jauch LP503040JH+PCM 600 mAh LiPo | 2 | €7.70 | €15.40 |
| SN74LV1T34DBVR | 3 (one spare) | €0.26 | €0.78 |
| AO3401A + BSS138 | 2 + 2 | ~€0.20 | ~€0.80 |
| PTC 1812, 1.5 A | 2 | ~€0.40 | ~€0.80 |
| Capacitors, resistors | kit | — | ~€3 |
| MCP73831 charger module | 1 | ~€10 | ~€10 |
| SOT-23 adapters, perfboard | — | — | ~€4 |
| 2-pin JST-PH connectors | 4 pairs | — | ~€3 |
| 22/24/26/30 AWG silicone wire | spools | — | ~€12 |
| Heat-shrink, Kapton, flux, flexible glue | — | — | ~€12 |
| TPU cases (3D printed) | — | — | ~€5 |
| Sealing: adhesive heat-shrink, neutral-cure silicone, conformal coating, sealed pouches | — | — | ~€20 |
| **Total** | | | **~€245** + the XIAO |

The same strips on AliExpress often cost less, with more variable quality. Everything else is available from DigiKey,
Mouser and Farnell: Adafruit isn't needed.

**Electronics tools** (if you don't have them): adjustable soldering iron €40–90, multimeter €25–40, bench power
supply with current limit €40–70, helping hands with magnifier €15–30, hot air €20–30.

### 6.2 Sewing

| Item | Cost |
|---|---|
| Tools (without the machine) | ~€70–110 |
| P1: 1 m of cheap lycra + thread | ~€15 |
| P2: 2 m of lycra + batting + elastic + snaps | ~€35 |
| P3: power mesh, tape, scraps | ~€15 |
| P4: very stretchy lycra for the skins, waterproof stretch fabric for the shell, seam tape, power mesh, batting, tape, elastic, snaps, thread | ~€70–95 |

**The whole research phase** (4 prototypes, electronics, spare materials), excluding the machine and tools: about
**€400–500**.

### 6.3 Cost per piece in a small batch

Estimates to be confirmed with quotes. In a batch, the spokes become custom flex circuits and the hub board an
assembled printed circuit board.

| Item | Batch of 20 | Batch of 100 |
|---|---|---|
| XIAO nRF52840 Sense | ~€13 | ~€12 |
| Spokes on flex with cheap LEDs (APA102/SK9822 2020), assembled | ~€25–35 | ~€15–25 |
| Extra for HD107S chips | +~€60 | +~€45 |
| 2 × 600 mAh batteries | ~€12 | ~€10 |
| Assembled hub board (charger, MOSFETs, level shifters, USB-C) | ~€6–8 | ~€4–5 |
| Wires, connectors, cases | ~€6 | ~€4.50 |
| Fabrics and notions (printed lycra included) | ~€30 | ~€22 |
| Packaging and instructions | ~€4 | ~€3 |
| **Materials** | **~€95–110** | **~€70–80** |
| Labour (hours per piece, with experience) | 3–3.5 h | 2–2.5 h |
| Labour at €20/h | ~€60–70 | ~€40–50 |
| **Cost per piece** | **~€155–180** | **~€110–130** |

## 7. Selling it? Cost and price analysis

### 7.1 The market

| Product | Price |
|---|---|
| Plain dapo, Home of Poi | $40 (list price $50; sometimes on sale at $25) |
| Juggle Dream SpinStar (FireToys) | £34.95 |
| Wholesale dapo from China (Alibaba, 100–499 pieces) | $7.50 each; $6.50 from 500 |
| Rechargeable, non-reactive LED dapo (Mougee Spark Flow Star, 71 cm, 3 modes) | $89.99 |
| Programmable pixel poi (Ignis Pixel, Home of Poi) | $440–799 per pair or set |

An important conclusion: **the €50 dapo doesn't cost that much because of a lot of labour.** In a factory it costs
about $7 finished: the rest is distribution, retail and brand. If you sew it yourself in Italy, materials plus 2–3
hours of work already come to more than €50. So you can't compete on a plain dapo. You compete on what factories
don't do: reactive electronics, POV, the app, the platform for trying out designs.

### 7.2 Fixed costs (one-off or yearly)

| Item | Estimate |
|---|---|
| Research and prototypes (materials) | €300–800 |
| Tools (soldering, sewing, 3D printing) | €200–500 |
| Development of the flex circuit and hub board (samples) | €150–400 |
| **CE marking and testing** (radio, electromagnetic compatibility, safety, documentation) | **from a few thousand to over €10,000**: ask a test lab for quotes |
| Producer registrations (WEEE, batteries, packaging) | €100–500/year + a fee per piece |
| Product liability insurance | €300–1,000/year |
| Website, photos, videos | €200–1,000 |
| **Approximate total** | **€5,000–15,000** |

### 7.3 Rules to know about (to be checked with a consultant)

I'm not a lawyer: this is a map so you know what to ask, not legal advice.

- **CE marking (Radio Equipment Directive, RED):** the dapo transmits over Bluetooth, so it needs a declaration of
  conformity with a technical file and tests. Using an already certified module like the XIAO simplifies the radio
  part, but the finished product still has to be assessed.
- **Toy or not?** If it were considered a toy (designed for children under 14), much stricter rules would apply,
  including cybersecurity for radio devices. The natural position is "flow arts prop", but a label isn't enough: how
  you design and advertise it counts too.
- **General Product Safety (GPSR, EU Regulation 2023/988):** risk assessment, traceability, instructions and warnings
  in the language of each country where it's sold (Italian in Italy), recall management.
- **Battery Regulation (EU 2023/1542):** from **18 February 2027** portable batteries inside products must be
  removable and replaceable by the user with common tools. Our design already complies: batteries in a pocket, with a
  connector, behind a lid closed with snaps. You also need labels and registration as a battery producer.
- **WEEE (RAEE in Italy):** registration as a producer of electronic equipment and membership of a take-back scheme;
  the crossed-out wheelie bin symbol.
- **Shipping:** lithium batteries "contained in equipment", under the couriers' rules; the cells' UN 38.3 tests are
  required. Two cells connected in parallel might be considered a "battery" that needs its own test: ask the
  manufacturer for an already certified pack with two cells joined by a cable.

Even **a single piece sold** must comply: the rules have no minimum threshold.

### 7.4 Price scenarios

Direct online sale of the finished product; VAT 22% (Italy); payment and platform fees ~6%.

| Retail price | Net revenue | Margin at €165 cost (batch of 20) | Margin at €120 cost (batch of 100) | Pieces to cover €10,000 of fixed costs |
|---|---|---|---|---|
| €179 | ~€136 | negative (−€29) | ~€16 | ~625 |
| €229 | ~€174 | ~€9 | ~€54 | ~185 |
| €279 | ~€212 | ~€47 | ~€92 | ~110 |

Selling through shops (which take about half the price), these numbers don't work without much cheaper production.

### 7.5 What I would recommend

1. **Don't optimise for selling right now.** Do the research, build P1–P4, measure, improve.
2. **Open project and community.** The repository, the simulator and the videos are the shop window. Pixel poi prove
   that flow artists pay for "smart" props: our reactive dapo with POV is genuinely new.
3. **Realistic price for the handmade finished product: €229–279.** Below €199 there's no margin with Italian labour
   and compliance costs. €100 is only reachable with factory production (shell at $8–12, electronics at volume) and
   thousands of pieces.
4. **Lighter alternatives to start with:** the **electronics kit** for people who sew the dapo themselves (ready-made
   spokes, hub board, batteries: roughly €119–149); the **shell with custom graphics** without electronics (€45–65, no
   CE marking for electronics); or a **licence** to a flow arts brand that already has production and compliance.
5. **Validate demand before spending on certification:** videos on the scene's social channels, a waiting list,
   pre-orders or crowdfunding with a target that covers the fixed costs (with the numbers above, 110–190 pieces at
   €229–279).

## 8. Research and development plan

**Phase 0, right away.** With the current firmware and the Dapo Lab, measure how your dapo spins: turns per second in
the finger spin, in throws, as a wheel. If you go above 5.5 turns/s, the XIAO's gyroscope saturates and POV will need
an IMU with ±4000 °/s.

**Phase 0b — the tests that decide the design** (one or two evenings, almost free):

| Test | How | What it decides |
|---|---|---|
| Pinch map | chalk or talc on your fingertips, 30–50 vertical pinches on a light-coloured dapo, photograph where the marks are | where nothing rigid may go |
| Skin stretch | a 2 cm grid drawn with washable marker on the outer layer; film the pinch | how much the skin stretches and how much slack it needs |
| Skin sample | a piece of shell fabric with a piece of skin sewn over it along the sides only; 100 pinches with a twist | whether the skin slides, how the edge seam holds |
| Water | weigh the dapo before and after your usual spray; check which layers get wet and how long they take to dry | how much sealing is needed |
| Diffusion, dry and wet | the samples of section 4.6 | the layer stack and how much diffusion |

**Phase 1 — P1:** plain two-layer dapo (section 4.4).

**Phase 2 — P2:** four layers, hole, lid, test weights (section 4.5).

**Phase 3 — on the bench**, while you sew:

| Test | How | Passed if |
|---|---|---|
| LEDs at low voltage | one spoke at 4.2 / 3.9 / 3.7 / 3.5 / 3.3 V from a bench supply | no errors at 8 and 16 MHz; acceptable colours down to 3.5 V |
| Idle current | all LEDs at zero, measure the current | APA102 ~0.7–1 mA per LED; HD107S/HD108 close to zero |
| Level shifters | 16 MHz clock with a 15 cm wire | no LED going haywire in 10 minutes |
| LED switch | D1 high and low, battery full | the protection never trips at switch-on |
| Diffusion | the four samples (section 4.6) | pick the one you like, in motion too |
| Joint durability | 200 bends by hand per spoke | no LED lost |
| Fold at the tip | the folded spoke bent 200 times as in use | no LED lost, no crack at the fold |
| Water | a sealed spoke and the hub case sprayed for 10 minutes while lit | no faults, no water inside the case |
| Runtime | "normal" profile until shutdown | ≥ 1.5 h with 2 × 600 mAh |
| Temperature while charging | charger in its pocket, 2 hours | comfortable to touch |

**Phase 4 — P3:** LED dapo with 2 opposite spokes. A hundred throws and catches, then inspect.

**Phase 5 — P4:** the complete LED dapo.

**Phase 6 — firmware and simulator:** fast LED driver (SPIM3 with DMA), power management (sleep, wake-up, current
limit), event engine (face change, throw, boomerang rise and fall, catch, spin, wobble, wheel), POV; in the simulator:
a layout that matches the real one (today 8 × 16 on one face), persistence simulation, image loading.

**Phase 7 — version 2:** double-sided spoke flex circuits and hub board in KiCad (section 2.10), HD107S or HD108
chips, optional magnetometer, hidden transport switch.

**Fast track to version 2 (December 2026 – March 2027).** Chinese New Year falls on 6 February 2027, and many
factories slow down several weeks before: in practice production stops from mid-January to mid-March. The trip to
Hong Kong in January is the chance to meet the factories in Shenzhen, so it's worth arriving with spokes that already
work:

1. **First half of December:** one spoke and the hub board in KiCad.
2. **Mid-December:** order 2–3 assembled spokes.
3. **End of December:** tests at 3.7 V, folding, water and POV.
4. **Early January, in Shenzhen:** show the working spokes and a specification sheet to LED strip and flex circuit
   factories, ask for quotes for 10–50 dapos, buy chips, connectors and batteries at the Huaqiangbei electronics
   market.
5. **After Chinese New Year:** the first small batch.

## Appendix A — Calculations

**Geometry (seam line, D = 67 cm).** Tip radius R = 33.5 cm. Half side of the squares
a = R ÷ √2 = 23.69 cm, side 47.38 cm. Valleys at a ÷ cos 22.5° = 25.64 cm. Tip-to-valley edge 13.88 cm, perimeter
2.22 m, area 0.263 m². With 1 cm of allowance each layer takes up a 69.8 cm square.

**Current.** 256 LEDs × 20 mA = 5.12 A at full white. Average load x% → 5.12 × x A. APA102 at idle:
256 × ~0.8 mA ≈ 0.2 A, plus ~10 mA for the XIAO.

**Runtime.** 2 × 600 mAh × ~85% usable ≈ 1.0 Ah. Runtime = 1.0 Ah ÷ average current.

**Energy with a boost converter.** From the LiPo: P = 3.8 V × I. With a 90%-efficient boost to 5 V: P = 5 ÷ 0.9 × I
= 5.56 × I. Ratio 1.46.

**PWM trails.** LED speed v = 2π · r · turns/s. At r = 0.30 m and 3 turns/s: 5.65 m/s. Distance per PWM cycle
= v ÷ f: 0.21 mm at 27 kHz, 0.29 mm at 19.2 kHz, 1.2 mm at 4.7 kHz, 13 mm at 430 Hz.

**Data.** APA102/HD107S: 32 start bits + 32 bits per LED + at least N ÷ 2 end bits = 8,352 bits for 256 LEDs.
At 8 MHz 1.04 ms (≈ 960 updates/s), at 16 MHz 0.52 ms (≈ 1,900/s), at 32 MHz ≈ 3,800/s.
HD108: 128 start bits + 64 bits per LED = 16,512 bits: at 16 MHz ≈ 970/s.

**POV.** Redraws per second = 8 spokes × turns/s. Columns per second = turns/s × (360° ÷ angular step).

**Balance.** Shift of the centre of mass = Σ(mass × distance) ÷ total mass. 3 g at 10 cm on 300 g = 1 mm.

## Appendix B — Glossary

| Term | Meaning |
|---|---|
| Right side / wrong side | the nice side / the inside of the fabric |
| Seam allowance | the fabric between the seam and the cut edge (1 cm here) |
| Topstitching | a seam visible on the right side, parallel to the edge |
| Basting | temporary hand sewing with long stitches |
| Bias tape | a strip of fabric used for finishing edges or making channels |
| Fold-over elastic | flat elastic with a central fold, sewn over an edge |
| Power mesh | light stretch net used in sportswear |
| PCM | the cell's protection circuit (overcharge, deep discharge, short circuit) |
| PTC | a fuse that opens if the current is too high and resets by itself |
| PWM | switching on and off quickly to set the brightness |
| VIH | the minimum voltage that a logic input recognises as a "1" |
| Level shifter | a chip that converts a signal from one voltage to another |
| SOT-23 | a small package for surface-mount parts (3 or 5 pins) |
| AWG | wire gauge: the higher the number, the thinner the wire |
| 1C | a current equal to the capacity: 600 mA for a 600 mAh cell |
| POV | persistence of vision: images drawn by moving LEDs |
| IMU | motion sensor: accelerometer + gyroscope |

## Appendix C — Sources

**Components and prices**

- Seeed XIAO nRF52840 Sense, DigiKey: https://www.digikey.at/en/products/detail/seeed-technology-co-ltd/102010469/16652896
- SN74LV1T34DBVR, DigiKey: https://www.digikey.it/en/products/detail/texas-instruments/SN74LV1T34DBVR/4555593
- SN74LV1T34, Texas Instruments: https://www.ti.com/product/SN74LV1T34
- SN74AHCT125, Texas Instruments: https://www.ti.com/product/SN74AHCT125
- Jauch LP503040JH+PCM 600 mAh, DigiKey: https://www.digikey.at/en/products/detail/jauch-quartz/LP503040JH-PCM-2-WIRES-50MM/13540153
- Jauch LP503040JH, Farnell: https://uk.farnell.com/jauch/lp503040jh/batt-rechargeable-li-ion-0-65ah/dp/4551039
- SparkFun LiPo Charger Basic (MCP73831, 500 mA): https://www.sparkfun.com/sparkfun-lipo-charger-basic-micro-usb.html
- 4 mm APA102-2020 strip, Superlightingled: https://superlightingled.com/4mm-apa102-digital-rgb-led-strip-5v-individually-addressable-p-3318.html
- HD107S-2020 chips, Superlightingled: https://www.superlightingled.com/hd107s-update-apa107-rgb-2020smd-digital-intelligent-addressable-led-chip-diy-led-chip-500pcs-by-sale-p-2817.html
- APA102-2020, LCSC: https://lcsc.com/product-detail/RGB-LEDs_Led-Color-APA102-2020-SuperLED_C22439302.html

**LEDs and sensors**

- HD107S datasheet: https://cdn.hackaday.io/files/1677667177700544/HD107S%20%20Pixel%20RGB%205050%20LED%20chip%20%20Specificaion%20V1.0.1.pdf
- HD108 datasheet (Rose Lighting): https://www.rose-lighting.com/wp-content/uploads/sites/53/2021/03/HD108-5050-LED-Specificaion-V1.1.0-Rose-Lighting.pdf
- APA107, HD107S and HD108 compared: https://superlightingled.com/apa107hd107s-addressable-led-strips-c-5_487_354.html
- SK9822 versus APA102 (PWM measurements): https://hackaday.io/project/21293/instructions
- SK9822 and current-based global brightness, Pololu: https://www.pololu.com/blog/697/new-sk9822-led-strips-and-panels
- APA102-2020 datasheet (maximum soldering time): https://cdn-shop.adafruit.com/product-files/3341/APA102-2020-8A+LED+Datasheet.pdf
- LSM6DS3TR-C, STMicroelectronics: https://st.com/en/mems-and-sensors/lsm6ds3tr-c.html
- Waking the XIAO Sense with a double tap: https://devzone.nordicsemi.com/f/nordic-q-a/95885/how-to-turn-off-and-on-through-motion-recognition

**Fabrics**

- Matte lycra 170–190 g/m² (Italian shop): https://mondotessuti.com/tessuto-lycra-opaca-elasticizzata-lilla-mezzo-metro
- Custom-printed lycra, Tissus Print: https://www.tissus-print.com/en/lycra-fabric/tp-96186-lycra-custom-print.html
- Custom-printed lycra, Ctnbee: https://ctnbee.com/en/printing-on-swimwear-lycra-jersey

**Market**

- Home of Poi Dapo Star: https://homeofpoi.com/us/shop/productDetails/Spinning-Home-of-Poi-Dapo-Star
- Juggle Dream SpinStar: https://www.firetoys.co.uk/products/juggle-dream-spinstar-spinning-cloth
- Flowstar Dapo, Alibaba: https://www.alibaba.com/product-introduction/Flowstar-Customized-Dapo-Star-Spinning-Cloth_1601227633079.html
- Mougee Spark Flow Star LED: https://yoyosam.com/products/mougee-spark-flow-star-28-diameter-rechargeable-multi-colored-led-lights-3-modes
- Ignis Pixel JellyPoi: https://www.homeofpoi.com/us/shop/productDetails/Pair-of-Ignis-Pixel-JellyPoi-24-72-LEDs-with-Pixel-Knobs-5-BASIC

**Added in version 0.2**

- Dapo Academy dapos (lycra, piping, snaps, 350 g), Flowtoys: https://flowtoys.com/products/dapos-by-dapo-academy
- Conductive thread, Adafruit: https://learn.adafruit.com/conductive-thread/overview
- 5 mm APA102-2020 strip, 120/144/200 LEDs/m, Superlightingled: https://www.superlightingled.com/product_spec.php?products_id=3353
- HD107S-2020 tapes, 60 and 200 LEDs/m: https://www.hd107s-led.com/product/high-density-2020-addressable-flexible-200pixelsm-hd107s-2020-led-tape-lights/
- SOYA flexible LED filament (single colour): https://cdn-shop.adafruit.com/product-files/6152/Datasheet+LED+Filament+Single+Ended.pdf
- Addressable 360° neon with LEDs on two sides: https://www.vgr8.com/product/360-degree-round-led-neon-flex-pixel-addressable-digital-ic-rgb-strip/
- Ignis Pixel Tech 80 HD poi: https://homeofpoi.com/en/shop/productDetails/Pair-of-Ignis-Pixel-Tech-80-HD-160-LEDs
- JLCPCB flex circuit capabilities: https://jlcpcb.com/capabilities/flex-pcb-capabilities
- JLCPCB flex design tips: https://jlcpcb.com/blog/852-flex-pcb-design-tips
- JLCPCB assembly capabilities: https://www.jlcpcb.com/capabilities/smt-assembly
- Helical stretchable e-strips (Nottingham Trent University): https://irep.ntu.ac.uk/id/eprint/53897/1/Jessica%20Stanley%202023.pdf
- Stretch PU waterproof fabric, white, Fabric UK: https://fabricuk.com/fabrics/2067-stretch-pu-waterproof-fabric.html
- ECO-PUL + Lycra 4-way stretch waterproof fabrics, Wazoodle: https://Wazoodle.com/collections/lycra-stretch-fit-eco-pul-fabrics/brands_lycra
- Chinese New Year 2027 and factory closures: https://www.sekologistics.com/en/resource-hub/knowledge-hub/china-to-uk-shipping-lunar-new-year-2027/

**Regulations**

- EU guidelines on the removability and replaceability of portable batteries: https://eur-lex.europa.eu/eli/C/2025/214/oj/eng
- Article 11 of the Battery Regulation, TÜV SÜD: https://www.tuvsud.com/en-gb/resource-centre/blogs/uk/testing-and-certification-blog/eu-battery-regulation-2027-article-11

## Appendix D — 1:1 pattern

In the PDF, 4 A4 sheets follow with a quarter of the dapo at 1:1 scale (1 cm allowance included). In the repository
the same quarter is in `docs/costruzione/img/en/pattern-1to1-quarter.svg`, in millimetres, for anyone who prefers to
have it printed on a single sheet at a print shop.
