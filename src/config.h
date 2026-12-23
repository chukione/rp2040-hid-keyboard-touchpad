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
 *    CLK   → GP14  (pull-up 4.7 kΩ + conversor de nivel si touchpad es 5 V)
 *    DATA  → GP15  (pull-up 4.7 kΩ + conversor de nivel si touchpad es 5 V)
 *    VCC   → 5 V o 3.3 V según datasheet del touchpad
 *    GND   → GND
 *
 *    USB Host (teclado via PIO-USB)
 *    ──────────────────────────────
 *    D+    → GP20  (pin 26)  ← resistencia de 22 Ω en serie recomendada
 *    D-    → GP21  (pin 27)  ← siempre D+ + 1 (PIO_USB_PINOUT_DPDM)
 *    VBUS  → 5 V (VBUS/VSYS o hub USB alimentado)
 *    GND   → GND
 *
 *    USB Device (hacia hub USB → Samsung DeX / Orange Pi)
 *    ────────────────────────────────────────────────────
 *    Usa el conector USB nativo del Pico (micro-USB)
 */

#pragma once

// ── Identidad USB Device ────────────────────────────────────────────────
// VID:PID fuera de usb.ids (0xCAFE:0x4005) para que `lsusb` muestre los
// descriptores propios ("DIY PS2-USB Bridge") y nunca "Raspberry Pi Pico".
#define USB_DEV_VID          0xCAFE
#define USB_DEV_PID          0x4005
#define USB_DEV_MANUFACTURER "DIY"
#define USB_DEV_PRODUCT      "PS2-USB Bridge"

// ── PS/2 ────────────────────────────────────────────────────────────────
#define PS2_CLK_PIN   14      ///< GPIO para reloj PS/2
#define PS2_DATA_PIN  15      ///< GPIO para datos PS/2

// ── USB Host (PIO-USB) ──────────────────────────────────────────────────
#define USB_HOST_DP_PIN 20                    ///< D+ del puerto USB Host
#define USB_HOST_DM_PIN (USB_HOST_DP_PIN + 1) ///< D- siempre es D+ + 1 en PIO-USB

// ── Comportamiento del touchpad ──────────────────────────────────────────
/** Factor de escala del movimiento (1 = normal, 2 = doble velocidad) */
#define MOUSE_SCALE     1

/** Umbral mínimo de movimiento (1 = máxima precisión, sin zona muerta) */
#define MOVE_THRESHOLD  1

// ── Depuración (usar SOLO desde Core 0) ─────────────────────────────────
#ifdef DEBUG_SERIAL
  #define DBG_PRINT(...)   Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)
  #define DBG_PRINTLN(...)
#endif
