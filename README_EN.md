# ELRS Receiver → USB Gamepad (RP2040 · Liftoff)

![Platform](https://img.shields.io/badge/platform-RP2040-blue)
![Core](https://img.shields.io/badge/core-arduino--pico-green)
![HID](https://img.shields.io/badge/USB-HID%20Gamepad-orange)
![License](https://img.shields.io/badge/license-GPL--3.0-red)

Turn the **CRSF output** of an **ELRS receiver** into a **USB HID gamepad**, so you can fly
[Liftoff](https://www.liftoff-game.com/) and other simulators with your real radio.

- Board: **Waveshare RP2040 One** (RP2040, onboard USB-A connector)
- Input: ELRS receiver CRSF UART (420000 8N1)
- Output: USB HID gamepad (6 axes × 16-bit + 32 buttons, plus one unused POV hat; up to 250 Hz report rate)

> Built on the `arduino-pico` (earlephilhower) core and its built-in `Joystick` library —
> no extra HID library required.
> This repository ships only the **hardware-verified** implementation (Waveshare RP2040 One).

---

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Wiring](#wiring)
- [Receiver setup](#receiver-setup)
- [Software environment (Arduino IDE)](#software-environment-arduino-ide)
- [Build & flash](#build--flash)
- [Prebuilt firmware (Releases)](#prebuilt-firmware-releases)
- [Calibrate in Liftoff](#calibrate-in-liftoff)
- [Channel mapping](#channel-mapping)
- [Troubleshooting](#troubleshooting)
- [Implementation notes](#implementation-notes)
- [Repository layout](#repository-layout)
- [License & credits](#license--credits)

---

## Features

- **Plug and play**: the RP2040 One's USB-A plugs straight into a PC and enumerates as a standard gamepad (no drivers).
- **Low latency**: up to **250 Hz** HID report rate (4 ms polling).
- **Straight-through mapping**: channel number maps to axis number (CH1→AXIS0 …), easy to reason about.
- **Status LED**: onboard WS2812B stays blue while the CRSF link is up.
- **Built-in diagnostics**: optional `DEBUG_CHANNELS`, `RAW_UART_DUMP`, `AUTO_SCAN`, `SELF_TEST` switches.
- **Vendored dependencies**: `libraries/` ships everything you need — clone and build.

---

## Requirements

| Item | Notes |
|---|---|
| MCU board | Waveshare **RP2040 One** (other RP2040 boards need pin/LED changes) |
| Receiver | Any ELRS receiver with **CRSF output** (HappyModel EP1/EP2, BetaFPV, RadioMaster RP series, …) |
| Radio | ELRS radio bound to the receiver |
| PC | Windows / Linux / macOS with Liftoff installed |

---

## Wiring

| RP2040 One pin | Function | Connect to ELRS receiver |
|---|---|---|
| **GP4** | UART1 **TX** | **RX** pad |
| **GP5** | UART1 **RX** | **TX** pad |
| GND | Ground | GND |
| 3V3 or 5V | Power | VCC (5 V or 3.3 V per receiver label) |

- **Cross-connect**: board `TX(GP4)` → receiver `RX`; board `RX(GP5)` → receiver `TX`.
- Both sides are 3.3 V logic — **no level shifter needed**.
- Most receivers run on **5 V**; common ground with the RP2040 is mandatory.
- The RP2040 One's **USB-A port** goes straight into the PC.

> Pin definitions live in [`board_rp2040_one.h`](ELRS_Liftoff_Gamepad_TinyUSB/board_rp2040_one.h).

---

## Receiver setup

1. Bind the receiver to your radio.
2. Set the output protocol to **CRSF** (default; not SBUS / MSP / inverted CRSF).
3. Keep the UART baud at the default **420000**.

> If the receiver is configured differently, enable the `AUTO_SCAN` diagnostic switch to probe it.

---

## Software environment (Arduino IDE)

> ⚠️ Requires the **arduino-pico (earlephilhower)** core — *not* the Arduino Mbed OS core.
> Keep `USB Stack` at the default **Pico SDK** (the `Joystick` library is incompatible with Adafruit TinyUSB).

1. Install [Arduino IDE 2.x](https://www.arduino.cc/en/software).
2. `File → Preferences → Additional Boards Manager URLs`:

   ```
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

3. `Tools → Board → Boards Manager`, search **Raspberry Pi Pico/RP2040** and install (Earle F. Philhower).
4. `Tools → Board`, select **Waveshare RP2040 One** (the verified board).
5. `Tools → USB Stack` = **Pico SDK** (default; do not pick Adafruit TinyUSB).
6. Install dependencies (two options):

   **A — use the vendored libraries (recommended)**
   - Copy the three folders under `libraries/` (`CrsfSerial`, `crc8`, `Adafruit_NeoPixel`)
     into your Arduino libraries folder (default `~/Arduino/libraries/`).
   - Open [`ELRS_Liftoff_Gamepad_TinyUSB.ino`](ELRS_Liftoff_Gamepad_TinyUSB/ELRS_Liftoff_Gamepad_TinyUSB.ino).

   **B — Library Manager**
   - Install **CrsfSerial** (CapnBry) and **Adafruit NeoPixel**.
   - Copy `libraries/crc8` into `~/Arduino/libraries/` manually.
   - `Joystick` ships with the core.

> You may also set this repository root as your Arduino **Sketchbook location**;
> then both `libraries/` and the sketch are found automatically.
>
> For other RP2040 boards (e.g. Raspberry Pi Pico), adjust the pins and LED pin in
> [`board_rp2040_one.h`](ELRS_Liftoff_Gamepad_TinyUSB/board_rp2040_one.h) (the Pico has no
> WS2812 on GP16) and verify yourself.

---

## Build & flash

1. Open the sketch and press **Upload**.
2. First flash: hold the **BOOT** button while plugging in USB, then drag the `.uf2` onto the `RPI-RP2` drive
   (or just click Upload). Subsequent uploads usually work directly thanks to auto-reset.

---

## Prebuilt firmware (Releases)

No toolchain? Download the latest `ELRS_Liftoff_Gamepad_TinyUSB_*.uf2` from
[Releases](../../releases) and flash it:

1. Hold the **BOOT** button while plugging in USB until the `RPI-RP2` drive appears;
2. Drag the `.uf2` onto that drive;
3. The board reboots and enumerates as a gamepad (steady blue LED = CRSF link up).

> The prebuilt binary targets **Waveshare RP2040 One** (USB name `Waveshare RP2040 One`,
> VID:PID `2e8a:103a`). For other RP2040 boards, build from source.

---

## Calibrate in Liftoff

1. Liftoff → `Settings → Controller`.
2. Bind: **Roll** ← CH1, **Pitch** ← CH2, **Throttle** ← CH3, **Yaw** ← CH4.
3. If an axis is inverted, toggle **Invert** in Liftoff.
4. Aux switches (buttons 0–7 ← CH5–CH12) can be bound to arm/reset actions.

---

## Channel mapping

Default is **AETR** order, straight-through mapping:

| CRSF channel | Meaning | Joystick method | Browser axis |
|---|---|---|---|
| CH1 | Aileron / Roll | `X` | AXIS0 |
| CH2 | Elevator / Pitch | `Y` | AXIS1 |
| CH3 | Throttle | `Z` | AXIS2 |
| CH4 | Rudder / Yaw | `sliderLeft` (Rx) | AXIS3 |
| CH5 | Aux1 | `sliderRight` (Ry) | AXIS4 |
| CH6 | Aux2 | `Zrotate` (Rz) | AXIS5 |
| CH5–CH12 | Aux1–Aux8 | `setButton` buttons 0–7 | buttons |

> Channel→axis mapping, endpoint calibration and button thresholds are configured in
> [`calibration.h`](ELRS_Liftoff_Gamepad_TinyUSB/calibration.h) (`axis_map[]` / `btn_map[]`).

---

## Troubleshooting

**Sticks don't reach full range**
- Uncomment `#define DEBUG_CHANNELS`, reflash, watch `CH1~CH6` on the serial monitor (115200);
- Adjust `low_ep / high_ep` of the corresponding entry in `axis_map[]` in `calibration.h` to the measured endpoints.

**LED stays off (no link)**
- Check wiring (GP4↔RX, GP5↔TX, common GND), receiver power and binding;
- Confirm the receiver outputs CRSF at 420000 baud (use `AUTO_SCAN`).

**No gamepad detected**
- Confirm the arduino-pico core and `USB Stack = Pico SDK`;
- Try a different USB cable / port.

**`Joystick is not compatible with Adafruit TinyUSB`**
- Set `USB Stack` back to **Pico SDK**.

**Values look scrambled**
- If you changed the HID report rate, you must also change `usb_hid_poll_interval` (see below).

---

## Implementation notes

These are deliberate fixes — please keep them:

1. **250 Hz HID rate + endpoint polling interval**
   `int usb_hid_poll_interval = HID_INTERVAL_MS;` (4 ms) overrides the core default of 10 ms (100 Hz). Raising only the
   report rate would overflow the endpoint FIFO and corrupt values on the host. Both must match.

2. **Single CRSF port construction in `setup()`**
   `CrsfSerial *crsf` points to a static instance constructed in `setup()` so `begin(420000)` runs after the clock is stable.
   Constructing globally (or calling `begin()` twice) miscalculates the baud rate / caused random hangs.

3. **HID report throttling**
   `hidNow - hidLast >= HID_INTERVAL_MS` caps the report rate at 250 Hz.

4. **Non-blocking HID send**
   Before calling `Joystick.send_now()`, `packetChannels()` checks `tud_hid_ready()`. The library's
   `USB.HIDReady()` busy-waits (up to 500 ms) when the host is not polling; this check keeps the loop responsive.

---

## Repository layout

```
ELRSGamepadForGithub/
├── README.md
├── README_EN.md
├── CHANGELOG.md
├── LICENSE                        # GPL-3.0
├── .gitignore
├── docs/images/                   # wiring photos (add your own)
├── ELRS_Liftoff_Gamepad_TinyUSB/  # Arduino sketch
│   ├── ELRS_Liftoff_Gamepad_TinyUSB.ino
│   ├── board_rp2040_one.h
│   └── calibration.h
└── libraries/                     # vendored third-party libs
    ├── CrsfSerial/                # GPL-3.0
    ├── crc8/                      # GPL-3.0
    └── Adafruit_NeoPixel/         # LGPL-3.0
```

---

## License & credits

- This project is released under **GPL-3.0** (because it links the GPL-3.0 CrsfSerial),
  see [LICENSE](LICENSE).
- Third-party libraries:
  - [CapnBry/CRServoF (CrsfSerial)](https://github.com/CapnBry/CRServoF) — GPL-3.0
  - [adafruit/Adafruit_NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) — LGPL-3.0
  - Built-in Joystick library: [earlephilhower/arduino-pico](https://github.com/earlephilhower/arduino-pico)
- Thanks to the [ExpressLRS](https://github.com/ExpressLRS/ExpressLRS) community and the CRSF protocol ecosystem.
