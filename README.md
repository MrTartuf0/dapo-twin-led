# ✦ Dapo Twin

[![CI](https://github.com/MrTartuf0/dapo-twin-led/actions/workflows/ci.yml/badge.svg)](https://github.com/MrTartuf0/dapo-twin-led/actions/workflows/ci.yml)
[![Site](https://img.shields.io/badge/site-dapo--twin--led.netlify.app-4fd1c5)](https://dapo-twin-led.netlify.app)
[![Firmware](https://img.shields.io/github/v/release/MrTartuf0/dapo-twin-led?label=firmware)](https://github.com/MrTartuf0/dapo-twin-led/releases/latest)

**Try it online: https://dapo-twin-led.netlify.app** · [Firmware](https://dapo-twin-led.netlify.app/firmware) · [Lab](https://dapo-twin-led.netlify.app/lab/) · [Build guide (PDF)](https://dapo-twin-led.netlify.app/guide/dapo-twin-build-guide.pdf) · [Firmware releases](https://github.com/MrTartuf0/dapo-twin-led/releases)

The dapo (the 8-point fabric star you spin on your finger) and its digital twin.
Load a design and watch it spin in the simulator with flicks, tosses and tricks; then pick up the **real dapo**,
with a Seeed XIAO nRF52840 Sense inside, and your actual moves drive the design on screen.
Coming next: LEDs sewn along spokes that react to motion, and a TinyML model that recognises tricks.

## The parts

| Part | Where | Status |
|---|---|---|
| **Simulator**: front/back designs, physics of flick, toss, pinch, boomerang | root (Nuxt 3) | ✅ |
| **IMU firmware**: orientation, data over USB and Bluetooth | `firmware/DapoIMU` | ✅ builds and passes the simulated test · ⏳ to be tried on the board |
| **Dapo Lab**: live 3D, charts, dataset recording, LED preview | `tools/dapo-lab` → `/lab` | ✅ works with the Demo and with data from the simulated firmware |
| **Firmware update**: from the browser over Bluetooth, from a phone, over USB | `/firmware`, `firmware/DapoIMU/DapoOTA.*` | ✅ tested in simulation · ⏳ to be tried on the board |
| **Site and releases**: Netlify deploy, firmware binaries in the Releases | `.github/workflows/ci.yml` | ✅ |
| **Trying designs**: physics, preset gestures, real dapo over Bluetooth, CSV recordings | `components/MotionPanel.vue`, `composables/useMotion.ts` | ✅ |
| **Simulated LEDs over the design**, switched on and off separately (spokes or edge, 9 effects) | `components/LedPanel.vue`, `utils/leds.ts` | ✅ |
| **Reactive LEDs** and **TinyML** | `firmware/`, `data/` | ⏳ |

The work still to do is in the [issues](../../issues).

## Layout

```
pages/ components/ composables/   Nuxt site: simulator (/) and firmware update (/firmware)
public/designs/                   default designs
firmware/DapoIMU/                 Arduino sketch for the XIAO (IMU, orientation filter, USB + BLE)
tools/dapo-lab/                   board tool: dapo-lab.html ready to open + its sources
tests/firmware-sim/               firmware tests on the computer, with simulated sensors
tools/guida/                      figures and PDF of the build guide
docs/                             hardware, LEDs, fabric, data format
docs/costruzione/                 build guide: electronics, soldering, sewing, costs (+ PDF), in English and Italian
data/                             datasets recorded with the Dapo Lab
```

## Trying a design
Load the front and the back in the left sidebar, then choose where the motion comes from:

| Motion | For | What it does |
|---|---|---|
| **Physics** | everyone | the physical model: flick, toss, finger spin, vertical pinch, boomerang |
| **Gestures** | anyone without the board | preset moves that play by themselves: spin on the finger, flick and toss, toss with flip, wobble, vertical wheel, or all of them in a row |
| **Real dapo** | anyone with the XIAO dapo | your own moves, live over Bluetooth (Chrome or Edge) |
| **Recording** | everyone | a Dapo Lab CSV, replayed with the active design (play, pause, speed) |

The **LEDs** are switched on separately, so the same design can be tried on a dapo with or without lights:
spoke or edge layout, nine effects, diffusion in the fabric and a "dark" mode.
The effect logic lives in `utils/leds.ts`, the same as in the Dapo Lab.

## The site
Every push to `main` (and every tag) publishes the site on Netlify; every pull request gets its own preview,
with the link posted in the PR comments.

| Path | What's there |
|---|---|
| `/` | simulator: designs, physics, tricks |
| `/firmware` | updating the dapo: Bluetooth from the browser, phone (bootloader), USB |
| `/lab/` | Dapo Lab |
| `/guide/dapo-twin-build-guide.pdf` | the build guide as a PDF, with the 1:1 sewing pattern (Italian: `/guide/dapo-twin-guida-costruzione.pdf`) |
| `/firmware/latest.json`, `latest.bin`, `*.uf2`, `*-dfu.zip` | the firmware built from the same commit as the site |

### Setting up Netlify (once)
1. On Netlify: **Add new site → Deploy manually**, drop in any folder, then under *Site configuration*
   rename the site to `dapo-twin-led` (if the name is taken, update the links in this README).
   If the site is linked to the repository instead, stop Netlify's own builds
   (*Build & deploy → Continuous deployment → Stop builds*): the CI is what publishes it.
2. Copy the **Site ID** (*Site configuration → General*) and create a **Personal access token**
   (*User settings → Applications*).
3. On GitHub: *Settings → Secrets and variables → Actions* → add `NETLIFY_SITE_ID` and `NETLIFY_AUTH_TOKEN`.
4. On GitHub, on the repo page: ⚙️ next to *About* → *Website* = `https://dapo-twin-led.netlify.app`.

Without the secrets the CI does everything else and only skips publishing.

### Publishing a firmware version
```bash
git tag v0.2.0 && git push origin v0.2.0
```
or, on GitHub, *Releases → Draft a new release* with a new tag `v0.2.0` on `main`.
The CI builds with version `v0.2.0`, creates the [Release](https://github.com/MrTartuf0/dapo-twin-led/releases)
(or fills in the one created on GitHub) with `.uf2` (USB), `.bin` (browser), `-dfu.zip` (phone), `.hex` and
`firmware.json`, and publishes the site with that firmware on the `/firmware` page.

## Getting started

### Simulator
```bash
npm install
npm run dev        # http://localhost:3000
npm run generate   # static build in .output/public
```

### Firmware
1. Arduino IDE → Preferences → Additional boards manager URLs:
   `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. Boards manager: **Seeed nRF52 mbed-enabled Boards** → board **XIAO nRF52840 Sense**
   (in recent versions the name ends with "(No Updates)": that is the right one).
3. Library manager: **Seeed Arduino LSM6DS3** (not *Arduino_LSM6DS3*) and **ArduinoBLE**.
4. Upload `firmware/DapoIMU/DapoIMU.ino`. When it powers on, hold the dapo still for ~1 s (red LED = calibrating).

Without the Arduino IDE: download the `.uf2` from the [Release](https://github.com/MrTartuf0/dapo-twin-led/releases/latest),
double-tap the XIAO's reset button and drag the file onto the `XIAO-SENSE` drive. From then on it can also be
updated without a cable, from the site's `/firmware` page.

Board LED: red = calibrating, blinking green = waiting, blue = Bluetooth connected,
blinking purple = update in progress.

### Dapo Lab
Open `tools/dapo-lab/dapo-lab.html` with **Chrome or Edge** on a computer and press **USB** or **Bluetooth**
(the board is called `DapoIMU`); **Demo** works without a board too. If Bluetooth does not start with the
file opened from disk: `cd tools/dapo-lab && python3 -m http.server` and open `http://localhost:8000/dapo-lab.html`.

## Development

```bash
# firmware tests on the PC: orientation (spin at 3 rev/s, centrifugal force, noise, bias)
# and Bluetooth update (lost packets, CRC, copy, bootloader settings)
make -C tests/firmware-sim

# after changing tools/dapo-lab/src/, rebuild the page
cd tools/dapo-lab && npm install && npm run build
```

The CI (GitHub Actions, `.github/workflows/ci.yml`) runs on every pull request, on `main` and on tags:
it builds the firmware and prepares the binaries, runs the simulated tests, rebuilds the Dapo Lab, builds the
site, publishes it on Netlify and, on `v*` tags, creates the firmware Release.

## Documentation
- [Build guide and analysis](docs/costruzione/build-guide.md): electronics, soldering, sewing from scratch,
  materials, costs and selling ([PDF with the 1:1 sewing pattern](docs/costruzione/dapo-twin-build-guide.pdf)).
  Also in Italian: [guida di costruzione](docs/costruzione/guida-costruzione.md)
  ([PDF](docs/costruzione/dapo-twin-guida-costruzione.pdf)).
- [Hardware, LEDs and fabric](docs/hardware.md)
- [Data format and commands](docs/data-protocol.md)

## The simulator in detail

Nuxt 3 simulator of the dapo (⌀ 67 cm, ~400 g): load the designs for both sides and watch the flick, the toss, the landing on the fingers and the spin.

### How to use it
- **Click on the dapo / Space / "Flick + toss"**: wrist flick + upward toss, it falls back onto the hand under gravity.
- **Shift+click / "Flick only"**: restarts the spin while keeping it in the hand.
- **P / "Vertical pinch"**: the star turns like a wheel in the vertical plane, always with the same side facing out. While it spins, the hand pinches a point of the fabric half-way along the radius (not the centre, not the edges) and holds it still: the star keeps turning around the pinch by inertia (its centre swings around the hand) while the twist builds up and slows it down — without stopping it: just before it stalls it is tossed in a low arc to the other hand, which catches it with a pinch and does the same, back and forth until you switch it off. Animation only (twist + fabric bunching around the pinch, in the vertex shader).
- **B / "Boomerang"**: from the finger, the dapo leaves to the left spinning flat, flies away and comes back from the right along an ellipse (banking into the turn like a real boomerang) and lands back on the finger.
- **F / "Flip side"**: shows the other design.
- *Physics settings* panel: spin from the flick (rev/s), toss height (cm), finger friction, gyroscopic stabilisation.

### Designs
Any image (SVG, PNG, JPG, WebP…) is rasterised in the browser at 1024 px and cut to the dapo's shape (two squares at 45°). Designs are saved in IndexedDB. The default design is `public/designs/spider.png`.

### Physical model (SI units)
- Moment of inertia `I ≈ 0.45·m·r²`; the flick is an angular impulse concentrated in the final snap of the wrist, with an initial nutation that the spin damps out (gyroscopic effect, nutation at ≈2ω as for a thin disc).
- Toss with `v = √(2gh)`, g = 9.81; the landing makes the fabric sag over the fingers and takes ~10 % of the spin.
- Air drag on the spin (quadratic + linear) and a constant friction torque from the fingers in the hand.
- Fabric resting on one finger (2.5 cm contact area): at rest it drapes into a cone with folds, it stretches out in flight or above ~115 rpm; on landing it sags and then settles again.
- Finger spin (D): the finger orbits (adjustable radius and speed) and drags the spin by friction (`dω/dt = k(Ω−ω)`); the fabric centre barely moves, it is the draped cone that follows the finger. Without the finger spin, the spin dies down from finger friction and air.

### Rendering / performance
Plain WebGL (no libraries): a 40×40 mesh (3200 triangles) deformed in the vertex shader — continuous draping around the support point, radial folds, centrifugal stretching. The star-shaped cut and the edge antialiasing are in the fragment shader (signed distance), the back side uses the second texture. Two 1024 px raster textures with mipmaps: it runs even on modest phones.

### Frame editor
Loading an image opens the editor: drag to move, wheel/slider to zoom, slider to rotate, "Fill" / "Fit inside". "Apply" rasterises a 1024×1024 PNG cut to the star shape.
