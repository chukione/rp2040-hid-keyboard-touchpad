// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * config.h – Global pin definitions and tuning parameters
 *
 *  ┌──────────────────────────────────────────────────────┐
 *  │  RP2040 — PS/2 TouchPad + USB Keyboard → USB Composite│
 *  └──────────────────────────────────────────────────────┘
 *
 *  Wiring overview (adjust to match your physical build):
 *
 *    PS/2 TouchPad (5 V via BSS138 bidirectional level shifter)
 *    ──────────────────────────────────────────────────────────
 *    CLK   → GP16  (pin 21)  (via BSS138 LV1 ↔ HV1 with 10 kΩ pull-ups)
 *    DATA  → GP17  (pin 22)  (via BSS138 LV2 ↔ HV2 with 10 kΩ pull-ups)
 *    VCC   → VBUS  (5 V)
 *    GND   → GND
 *
 *    USB Host (keyboard via PIO-USB)
 *    ───────────────────────────────
 *    D+    → GP14  (pin 19)  ← 22 Ω series resistor recommended
 *    D-    → GP15  (pin 20)  ← always D+ + 1 (PIO_USB_PINOUT_DPDM)
 *    VBUS  → 5 V (VBUS/VSYS or powered USB hub)
 *    GND   → GND
 *
 *    USB Device (to Cyberdeck / 3D-printed Lapdock / SBC / Samsung DeX)
 *    ──────────────────────────────────────────────────────────────────
 *    Uses the Pico's native micro-USB port
 */

#pragma once

// ── USB Device Identity ──────────────────────────────────────────────────
// Configured from platformio.ini (-DUSB_VID / -DUSB_PID / ...).
// VID 0xF055 (FOSS/DIY) is outside usb.ids so `lsusb` displays our custom
// descriptors ("DIY PS2-USB Bridge") instead of "Raspberry Pi Pico".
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
#define PS2_CLK_PIN   16      ///< GPIO for PS/2 clock
#define PS2_DATA_PIN  17      ///< GPIO for PS/2 data

// ── USB Host (PIO-USB) ──────────────────────────────────────────────────
#define USB_HOST_DP_PIN 14                    ///< USB Host D+ pin
#define USB_HOST_DM_PIN (USB_HOST_DP_PIN + 1) ///< D- is always D+ + 1 in PIO-USB

// ── TouchPad behavior ────────────────────────────────────────────────────
/** Pointer speed multiplier (1 = normal, 2 = double speed) */
#define MOUSE_SCALE     1

/** Minimum motion threshold (1 = maximum precision, no deadzone) */
#define MOVE_THRESHOLD  1

// ── Synaptics Absolute + W-mode (two-finger scroll) ──────────────────────
/** 1 = enable Synaptics Absolute + W-mode when supported; 0 = classic PS/2 Relative only */
#define SYNAPTICS_ABSOLUTE_MODE 1

/** Raw absolute units per HID cursor count (lower = faster cursor) */
#define ABS_CURSOR_DIV          10

/** Raw absolute units per vertical wheel detent (lower = faster scroll) */
#define ABS_SCROLL_DIV          180

/** Raw absolute units per horizontal AC Pan detent */
#define ABS_PAN_DIV             220

/** 1 = natural scrolling (swipe up pushes content up); 0 = classic wheel direction */
#define SCROLL_NATURAL          1

/** 1 = enable two-finger horizontal scroll (AC Pan); 0 = vertical only */
#define SCROLL_HORIZONTAL       1

/** 1 = 1-finger tap (left click) and 2-finger tap (right click) in Absolute mode; 0 = physical buttons only */
#define ENABLE_TAP_CLICK        1

/** Minimum W width threshold used only as fallback if the pad lacks capMultiFinger */
#define SYN_WIDE_W_SCROLL_MIN   9

// ── Serial debug macros (use ONLY from Core 0) ──────────────────────────
#ifdef DEBUG_SERIAL
  #define DBG_PRINT(...)   Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)
  #define DBG_PRINTLN(...)
#endif
