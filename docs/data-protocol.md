# Data format and commands

Shared reference for `firmware/DapoIMU` and `tools/dapo-lab`. If you change either of them, update this file
and the test in `tests/firmware-sim`.

## Axes and units
- Axes: those of the IMU on the board. Board lying face up → `az ≈ +1 g`.
- Acceleration in **g**, angular rate in **°/s**, quaternion `(w, x, y, z)` that maps the board frame
  to the world frame (world Z pointing up).
- In the Dapo Lab, side **A** is the board's +Z side.

## USB serial (115200 baud)
One line every 10 ms (100 Hz):

```
D,<ms>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<qw>,<qx>,<qy>,<qz>
D,3990,0.003,0.342,0.940,0.1,-0.2,0.0,0.9848,0.1736,0.0000,0.0000
```

Lines starting with `#` are messages (calibration, errors, Bluetooth state).
The firmware only writes when the terminal has DTR set (Arduino IDE, Dapo Lab).

## Bluetooth LE
Name: `DapoIMU`

| | UUID | Properties |
|---|---|---|
| Service | `a7f3c100-5d2e-4f8b-9e61-3c0d7b2a9e10` | |
| Data | `a7f3c101-5d2e-4f8b-9e61-3c0d7b2a9e10` | read, notify (50 Hz) |
| Commands | `a7f3c102-5d2e-4f8b-9e61-3c0d7b2a9e10` | write, write without response |
| Info | `a7f3c103-5d2e-4f8b-9e61-3c0d7b2a9e10` | read: `{"fw":"v0.2.0","ota":405504,"board":"xiao-nrf52840-sense"}` |

Data packet: 20 bytes = 10 × little-endian `int16` (fits in the minimum MTU of 23 bytes).

| Bytes | Field | Scale |
|---|---|---|
| 0–7 | qw, qx, qy, qz | ÷ 32767 |
| 8–13 | ax, ay, az | milli-g (÷ 1000 → g) |
| 14–19 | gx, gy, gz | tenths of °/s (÷ 10 → °/s) |

## Commands
One character, over serial or on the Commands characteristic:

| Character | Effect |
|---|---|
| `c` | recalibrates the gyro bias (hold it still for ~1 s) |
| `r` | level: orientation from gravity alone, yaw = 0 |
| `v` | prints the firmware version (serial only) |
| `u` | reboots into the bootloader in OTA mode, to update from a phone with nRF Connect |

## CSV dataset from the Dapo Lab

```
session,label,t_s,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,qw,qx,qy,qz
```

- `session`: running recording number (one session = one label, continuous time)
- `label`: the chosen label (e.g. `still`, `spin`, `wobble`, `toss`, `flip`, `catch`)
- `t_s`: seconds since the start of the dataset, samples spread out evenly

Datasets recorded before the English version of the Lab may use the Italian labels
`ferma`, `lancio` and `presa` for `still`, `toss` and `catch`.

## Firmware update over Bluetooth (OTA)

A separate service, because the bootloader's one (Nordic Legacy DFU) is blocked by Chrome.
Implementation: `firmware/DapoIMU/DapoOTA.cpp` (board) and `composables/useDapoBle.ts` (browser).

| | UUID | Properties |
|---|---|---|
| OTA service | `a7f3c110-5d2e-4f8b-9e61-3c0d7b2a9e10` | |
| Control | `a7f3c111-5d2e-4f8b-9e61-3c0d7b2a9e10` | write, notify |
| Data | `a7f3c112-5d2e-4f8b-9e61-3c0d7b2a9e10` | write without response |

The image is the app's `.bin` (starting at 0x27000), at most 405 504 bytes.
All numbers are little-endian `uint32`.

| Browser → control | Meaning | Reply (notification) |
|---|---|---|
| `B` size crc32 | start: the board erases the staging area (about 10 s) | `K` 0 when ready |
| `Q` | where are you at? | `K` expected offset |
| `V` | check the CRC32 of the received image | `V` ok(0/1) crc32 |
| `A` | install and reboot (only after `V` ok) | `A`, then the connection drops |
| `X` | abort | — |

Errors: `E` code → 1 too big, 2 step out of order, 3 CRC, 4 flash.

Data packet (20 bytes): `uint32` offset + 16 bytes of the image (the last one padded with `0xFF`).
The board only writes the packet with the offset it expects and ignores the others. The browser sends
32 at a time, then asks `Q` and resumes from the offset it gets back: this way lost packets are sent again.

Install: a function running from RAM copies the staging area over the app, sets the CRC16 in the
bootloader settings to 0 (at 0xFF000, only if it was set by a serial upload) and reboots.
Recovery is always possible over USB: double-tap reset and put the `.uf2` file on the `XIAO-SENSE` drive.
