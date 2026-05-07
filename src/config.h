/**
 * config.h  – Pines y parámetros globales del proyecto
 *
 *  ┌──────────────────────────────────────────────────────┐
 *  │  RP2040 — PS/2 Touchpad + USB Keyboard → USB Composite│
 *  └──────────────────────────────────────────────────────┘
 *
 *  Esquema de pines (ajusta según tu cableado físico):
 *
 *    PS/2 Touchpad
 *    ─────────────
 *    CLK   → GP14
 *    DATA  → GP15
 *    VCC   → 3.3 V  (algunos touchpads toleran 3.3 V; verificar datasheet)
 *    GND   → GND
 *
 *    USB Host (teclado)
 *    ──────────────────
 *    D+    → GP20   (pin 26)  ← resistencia de 22 Ω en serie recomendada
 *    D-    → GP21   (pin 27)  ← resistencia de 22 Ω en serie recomendada
 *    VBUS  → 5 V del Pico (VSYS o pin VBUS)
 *    GND   → GND
 *
 *    USB Device (hacia SBC)
 *    ──────────────────────
 *    Usa el conector USB nativo del Pico (micro-USB)
 */

#pragma once

// ── PS/2 ────────────────────────────────────────────────────────────────
#define PS2_CLK_PIN   14      ///< GPIO para reloj PS/2
#define PS2_DATA_PIN  15      ///< GPIO para datos PS/2

/** Intervalo de polling del PS/2 en µs (no bloquea; usa interrupción) */
#define PS2_POLL_US   1000

// ── USB Host ─────────────────────────────────────────────────────────────
#define USB_HOST_DP_PIN 20    ///< D+  del puerto USB Host
#define USB_HOST_DM_PIN 21    ///< D-  del puerto USB Host

// ── Comportamiento del touchpad ──────────────────────────────────────────
/** Factor de escala del movimiento (1 = sin escala, 2 = doble velocidad) */
#define MOUSE_SCALE     1

/** Umbral mínimo de movimiento para considerar un toque real */
#define MOVE_THRESHOLD  2

// ── Depuración ───────────────────────────────────────────────────────────
#ifdef DEBUG_SERIAL
  #define DBG_PRINT(...)   Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)
  #define DBG_PRINTLN(...)
#endif
