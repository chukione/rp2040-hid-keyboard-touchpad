# Production Migration Notes — Waveshare RP2040-Zero

> Status: **Planned** (currently prototyping on a Raspberry Pi Pico breadboard).
> Reference guide for migrating this cyberdeck / 3D-printed lapdock bridge onto a compact **Waveshare RP2040-Zero** board.

---

## 1. Pin Remapping (RP2040-Zero Castellated Headers)

Not all GPIOs used on the full-size Raspberry Pi Pico prototype are exposed on the outer castellated headers of the **Waveshare RP2040-Zero**:

| Signal | Pico (current) | RP2040-Zero Status | Proposed RP2040-Zero Pin |
|--------|:--------------:|--------------------|:------------------------:|
| USB Host `D+` (`R1` 22 Ω) | `GP14` | Exposed (left edge) | **`GP14`** (unchanged) |
| USB Host `D-` (`R2` 22 Ω) | `GP15` | Exposed (left edge) | **`GP15`** (unchanged) |
| PS/2 `CLK` (via BSS138 `LV1`) | `GP16` | **NOT exposed** (hard-wired to onboard WS2812 RGB LED) | **`GP26`** (left edge) |
| PS/2 `DATA` (via BSS138 `LV2`) | `GP17` | **NOT exposed** (underside SMD pad only) | **`GP27`** (left edge) |
| +5 V Power (`HV` / Host VBUS / TouchPad) | `VBUS` (pin 40) | `5V` pin (left edge) | **`5V`** |
| +3.3 V Reference (`LV` BSS138) | `3V3(OUT)` (pin 36) | `3V3` pin (left edge) | **`3V3`** |
| Common Ground | `GND` | `GND` pin (left edge) | **`GND`** |

> Using `GP26`/`GP27` for PS/2 and `GP14`/`GP15` for PIO-USB places **every single connection** (`5V`, `GND`, `3V3`, `GP27`, `GP26`, `GP15`, `GP14`) along the same left edge of the RP2040-Zero.
> *(Alternatives on other edges: `GP2`/`GP3` on the right edge or `GP12`/`GP13` on the bottom edge.)*

### Code Changes When Migrating
Wrap `PS2_CLK_PIN` and `PS2_DATA_PIN` in [`src/config.h`](../src/config.h) with `#ifndef` guards:
```cpp
#ifndef PS2_CLK_PIN
  #define PS2_CLK_PIN   16
#endif
#ifndef PS2_DATA_PIN
  #define PS2_DATA_PIN  17
#endif
```
Then add an `[env:rp2040zero]` environment in [`platformio.ini`](../platformio.ini) with `board = waveshare_rp2040_zero`, `-DPS2_CLK_PIN=26`, `-DPS2_DATA_PIN=27`, and without `-DDEBUG_SERIAL`.

---

## 2. Removing the USB Serial Port (`/dev/ttyACM0`) in Production

Commenting out `-DDEBUG_SERIAL` in [`platformio.ini`](../platformio.ini) **is not sufficient** by itself to hide `/dev/ttyACM0`: it removes debug prints and the 4-second startup wait, but `arduino-pico` + `Adafruit_TinyUSB` still registers the USB CDC serial interface before `setup()`.

To expose **only Keyboard + Mouse HID** (no `cdc_acm` port):

1. Comment out or remove `-DDEBUG_SERIAL` in `platformio.ini`.
2. In [`src/hid_composite.cpp`](../src/hid_composite.cpp), at the start of `HIDComposite::begin()` — before registering `_hidKB` and `_hidMouse` and before `TinyUSBDevice.detach()` / `attach()` — add:
   ```cpp
   #ifndef DEBUG_SERIAL
       // Strip the USB CDC serial interface (/dev/ttyACM0) before registering HID
       Serial.end();
   #endif
   ```
   *(In `Adafruit_USBD_CDC::end()`, this calls `TinyUSBDevice.clearConfiguration()`, removing CDC from the USB configuration descriptor.)*

### Flashing Note Without CDC
Without USB CDC Serial, 1200-baud auto-reset into bootloader mode is no longer available. To re-flash the RP2040-Zero in production:
- Hold **BOOT** and press **RESET** (or hold **BOOT** while plugging in USB-C) to enter `RPI-RP2` bootloader mode.

---

## 3. Pre-Production Checklist
- [ ] Fine-tune `ABS_CURSOR_DIV`, `ABS_SCROLL_DIV`, `SCROLL_NATURAL`, and `ENABLE_TAP_CLICK` in `src/config.h`.
- [ ] Add `[env:rp2040zero]` in `platformio.ini` with `GP26`/`GP27` and without `-DDEBUG_SERIAL`.
- [ ] Add `#ifndef DEBUG_SERIAL Serial.end(); #endif` in `HIDComposite::begin()`.
- [ ] Verify with `dmesg` / `lsusb -v` that only the two HID interfaces enumerate (no `cdc_acm`).
- [ ] Update the schematic (`docs/hardware/ps2-usb-bridge.sch`) when transitioning to the RP2040-Zero PCB/carrier.
