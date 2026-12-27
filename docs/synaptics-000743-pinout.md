# Synaptics TM-00501-002 (PCB 000743-02 Rev A) — Referencia Técnica y Pinout

> **Estado:** ✅ Pinout verificado y probado correctamente mediante adaptador **PS/2 → USB**.

---

## Identificación del módulo

| Campo | Valor |
|-------|-------|
| **Fabricante** | Synaptics |
| **Modelo / P/N** | `TM-00501-002` |
| **PCB** | `000743-02RevA` (ensamble `920-000743-02 Rev A`) |
| **Equipo OEM asociado** | Dell Vostro 1000 (referencia Dell `QTCF2C`) |
| **Protocolo** | **PS/2** (estándar 3 bytes + modo extendido Synaptics) |
| **Alimentación** | **+5 V** (verificado con adaptador PS/2-USB) |

---

## Pinout del conector (6 pines) y Test Points

| Pin | Señal | Test Point PCB | Notas |
|:---:|-------|:--------------:|-------|
| **1** | **GND** | Plano de tierra | Masa / blindaje |
| **2** | **CLK** | **TP10** | Reloj PS/2 (bidireccional, *open-collector*) |
| **3** | **NC** | — | No conectado |
| **4** | **DATA** | **TP11** | Datos PS/2 (bidireccional, *open-collector*) |
| **5** | **NC** | — | No conectado |
| **6** | **VCC** | **TP22** | Alimentación **+5 V** |

> Los test points `TP10`, `TP11` y `TP22` permiten soldar cables directamente en la PCB sin depender del conector FFC/ribbon.

---

## Conexión al Raspberry Pi Pico (RP2040)

Pines definidos en [`src/config.h`](../src/config.h):

| Touchpad (Conector / TP) | RP2040 (Pico) | Macro en `src/config.h` | Notas |
|--------------------------|---------------|-------------------------|-------|
| **VCC** (Pin 6 / `TP22`) | **VBUS** (pin 40) | — | Alimentación **+5 V** (o fuente externa 5 V) |
| **GND** (Pin 1) | **GND** | — | Tierra común |
| **CLK** (Pin 2 / `TP10`) | **GP16** | `PS2_CLK_PIN` | Requiere adaptación 5 V ↔ 3.3 V |
| **DATA** (Pin 4 / `TP11`) | **GP17** | `PS2_DATA_PIN` | Requiere adaptación 5 V ↔ 3.3 V |

### Consideraciones eléctricas (PS/2 a 5 V con RP2040 a 3.3 V)

- Las líneas `CLK` y `DATA` son **bidireccionales en colector abierto (*open-collector*)**; en reposo permanecen en alto mediante pull-ups de **4.7 kΩ – 10 kΩ** (capacitancia máxima recomendada en el bus: `500 pF`).
- Como el touchpad opera a **5 V** y los GPIO del RP2040 son de **3.3 V** (no tolerantes a 5 V), se debe usar un **conversor de nivel bidireccional** (p. ej. módulo MOSFET `BSS138`) en `CLK` y `DATA`.
- En modo PS/2 estándar, los botones izquierdo y derecho se reportan dentro del paquete de 3 bytes por las mismas líneas `CLK`/`DATA`.

---

## Verificación con el firmware

Al activar `-DDEBUG_SERIAL` en [`platformio.ini`](../platformio.ini) y abrir el monitor serial a `115200 baud`, la inicialización correcta reporta:

```text
=== PS2-USB Bridge iniciado ===
PS2: Touchpad OK (modo stream)
HID Composite: iniciado
```

---

## Documentación de referencia

> **Nota sobre datasheets OEM:** No existe un datasheet público específico para el conjunto `TM-00501-002` / `000743-02RevA` porque Synaptics suministraba estos módulos a Dell bajo NDA. El protocolo eléctrico y lógico sigue la especificación oficial PS/2 de Synaptics listada abajo.

### Documentación local en este repositorio

- **[`docs/FYM6QKBIB8QCVZX.pdf`](./FYM6QKBIB8QCVZX.pdf)** — *Synaptics TouchPad Interfacing Guide, Second Edition* (**PN `510-000080-A`**, Rev. 2.5, 2001):
  - **§2.1 – §2.5 (pp. 4–19):** Modo relativo compatible con mouse, modo absoluto (`X`, `Y`, `Z`, `W`), queries de información y *mode byte*.
  - **§3.1 (pp. 27–28):** Interfaz eléctrica PS/2 (*open-collector*, pull-ups, conector mini-DIN-6 y variantes FFC).
  - **§3.2 – §3.6 (pp. 29–42):** Temporización de bytes, secuencia de *power-on reset*, comandos PS/2, secuencias especiales Synaptics y formato de paquetes.

### Referencias externas

| Recurso | Descripción |
|---------|-------------|
| **Synaptics PS/2 TouchPad Interfacing Guide (`PN 511-000275-01`, Rev. A/B)** | Edición posterior de la guía oficial PS/2 de Synaptics (cubre queries extendidas, capacidades, presión `Z`, ancho `W`, gestos y modo pass-through; archivada en repositorios técnicos como ManualLib / Studylib / Scribd). |
| **[Linux Kernel — `drivers/input/mouse/synaptics.c`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/synaptics.c)** | Implementación de referencia más completa del protocolo extendido Synaptics PS/2 (detección, secuencias `E8`, paquetes absolutos y quirks de hardware). |
| **[Linux Kernel — `drivers/input/mouse/synaptics.h`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/synaptics.h)** | Definiciones de registros, bits de capacidad y comandos Synaptics. |
| **[Linux Kernel — `drivers/input/mouse/psmouse-base.c`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/psmouse-base.c)** | Implementación base del protocolo PS/2 para dispositivos apuntadores. |
| **[Linux Kernel Input Documentation](https://www.kernel.org/doc/html/latest/input/index.html)** | Documentación general del subsistema de entrada y `serio`/PS/2 en Linux. |
| **[Andries Brouwer — PS/2 Mouse Protocol](https://www.win.tue.nl/~aeb/linux/kbd/scancodes-13.html)** | Referencia concisa del protocolo PS/2 estándar y formato de paquetes de mouse. |
