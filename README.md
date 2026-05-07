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
│  [Touchpad PS/2]─(GP14/GP15)──► ps2_touchpad  ─┐               │
│                                                  ├─► Composite  │
│  [Teclado USB]──(GP20/GP21)──► usb_host_kb  ───┘    HID Device  │
│                   PIO-USB                         (micro-USB)    │
│                                                       │          │
│                              Core 0: PS/2 + Device   │          │
│                              Core 1: USB Host task    │          │
└──────────────────────────────────────────────────────┼──────────┘
                                                        │
                                                   [SBC / PC]
                                          (ve: Teclado + Mouse HID)
```

---

## Diagrama de conexión

### Touchpad PS/2

| Pin Touchpad | GPIO Pico | Notas                              |
|--------------|-----------|------------------------------------|
| CLK          | GP14      | Requiere pull-up externo de 4.7 kΩ |
| DATA         | GP15      | Requiere pull-up externo de 4.7 kΩ |
| VCC          | 3.3 V     | Verificar datasheet del touchpad   |
| GND          | GND       |                                    |

> ⚠️ Algunos touchpads necesitan 5 V en VCC. En ese caso usa el pin VBUS
> del Pico y añade un nivel lógico 3.3 V/5 V en CLK y DATA.

### Teclado USB (PIO-USB Host)

| Señal | GPIO Pico | Notas                              |
|-------|-----------|------------------------------------|
| D+    | GP20      | Resistencia de 22 Ω en serie       |
| D-    | GP21      | Resistencia de 22 Ω en serie (D+ + 1) |
| VBUS  | VSYS/5 V  | Alimentar teclado desde el Pico    |
| GND   | GND       |                                    |

### USB Device (hacia SBC)

Usar el conector **micro-USB nativo** del Pico. La SBC lo enumerará como
un dispositivo HID compuesto con dos interfaces.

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
├── platformio.ini          # Configuración PlatformIO
└── src/
    ├── config.h            # Pines y constantes globales
    ├── tusb_config.h       # Configuración TinyUSB (device + host)
    ├── ps2_touchpad.h/.cpp # Driver PS/2 con ISR bit-bang
    ├── usb_host_kb.h/.cpp  # Capa USB Host para teclado
    ├── hid_composite.h/.cpp# Descriptor y envío USB Composite
    └── main.cpp            # Orquestador dual-core
```

---

## Personalización

### Cambiar pines PS/2

Editar `src/config.h`:
```cpp
#define PS2_CLK_PIN   14
#define PS2_DATA_PIN  15
```

### Cambiar pines USB Host

```cpp
#define USB_HOST_DP_PIN 20   // D+ (D- = D+ + 1)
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

### Protocolo PS/2

Los touchpads de portátil suelen ser compatibles con el protocolo PS/2
estándar (modo stream, paquetes de 3 bytes). Algunos (Synaptics, ALPS)
tienen modos extendidos accesibles con comandos adicionales. Esta base usa
el modo estándar; los modos extendidos pueden implementarse sobre ella.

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
