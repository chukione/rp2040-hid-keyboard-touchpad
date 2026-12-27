# PS2-USB HID Bridge — RP2040

Firmware and hardware design for the **Raspberry Pi Pico (RP2040)** that multiplexes a **salvaged laptop keyboard (USB)** and a **salvaged Synaptics PS/2 laptop touchpad** into a single **USB Composite HID** device (keyboard + mouse with two-finger scrolling).

**Project purpose:** designed to recycle laptop keyboards and touchpads into a compact, plug-and-play input module for a **DIY cyberdeck** and a **3D-printed lapdock** (compatible with Raspberry Pi / Orange Pi SBCs, Samsung DeX, Android, Linux, and PCs over a single USB cable).

---

## Features

- **Single-cable USB Composite HID:** exposes a standard USB HID Keyboard (boot protocol) and a 3-button Mouse with vertical wheel and horizontal pan (`AC Pan`).
- **Synaptics Absolute + W-mode (80 pps):** automatically detects Synaptics PS/2 touchpads and enables 6-byte Absolute W-mode packets for:
  - Smooth single-finger cursor movement
  - **Two-finger vertical & horizontal scrolling**
  - Optional tap-to-click (1-finger = left click, 2-finger = right click)
  - Automatic fallback to standard 3-byte PS/2 Relative mode for generic touchpads
- **Dual-core RP2040 architecture:** Core 1 runs `PIO-USB` Host polling for the keyboard so it never interferes with microsecond-sensitive PS/2 bit-bang timing on Core 0.
- **Standalone PS/2 diagnostic firmware (`ps2diag`):** isolated test build for verifying pull-ups, RTS clock generation, Synaptics capabilities, and live `X/Y/Z/W` sensor readings.

---

## Architecture

```
┌──────────────────────────────────────────────────────────────────┐
│                         RP2040 (Pico)                            │
│                                                                  │
│  [PS/2 TouchPad]─(GP16/GP17)──► ps2_touchpad  ─┐                 │
│                                                 ├─► Composite    │
│  [USB Keyboard]──(GP14/GP15)──► usb_host_kb  ──┘    HID Device   │
│                    PIO-USB                         (micro-USB)   │
│                                                        │         │
│                               Core 0: PS/2 + Device    │         │
│                               Core 1: USB Host task    │         │
└────────────────────────────────────────────────────────┼─────────┘
                                                         │
                                              [Cyberdeck / Lapdock]
                                            (SBC / DeX / Linux / PC)
```

---

## Prototype & Schematic

### Breadboard Prototype

![Breadboard prototype](docs/IMG_20261227_024536.jpg)

### Electrical Schematic

![PS2-USB HID Bridge schematic](docs/img/schematic.png)

- **Autodesk EAGLE schematic (`.sch`):** [`docs/hardware/ps2-usb-bridge.sch`](docs/hardware/ps2-usb-bridge.sch) *(opens in Autodesk EAGLE, Fusion Electronics, and imports cleanly into KiCad)*
- **Vector schematic (`.svg`):** [`docs/img/schematic.svg`](docs/img/schematic.svg)
- **Synaptics TouchPad pinout & technical reference:** [`docs/synaptics-000743-pinout.md`](docs/synaptics-000743-pinout.md)
- **Production migration notes (Waveshare RP2040-Zero & removing CDC Serial):** [`docs/rp2040-zero-production.md`](docs/rp2040-zero-production.md)

---

## Wiring Diagram

### PS/2 TouchPad (Synaptics `000743-02RevA` / `TM-00501-002`, 5 V)

`CLK` and `DATA` are 5 V bidirectional open-collector lines, so they connect to the 3.3 V RP2040 through a **BSS138 4-channel bidirectional logic level shifter** (which includes onboard 10 kΩ pull-ups on both sides).

| TouchPad Pin (FFC / TP) | BSS138 Shifter | Pico (RP2040) | Notes |
|-------------------------|----------------|---------------|-------|
| Pin 6 — `VCC` (`TP22`)  | `HV`           | `VBUS` (pin 40) | +5 V power supply |
| —                       | `LV`           | `3V3(OUT)` (pin 36) | 3.3 V logic reference |
| Pin 2 — `CLK` (`TP10`)  | `HV1` ↔ `LV1`  | `GP16` (pin 21) | PS/2 clock |
| Pin 4 — `DATA` (`TP11`) | `HV2` ↔ `LV2`  | `GP17` (pin 22) | PS/2 data |
| Pin 1 — `GND`           | `GND` (LV/HV)  | `GND`           | Common ground |

### USB Keyboard (PIO-USB Host)

| Signal | Pico (RP2040) | Notes |
|--------|---------------|-------|
| `D+`   | `GP14` (pin 19) | **22 Ω** series resistor (`R1`) |
| `D-`   | `GP15` (pin 20) | **22 Ω** series resistor (`R2`, always `D+ + 1`) |
| `VBUS` | `VBUS` (pin 40) | +5 V keyboard power |
| `GND`  | `GND`           | Common ground |

### USB Device (to Cyberdeck / Lapdock Host)

Use the Pico's native **micro-USB** port. The host enumerates a single composite USB HID device containing both Keyboard and Mouse (with vertical & horizontal scroll) interfaces.

---

## Requirements

- **Hardware:** Raspberry Pi Pico (RP2040) or compatible RP2040 board
- **Toolchain:** [PlatformIO](https://platformio.org/) (CLI or VS Code extension)
- **Core:** [arduino-pico](https://github.com/earlephilhower/arduino-pico) ≥ 4.x

### Libraries (installed automatically by PlatformIO)

| Library | Purpose |
|---------|---------|
| Adafruit TinyUSB | USB Device + Host HID stack |
| Pico-PIO-USB | Software USB Host controller on RP2040 PIO |

---

## Building & Flashing

```bash
# Build main firmware
pio run -e pico

# Flash (Pico in BOOTSEL mode or via picotool)
pio run -e pico -t upload

# Open serial debug monitor (when -DDEBUG_SERIAL is enabled)
pio device monitor -b 115200

# Optional: flash isolated PS/2 diagnostic firmware
pio run -e ps2diag -t upload && pio device monitor -b 115200
```

> To enter BOOTSEL mode without unplugging, hold the **BOOTSEL** button while pulsing `RUN` to ground (or while plugging in the USB cable).

---

## Project Structure

```
usb-hid-device/
├── LICENSE                          # GNU GPLv3 (firmware & source code)
├── platformio.ini                   # `pico` (main) and `ps2diag` (diagnostic) environments
├── docs/
│   ├── LICENSE.md                   # CC BY-SA 4.0 (hardware, schematics & docs)
│   ├── IMG_20261227_024536.jpg      # Breadboard prototype photo
│   ├── synaptics-000743-pinout.md   # Synaptics touchpad pinout & protocol notes
│   ├── rp2040-zero-production.md    # Migration notes for Waveshare RP2040-Zero
│   ├── hardware/
│   │   └── ps2-usb-bridge.sch       # Autodesk EAGLE schematic
│   └── img/
│       ├── schematic.png            # Rendered schematic (PNG)
│       └── schematic.svg            # Vector schematic (SVG)
└── src/
    ├── config.h                     # Pinout, scaling & gesture/scroll tuning
    ├── ps2_touchpad.h/.cpp          # PS/2 bit-bang driver (Relative + Synaptics Absolute/W-mode)
    ├── usb_host_kb.h/.cpp           # PIO-USB Host keyboard handler (Core 1 → Core 0)
    ├── hid_composite.h/.cpp         # USB Composite HID descriptors & report sender
    ├── main.cpp                     # Dual-core main loop
    └── diag/
        └── ps2_diag.cpp             # Isolated PS/2 bus & Synaptics diagnostic firmware
```

---

## Configuration (`src/config.h`)

All pin assignments and touchpad tuning parameters live in [`src/config.h`](src/config.h):

```cpp
// PS/2 TouchPad pins
#define PS2_CLK_PIN   16
#define PS2_DATA_PIN  17

// PIO-USB Host pins (D- is always D+ + 1)
#define USB_HOST_DP_PIN 14

// Synaptics Absolute + W-mode & two-finger scroll tuning
#define SYNAPTICS_ABSOLUTE_MODE 1    // 1 = Absolute + W-mode, 0 = classic Relative mode
#define ABS_CURSOR_DIV          10   // Lower = faster cursor
#define ABS_SCROLL_DIV          180  // Lower = faster vertical scroll
#define ABS_PAN_DIV             220  // Lower = faster horizontal scroll
#define SCROLL_NATURAL          1    // 1 = natural scrolling, 0 = classic wheel direction
#define SCROLL_HORIZONTAL       1    // 1 = enable two-finger horizontal pan (AC Pan)
#define ENABLE_TAP_CLICK        1    // 1 = 1-finger left click, 2-finger right click
```

---

## Implementation Notes

### Dual-Core Split

| Core   | Responsibility |
|--------|----------------|
| Core 0 | PS/2 ISR + Synaptics gesture engine + USB Device HID reports |
| Core 1 | `USBHost.task()` — continuous PIO-USB Host polling |

Isolating PIO-USB Host on Core 1 prevents USB polling from disturbing microsecond-level PS/2 clock timing on Core 0. Keyboard reports cross from Core 1 to Core 0 through a `critical_section_t`-protected ring buffer.

### PS/2 & Synaptics Protocol

On boot, the driver performs a PS/2 reset (`0xFF`), queries Synaptics identification (`$00`), capabilities (`$02`), and model ID (`$03`), and enables **Absolute + W-mode at 80 pps** (`0xC1`). Two-finger gestures are decoded from `W == 0` when `capMultiFinger` is set (with a wide-contact `W` fallback if `capPalmDetect` is set without `capMultiFinger`), and non-Synaptics touchpads automatically fall back to standard 3-byte PS/2 Relative mode.

---

## Known Limitations

- PIO-USB supports **Full Speed and Low Speed** HID devices (one keyboard at a time; USB hubs are not supported on the host port).
- Requires a PS/2-compatible laptop touchpad (modern I²C/SPI-only touchpads are not supported).
- While `-DDEBUG_SERIAL` is enabled in `platformio.ini`, the Pico also exposes a USB CDC serial interface (`/dev/ttyACM0`). See [`docs/rp2040-zero-production.md`](docs/rp2040-zero-production.md) for instructions on stripping CDC in production builds.

---

## License

This project uses a dual-license scheme depending on content type:

- **Firmware & source code (`src/`, `platformio.ini`):** [**GNU General Public License v3.0 (GPLv3)**](LICENSE) (`GPL-3.0-or-later`).
- **Hardware, schematics, photos & documentation (`docs/`, `README.md`):** [**Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)**](docs/LICENSE.md).

### Third-Party Material & Dependencies

- External libraries (`Adafruit TinyUSB`, `Pico-PIO-USB`, `arduino-pico`) retain their own licenses (MIT / LGPL-2.1).
- Third-party reference documentation (e.g., `docs/FYM6QKBIB8QCVZX.pdf`, © Synaptics, Inc.) retains all rights of its original copyright holder and is excluded from the licenses above.
