# Notas de migración a producción — Waveshare RP2040-Zero

> Estado: **Pendiente** (actualmente en prototipado sobre Raspberry Pi Pico en protoboard).
> Documento de referencia para cuando se pase el proyecto a un **RP2040-Zero** definitivo.

---

## 1. Reasignación de pines (headers del RP2040-Zero)

En el **Waveshare RP2040-Zero**, no todos los GPIO usados en el prototipo con Pico están expuestos en los headers exteriores:

| Señal | Pico (actual) | Estado en RP2040-Zero | Propuesta para RP2040-Zero |
|-------|:-------------:|-----------------------|:--------------------------:|
| USB Host `D+` (`R1` 22 Ω) | `GP14` | Expuesto (borde izquierdo) | **`GP14`** (sin cambios) |
| USB Host `D-` (`R2` 22 Ω) | `GP15` | Expuesto (borde izquierdo) | **`GP15`** (sin cambios) |
| PS/2 `CLK` (vía BSS138 `LV1`) | `GP16` | **NO expuesto** (cableado internamente al LED WS2812 RGB) | **`GP26`** (borde izquierdo) |
| PS/2 `DATA` (vía BSS138 `LV2`) | `GP17` | **NO expuesto** (solo pad SMD trasero) | **`GP27`** (borde izquierdo) |
| Alimentación +5 V (`HV` / VBUS Host / TouchPad) | `VBUS` (pin 40) | Pin `5V` (borde izquierdo) | **`5V`** |
| Referencia +3.3 V (`LV` BSS138) | `3V3(OUT)` (pin 36) | Pin `3V3` (borde izquierdo) | **`3V3`** |
| Tierra común | `GND` | Pin `GND` (borde izquierdo) | **`GND`** |

> Con `GP26`/`GP27` para PS/2 y `GP14`/`GP15` para PIO-USB, **todas las conexiones** (`5V`, `GND`, `3V3`, `GP27`, `GP26`, `GP15`, `GP14`) quedan en el mismo borde izquierdo del RP2040-Zero.
> (Alternativa si se prefieren pines digitales puros en el otro lado: `GP2`/`GP3` en el borde derecho o `GP12`/`GP13` en el borde inferior.)

### Cambios de código al migrar
En [`src/config.h`](../src/config.h), permitir override desde `platformio.ini` con `#ifndef`:
```cpp
#ifndef PS2_CLK_PIN
  #define PS2_CLK_PIN   16
#endif
#ifndef PS2_DATA_PIN
  #define PS2_DATA_PIN  17
#endif
```
Y agregar un entorno `[env:rp2040zero]` en [`platformio.ini`](../platformio.ini) (con `board = waveshare_rp2040_zero`, `-DPS2_CLK_PIN=26`, `-DPS2_DATA_PIN=27` y sin `-DDEBUG_SERIAL`).

---

## 2. Eliminar el puerto serie USB (`/dev/ttyACM0`) en producción

Comentar `-DDEBUG_SERIAL` en [`platformio.ini`](../platformio.ini) **no basta** por sí solo para ocultar `/dev/ttyACM0`: únicamente suprime los `Serial.print` y la espera inicial de 4 s, pero `arduino-pico` + `Adafruit_TinyUSB` sigue registrando la interfaz USB CDC antes de `setup()`.

Para que el host vea **únicamente Teclado + Mouse HID** (sin interfaz `cdc_acm`):

1. Comentar o eliminar `-DDEBUG_SERIAL` en `platformio.ini`.
2. En [`src/hid_composite.cpp`](../src/hid_composite.cpp), al principio de `HIDComposite::begin()` —antes de registrar `_hidKB` y `_hidMouse` y de ejecutar `TinyUSBDevice.detach()` / `attach()`—, añadir:
   ```cpp
   #ifndef DEBUG_SERIAL
       // Quita la interfaz USB CDC (/dev/ttyACM0) del descriptor antes de registrar HID
       Serial.end();
   #endif
   ```
   *(En `Adafruit_USBD_CDC::end()`, esto invoca `TinyUSBDevice.clearConfiguration()` limpiando el descriptor de configuración previo.)*

### Precaución al flashear sin CDC
Sin puerto serial USB se pierde el auto-reset por toque a 1200 baud. Para volver a flashear la placa en producción:
- Mantener presionado el botón **BOOT** del RP2040-Zero y pulsar **RESET** (o mantener **BOOT** al conectar el cable USB-C) para entrar en modo `RPI-RP2`.

---

## 3. Checklist rápido antes del montaje final
- [ ] Validar scroll con dos dedos y tap-to-click en el prototipo de protoboard (ajustar `ABS_CURSOR_DIV`, `ABS_SCROLL_DIV`, `SCROLL_NATURAL` en `src/config.h`).
- [ ] Agregar entorno `[env:rp2040zero]` en `platformio.ini` con `GP26`/`GP27` y sin `-DDEBUG_SERIAL`.
- [ ] Agregar `#ifndef DEBUG_SERIAL Serial.end(); #endif` en `HIDComposite::begin()`.
- [ ] Verificar con `dmesg` / `lsusb -v` en el host que solo se enumeran las dos interfaces HID (sin `cdc_acm`).
- [ ] Actualizar esquemático (`docs/hardware/ps2-usb-bridge.sch`) si se pasa a PCB o protoboard definitivo con RP2040-Zero.
