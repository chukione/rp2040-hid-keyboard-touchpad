# Synaptics 000743-02 Rev A — Identificación de Pines

> **No existe datasheet público** para este número de parte.
> Synaptics vendía estos módulos a fabricantes de laptops bajo NDA.
> Esta guía te permite identificar los pines de forma segura con un multímetro.

---

## Documentación de referencia disponible

| Documento | Cómo obtenerlo |
|-----------|---------------|
| **Synaptics PS/2 TouchPad Interfacing Guide v4.5** | Buscar el PDF en Google — está en varios mirrors y Scribd |
| **Driver Linux `synaptics.c`** | [kernel.org — synaptics.c](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/mouse/synaptics.c) |
| **Scancodes & PS/2 protocol** | https://www.win.tue.nl/~aeb/linux/kbd/scancodes-13.html |

---

## ¿Es PS/2 o I²C?

El `000743` es de una **generación PS/2** (Synaptics migró a I²C/SMBus ~2010+).
El `Rev A` refuerza que es hardware antiguo → **casi con certeza PS/2**.

### Prueba rápida (sin alimentar el touchpad)

Multímetro en modo **ohmios**. Mide entre cada pin del conector y VCC
(una vez que hayas identificado VCC con los pasos de abajo).

| Resultado | Interpretación |
|-----------|---------------|
| ~4.7 kΩ – 10 kΩ en dos pines | ✅ Pull-ups PS/2 → son CLK y DATA |
| Sin resistencia (~0 Ω) | Es GND |
| Sin continuidad y sin resistencia | Es VCC (antes del pull-up) |

---

## Procedimiento de identificación — Orden seguro

### Herramientas necesarias

- Multímetro (modo continuidad + modo ohmios)
- Lupa o buena iluminación
- Cables dupont o pinzas de cocodrilo

---

### Paso 1 — Identificar GND *(más fácil)*

```
Multímetro → modo CONTINUIDAD (beep)
Sonda negra → marco metálico / blindaje del touchpad
Sonda roja  → probar cada pin del conector, uno a uno
```

- El pin (o pines) que haga **beep = GND** ✓
- GND suele estar en el pin 1 o el último pin del conector
- Algunos módulos tienen 2 pines GND juntos

📝 **Anota:** Pin GND = `____`

---

### Paso 2 — Identificar VCC

Busca en la PCB del touchpad (con lupa):

```
Un condensador SMD pequeño (100 nF, marcado "104")
cerca del conector ribbon → el pin que llega a ese
condensador es VCC.
```

**Indicadores visuales adicionales:**
- Traza ancha de cobre que va al chip principal
- Si hay un regulador lineal LDO en la PCB → la entrada del regulador es VCC externa

**Voltaje esperado:**

| Señal | Voltaje típico para módulos de esta era |
|-------|----------------------------------------|
| VCC   | **5 V** (muy probable en 000743)       |
| Lógica CLK/DATA | 5 V o 3.3 V (medir en T10/T11) |

> ⚠️ **No alimentes todavía.** Identifica todos los pines antes de conectar cualquier voltaje.

📝 **Anota:** Pin VCC = `____`

---

### Paso 3 — Buscar Test Points en la PCB

Los Synaptics de esta generación tienen puntos de prueba serigrafados.
Búscalos con lupa en la PCB (pequeños círculos dorados con etiqueta `T__`):

| Test Point | Señal         | Notas |
|------------|--------------|-------|
| **T22**    | +5 V (VCC)   | A veces tras resistencia de 470 Ω |
| **T23**    | GND          | Conecta al plano de tierra |
| **T10**    | CLK (PS/2)   | Reloj del protocolo |
| **T11**    | DATA (PS/2)  | Datos bidireccionales |

Si los encuentras, **usalos directamente** para las conexiones con el Pico — son más accesibles que el conector ribbon.

📝 **Mapa de test points encontrados:**
- T22 (VCC): `encontrado / no encontrado`
- T23 (GND): `encontrado / no encontrado`
- T10 (CLK): `encontrado / no encontrado`
- T11 (DATA): `encontrado / no encontrado`

---

### Paso 4 — Identificar CLK y DATA

Una vez confirmados GND y VCC, los pines restantes son:
- CLK y DATA (señales PS/2)
- Botones físicos (si los tiene integrados)

**Método con LED (sin osciloscopio):**

```
Circuito: Pin candidato → Resistencia 1 kΩ → LED → GND
Alimenta el touchpad con VCC y GND correctos.
Mueve el dedo sobre la superficie.
```

- Si el LED **parpadea rápido al mover el dedo** → es CLK ✓
- Si el LED **cambia de estado al mover** → es DATA ✓
- Si no hay reacción → es un pin de botón o NC

📝 **Anota:**
- Pin CLK  = `____`
- Pin DATA = `____`

---

### Paso 5 — Pines de botones (si aplica)

Los botones físicos del touchpad suelen ser **switch a GND**:

```
Multímetro en continuidad.
Presiona el botón izquierdo/derecho físico del touchpad.
El pin que hace beep con GND al presionar = pin de botón.
```

| Botón  | Comportamiento eléctrico |
|--------|--------------------------|
| Izquierdo | Cierra circuito a GND al presionar |
| Derecho   | Cierra circuito a GND al presionar |

> En modo PS/2 estándar, los botones también se reportan en el byte de estado
> del paquete de datos — no necesitas conectarlos por separado al Pico si
> usas el protocolo PS/2 puro.

---

## Tabla de registro — llenar con multímetro

| # Pin conector | Señal identificada | Voltaje en reposo | Notas |
|:--------------:|-------------------|:-----------------:|-------|
| 1 | | | |
| 2 | | | |
| 3 | | | |
| 4 | | | |
| 5 | | | |
| 6 | | | |

*(Añade o quita filas según el número de pines de tu conector ribbon)*

---

## Conexión al Raspberry Pi Pico (RP2040)

Una vez identificados los pines, conectar así:

```
Touchpad          Pico (RP2040)
─────────────────────────────────────────
VCC  (5V)    →   VBUS (pin 40) o fuente 5V externa
              ⚠️  NO usar 3.3V del Pico si es módulo de 5V
GND          →   GND (cualquier pin GND del Pico)
CLK          →   GP14  ← definido en config.h
DATA         →   GP15  ← definido en config.h
```

**Pull-ups recomendados** (si el módulo no los tiene internamente):

```
CLK  → resistencia 4.7 kΩ → VCC (5V a través de divisor si es necesario)
DATA → resistencia 4.7 kΩ → VCC
```

> 💡 El RP2040 opera a **3.3 V**. Si el touchpad es de 5 V, las líneas CLK
> y DATA necesitan protección. Opciones:
> - **Divisor resistivo** simple: 2.2 kΩ + 3.3 kΩ en cada línea
> - **Convertidor de nivel bidireccional** (ej. módulo con MOSFET BSS138) — recomendado

---

## Protocolo PS/2 — Verificación rápida

Después de conectar, abre el monitor serial del Pico (115200 baud) con
`DEBUG_SERIAL` activado en `platformio.ini`:

```ini
build_flags =
    -DUSE_TINYUSB
    -DDEBUG_SERIAL     ; ← añadir esta línea
    ...
```

Salida esperada al arrancar correctamente:

```
=== PS2-USB Bridge iniciado ===
PS2: Touchpad OK (modo stream)
HID Composite: iniciado
```

Si ves `PS2: Reset FAILED` — revisar:
1. VCC y GND invertidos
2. Voltaje incorrecto (3.3V vs 5V)
3. CLK o DATA sin pull-up
4. CLK y DATA intercambiados → swap los pines

---

## Modo extendido Synaptics (opcional, para después)

Una vez que el modo estándar funcione, el touchpad puede activar su
**modo extendido Synaptics** para datos absolutos (posición X/Y exacta,
presión, detección multi-dedo básica).

La secuencia de activación es una serie de comandos `Set Resolution` (E8)
en combinación específica. El documento **"Synaptics PS/2 Interfacing Guide v4.5"**
detalla el proceso. El driver Linux `synaptics.c` es la referencia más
completa disponible públicamente.

---

## Checklist antes de encender

- [ ] GND identificado con continuidad al blindaje
- [ ] VCC identificado (5V o 3.3V confirmado)
- [ ] CLK identificado (T10 o con LED test)
- [ ] DATA identificado (T11 o con LED test)
- [ ] Nivel lógico compatible con el Pico (3.3V) — protección añadida si es 5V
- [ ] Pull-ups en CLK y DATA confirmados (internos o externos)
- [ ] Pines actualizados en `src/config.h`
