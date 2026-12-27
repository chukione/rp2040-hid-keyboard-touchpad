# PS2-USB HID Bridge — RP2040

Firmware para el **Raspberry Pi Pico (RP2040)** que actúa como puente entre
un touchpad PS/2 reciclado y un teclado USB, presentando ambos dispositivos
como un único **USB Composite HID** (teclado + mouse) hacia una SBC o PC host.

---

## Arquitectura

```
┌──────────────────────────────────────────────────────────────────┐
│                         RP2040 (Pico)                            │
│                                                                  │
│  [Touchpad PS/2]─(GP16/GP17)──► ps2_touchpad  ─┐                 │
│                                                  ├─► Composite   │
│  [Teclado USB]──(GP14/GP15)──► usb_host_kb  ───┘    HID Device   │
│                   PIO-USB                         (micro-USB)    │
│                                                       │          │
│                              Core 0: PS/2 + Device    │          │
│                              Core 1: USB Host task    │          │
└───────────────────────────────────────────────────────┼──────────┘
                                                        │
                                                   [SBC / PC]
                                          (ve: Teclado + Mouse HID)
```

---

## Prototipo y esquemático

### Montaje en protoboard

![Prototipo en protoboard](docs/IMG_20261227_024536.jpg)

### Esquemático eléctrico

![Esquemático PS2-USB HID Bridge](docs/img/schematic.png)

- **Archivo EAGLE (`.sch`):** [`docs/hardware/ps2-usb-bridge.sch`](docs/hardware/ps2-usb-bridge.sch) *(compatible con Autodesk EAGLE, Fusion Electronics y KiCad)*
- **Esquemático vectorial (`.svg`):** [`docs/img/schematic.svg`](docs/img/schematic.svg)
- **Pinout detallado del touchpad Synaptics:** [`docs/synaptics-000743-pinout.md`](docs/synaptics-000743-pinout.md)
- **Notas para paso a producción (RP2040-Zero sin puerto serie):** [`docs/rp2040-zero-production.md`](docs/rp2040-zero-production.md)

---

## Diagrama de conexión

### Touchpad PS/2 (Synaptics `000743-02RevA` / `TM-00501-002`, 5 V)

Las líneas `CLK` y `DATA` son bidireccionales *open-collector* a 5 V, por lo que se conectan a través de un **conversor de nivel bidireccional BSS138** (con pull-ups integrados de 10 kΩ en ambos lados).

| Pin Touchpad (FFC / TP) | BSS138 Shifter | Pico (RP2040) | Notas |
|-------------------------|----------------|---------------|-------|
| Pin 6 — `VCC` (`TP22`)  | `HV`           | `VBUS` (pin 40) | Alimentación +5 V |
| —                       | `LV`           | `3V3(OUT)` (pin 36) | Referencia lógica 3.3 V |
| Pin 2 — `CLK` (`TP10`)  | `HV1` ↔ `LV1`  | `GP16` (pin 21) | Reloj PS/2 |
| Pin 4 — `DATA` (`TP11`) | `HV2` ↔ `LV2`  | `GP17` (pin 22) | Datos PS/2 |
| Pin 1 — `GND`           | `GND` (LV/HV)  | `GND`           | Tierra común |

### Teclado USB (PIO-USB Host)

| Señal | Pico (RP2040) | Notas |
|-------|---------------|-------|
| `D+`  | `GP14` (pin 19) | Resistencia de **22 Ω** en serie (`R1`) |
| `D-`  | `GP15` (pin 20) | Resistencia de **22 Ω** en serie (`R2`, siempre `D+ + 1`) |
| `VBUS`| `VBUS` (pin 40) | +5 V para el teclado |
| `GND` | `GND`           | Tierra común |

### USB Device (hacia SBC / PC)

Usar el conector **micro-USB nativo** del Pico. El host lo enumerará como
un dispositivo HID compuesto con teclado y mouse (con scroll vertical y horizontal).

---

## Requisitos

- **Hardware**: Raspberry Pi Pico (RP2040) o cualquier placa con el mismo SoC
- **IDE**: [PlatformIO](https://platformio.org/) con VS Code
- **Framework**: [arduino-pico](https://github.com/earlephilhower/arduino-pico) ≥ 4.x

### Librerías (instaladas automáticamente por PlatformIO)

| Librería               | Propósito                          |
|------------------------|------------------------------------|
| Adafruit TinyUSB       | Stack USB Device + Host (HID)      |
| ps2dev                 | Protocolo PS/2 bit-bang (referencia)|

---

## Compilar y flashear

```bash
# Instalar dependencias y compilar
pio run

# Flashear (Pico en modo BOOTSEL o con picotool)
pio run --target upload

# Monitor serial (debug)
pio device monitor
```

> Para activar el modo BOOTSEL sin desconectar USB, mantén presionado
> el botón BOOTSEL mientras conectas el cable, o usa `rp2040.enableDoubleResetBootloader()`.

---

## Estructura del proyecto

```
usb-hid-device/
├── platformio.ini                   # Entornos `pico` (principal) y `ps2diag` (diagnóstico)
├── docs/
│   ├── IMG_20261227_024536.jpg      # Foto del prototipo en protoboard
│   ├── synaptics-000743-pinout.md   # Pinout y referencia del touchpad Synaptics
│   ├── rp2040-zero-production.md    # Notas para migración a RP2040-Zero (pines + quitar CDC)
│   ├── hardware/
│   │   └── ps2-usb-bridge.sch       # Esquemático Autodesk EAGLE
│   └── img/
│       ├── schematic.png            # Esquemático renderizado (PNG)
│       └── schematic.svg            # Esquemático vectorial (SVG)
└── src/
    ├── config.h                     # Pines, escalado y parámetros de scroll/gestos
    ├── ps2_touchpad.h/.cpp          # Driver PS/2 (Relativo + Synaptics Absoluto/W-mode)
    ├── usb_host_kb.h/.cpp           # Capa USB Host para teclado (PIO-USB)
    ├── hid_composite.h/.cpp         # Descriptor y envío USB Composite HID (teclado + mouse/scroll)
    ├── main.cpp                     # Orquestador dual-core
    └── diag/
        └── ps2_diag.cpp             # Firmware aislado de diagnóstico PS/2
```

---

## Personalización

### Cambiar pines PS/2

Editar `src/config.h`:
```cpp
#define PS2_CLK_PIN   16
#define PS2_DATA_PIN  17
```

### Cambiar pines USB Host

```cpp
#define USB_HOST_DP_PIN 14   // D+ (D- = D+ + 1)
```

### Activar debug serial

En `platformio.ini`, añadir a `build_flags`:
```ini
-DDEBUG_SERIAL
```

### Velocidad del cursor

```cpp
#define MOUSE_SCALE     2   // 1 = normal, 2 = doble, etc.
#define MOVE_THRESHOLD  1   // umbral mínimo de movimiento
```

---

## Notas de implementación

### Doble núcleo

| Core   | Tarea                                         |
|--------|-----------------------------------------------|
| Core 0 | PS/2 (ISR + parsing), envío HID Device        |
| Core 1 | `tuh_task()` — polling USB Host continuo      |

Separar el USB Host en Core 1 es **crítico** para no interferir con los
tiempos del protocolo PS/2, que requiere respuesta en microsegundos.

### PS/2 ISR

La recepción PS/2 se hace mediante interrupción en el flanco de bajada del
reloj.  El byte recibido se deposita en un buffer circular de 32 bytes que
el `loop()` drena en cada iteración.

### Protocolo PS/2 y Synaptics

Al iniciar, el firmware consulta la identidad y capacidades Synaptics del touchpad.
Si el dispositivo soporta modo extendido (*W-mode*), activa el **modo Synaptics Absoluto + W-mode**
(paquetes de 6 bytes a 80 pps) para habilitar **scroll vertical/horizontal con dos dedos** y
*tap-to-click* (configurable desde `src/config.h`). Para touchpads PS/2 genéricos cae
automáticamente al modo relativo estándar de 3 bytes.

---

## Limitaciones conocidas

- PIO-USB soporta dispositivos **Full Speed y Low Speed** (teclados y mice
  estándar). No soporta hubs USB (un solo teclado a la vez).
- El touchpad debe soportar el protocolo PS/2 estándar de 3 bytes.
  Algunos touchpads modernos solo exponen I²C/SPI internamente.
- El composite HID expone dos interfaces separadas; la SBC puede renombrarlas
  en `/dev/input/`.

---

## Licencia

MIT — Libre para uso personal y comercial.
