/**
 * config.h – Pines y parámetros globales del proyecto
 *
 *  ┌──────────────────────────────────────────────────────┐
 *  │  RP2040 — PS/2 Touchpad + USB Keyboard → USB Composite│
 *  └──────────────────────────────────────────────────────┘
 *
 *  Esquema de pines (ajusta según tu cableado físico):
 *
 *    PS/2 Touchpad
 *    ─────────────
 *    CLK   → GP16  (pin 21)  (pull-up 4.7 kΩ + conversor de nivel si touchpad es 5 V)
 *    DATA  → GP17  (pin 22)  (pull-up 4.7 kΩ + conversor de nivel si touchpad es 5 V)
 *    VCC   → 5 V o 3.3 V según datasheet del touchpad
 *    GND   → GND
 *
 *    USB Host (teclado via PIO-USB)
 *    ──────────────────────────────
 *    D+    → GP14  (pin 19)  ← resistencia de 22 Ω en serie recomendada
 *    D-    → GP15  (pin 20)  ← siempre D+ + 1 (PIO_USB_PINOUT_DPDM)
 *    VBUS  → 5 V (VBUS/VSYS o hub USB alimentado)
 *    GND   → GND
 *
 *    USB Device (hacia hub USB → Samsung DeX / Orange Pi)
 *    ────────────────────────────────────────────────────
 *    Usa el conector USB nativo del Pico (micro-USB)
 */

#pragma once

// ── Identidad USB Device ────────────────────────────────────────────────
// Configurados desde platformio.ini (-DUSB_VID / -DUSB_PID / ...).
// VID 0xF055 (FOSS/DIY) fuera de usb.ids para que `lsusb` muestre los
// descriptores propios ("DIY PS2-USB Bridge") y nunca "Raspberry Pi Pico".
#ifndef USB_VID
  #define USB_VID          0xF055
#endif
#ifndef USB_PID
  #define USB_PID          0x4005
#endif
#ifndef USB_MANUFACTURER
  #define USB_MANUFACTURER "DIY"
#endif
#ifndef USB_PRODUCT
  #define USB_PRODUCT      "PS2-USB Bridge"
#endif

// ── PS/2 ────────────────────────────────────────────────────────────────
#define PS2_CLK_PIN   16      ///< GPIO para reloj PS/2
#define PS2_DATA_PIN  17      ///< GPIO para datos PS/2

// ── USB Host (PIO-USB) ──────────────────────────────────────────────────
#define USB_HOST_DP_PIN 14                    ///< D+ del puerto USB Host
#define USB_HOST_DM_PIN (USB_HOST_DP_PIN + 1) ///< D- siempre es D+ + 1 en PIO-USB

// ── Comportamiento del touchpad ──────────────────────────────────────────
/** Factor de escala del movimiento (1 = normal, 2 = doble velocidad) */
#define MOUSE_SCALE     1

/** Umbral mínimo de movimiento (1 = máxima precisión, sin zona muerta) */
#define MOVE_THRESHOLD  1

// ── Modo Synaptics Absoluto + W-mode (scroll con dos dedos) ──────────────
/** 1 = activar modo Synaptics Absoluto + W-mode si el pad lo soporta; 0 = solo PS/2 relativo */
#define SYNAPTICS_ABSOLUTE_MODE 1

/** Divisor de coordenadas absolutas a cuentas HID de cursor (menor = cursor más rápido) */
#define ABS_CURSOR_DIV          10

/** Divisor de coordenadas absolutas a pasos de rueda vertical (menor = scroll más rápido) */
#define ABS_SCROLL_DIV          180

/** Divisor de coordenadas absolutas a pasos de scroll horizontal AC Pan */
#define ABS_PAN_DIV             220

/** 1 = scroll natural (subir dedos desplaza contenido hacia arriba); 0 = scroll clásico */
#define SCROLL_NATURAL          1

/** 1 = habilitar scroll horizontal con 2 dedos (AC Pan); 0 = solo vertical */
#define SCROLL_HORIZONTAL       1

/** 1 = tap 1 dedo (clic izq) y tap 2 dedos (clic der) en modo absoluto; 0 = solo botones físicos */
#define ENABLE_TAP_CLICK        1

/** Umbral de ancho W usado solo como respaldo si el pad no tiene capMultiFinger */
#define SYN_WIDE_W_SCROLL_MIN   9

// ── Depuración (usar SOLO desde Core 0) ─────────────────────────────────
#ifdef DEBUG_SERIAL
  #define DBG_PRINT(...)   Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)
  #define DBG_PRINTLN(...)
#endif
