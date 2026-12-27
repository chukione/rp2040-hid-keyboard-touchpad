# Synaptics TM-00501-002 (PCB 000743-02 Rev A) — Pinout & Technical Reference

> **Status:** Verified and tested on Raspberry Pi Pico (RP2040) in both standard PS/2 Relative mode and Synaptics Absolute + W-mode (firmware 6.3).

---

## Module Identification

| Field | Value |
|-------|-------|
| **Manufacturer** | Synaptics |
| **Model / P/N** | `TM-00501-002` |
| **PCB** | `000743-02RevA` (assembly `920-000743-02 Rev A`) |
| **OEM Laptop** | Dell Vostro 1000 (Dell reference `QTCF2C`) |
| **Protocol** | **PS/2** (standard 3-byte Relative + Synaptics 6-byte Absolute/W-mode) |
| **Supply Voltage** | **+5 V** |

---

## 6-Pin Connector Pinout & Test Points

| Pin | Signal | PCB Test Point | Notes |
|:---:|--------|:--------------:|-------|
| **1** | **GND** | Ground plane | Ground / shield |
| **2** | **CLK** | **TP10** | PS/2 clock (bidirectional, open-collector) |
| **3** | **NC** | — | Not connected |
| **4** | **DATA** | **TP11** | PS/2 data (bidirectional, open-collector) |
| **5** | **NC** | — | Not connected |
| **6** | **VCC** | **TP22** | **+5 V** power supply |

> Test points `TP10`, `TP11`, and `TP22` allow soldering wires directly to the PCB if an FFC breakout adapter is not available.

---

## Raspberry Pi Pico (RP2040) Wiring

Pins defined in [`src/config.h`](../src/config.h):

| TouchPad (Connector / TP) | RP2040 (Pico) | Macro in `src/config.h` | Notes |
|---------------------------|---------------|-------------------------|-------|
| **VCC** (Pin 6 / `TP22`) | **VBUS** (pin 40) | — | **+5 V** supply |
| **GND** (Pin 1) | **GND** | — | Common ground |
| **CLK** (Pin 2 / `TP10`) | **GP16** | `PS2_CLK_PIN` | Requires 5 V ↔ 3.3 V bidirectional shifter |
| **DATA** (Pin 4 / `TP11`) | **GP17** | `PS2_DATA_PIN` | Requires 5 V ↔ 3.3 V bidirectional shifter |

### Electrical Considerations (5 V PS/2 with 3.3 V RP2040)

- `CLK` and `DATA` are **bidirectional open-collector** lines; at idle they are pulled high via **4.7 kΩ – 10 kΩ** pull-ups (recommended max bus capacitance: `500 pF`).
- Because the touchpad runs at **5 V** and RP2040 GPIOs are **3.3 V** (not 5 V tolerant), use a **bidirectional MOSFET level shifter** (e.g. `BSS138` 4-channel module, which also provides 10 kΩ pull-ups on both LV and HV sides).
- Physical left and right buttons are reported inside both 3-byte Relative packets and 6-byte Synaptics Absolute packets over `CLK`/`DATA`.

---

## Firmware Verification

With `-DDEBUG_SERIAL` enabled in [`platformio.ini`](../platformio.ini) and the serial monitor open at `115200 baud`, successful initialization logs:

```text
=== PS2-USB Bridge started ===
PS2: Synaptics detected fw 6.3
PS2: Synaptics Absolute + W-mode OK (2-finger scroll active)
Setup complete.
```

---

## Reference Documentation

> **OEM Datasheet Note:** No public datasheet exists for the exact `TM-00501-002` / `000743-02RevA` assembly because Synaptics supplied these modules to Dell under NDA. The electrical and logical protocol follows the official Synaptics PS/2 Interfacing Guide below.

### Local Documentation in This Repository

- **[`docs/FYM6QKBIB8QCVZX.pdf`](./FYM6QKBIB8QCVZX.pdf)** — *Synaptics TouchPad Interfacing Guide, Second Edition* (**PN `510-000080-A`**, Rev. 2.5, 2001):
  - **§2.1 – §2.5 (pp. 4–19):** Mouse-compatible Relative mode, Absolute mode (`X`, `Y`, `Z`, `W`), information queries, and mode byte.
  - **§3.1 (pp. 27–28):** PS/2 electrical interface (open-collector, pull-ups, mini-DIN-6 and FFC pinouts).
  - **§3.2 – §3.6 (pp. 29–42):** Byte timing, power-on reset, PS/2 command set, Synaptics special command sequences, and packet formats.

### External References

| Resource | Description |
|----------|-------------|
| **Synaptics PS/2 TouchPad Interfacing Guide (`PN 511-000275-01`, Rev. A/B)** | Later edition covering extended queries, capabilities, `Z` pressure, `W` width, gestures, and pass-through mode. |
| **[Linux Kernel — `drivers/input/mouse/synaptics.c`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/synaptics.c)** | Reference implementation of the extended Synaptics PS/2 protocol (detection, `E8` sliced commands, absolute packets, hardware quirks). |
| **[Linux Kernel — `drivers/input/mouse/synaptics.h`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/synaptics.h)** | Register definitions, capability bits, and Synaptics command constants. |
| **[Linux Kernel — `drivers/input/mouse/psmouse-base.c`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/psmouse-base.c)** | Base PS/2 pointing-device protocol implementation. |
| **[Andries Brouwer — PS/2 Mouse Protocol](https://www.win.tue.nl/~aeb/linux/kbd/scancodes-13.html)** | Concise reference for standard PS/2 mouse commands and packet formats. |
