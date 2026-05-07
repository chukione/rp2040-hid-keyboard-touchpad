/**
 * tusb_config.h – Configuración del stack TinyUSB
 *
 * Este archivo es requerido por TinyUSB cuando se usa con arduino-pico.
 * Define los roles (device + host) y el número de interfaces.
 *
 * REFERENCIA: https://docs.tinyusb.org/en/latest/reference/getting_started.html
 */

#pragma once

// ── Arquitectura ──────────────────────────────────────────────────────────
#define CFG_TUSB_MCU              OPT_MCU_RP2040

// ── Modos activos ─────────────────────────────────────────────────────────
#define CFG_TUH_ENABLED           1   ///< USB Host habilitado
#define CFG_TUD_ENABLED           1   ///< USB Device habilitado

// ── PIO-USB para Host ─────────────────────────────────────────────────────
#define CFG_TUH_RPI_PIO_USB       1   ///< Usar PIO-USB para el host
#define CFG_TUH_MAX_SPEED         OPT_MODE_LOW_SPEED  // Teclados son FS/LS

// ── Host: interfaces HID ──────────────────────────────────────────────────
#define CFG_TUH_HID               4   ///< Máx. instancias HID en el host

// ── Device: interfaces HID ────────────────────────────────────────────────
#define CFG_TUD_HID               2   ///< 2 interfaces: teclado + mouse

// ── Tamaños de buffer ─────────────────────────────────────────────────────
#define CFG_TUD_HID_EP_BUFSIZE    16
#define CFG_TUH_HID_EPIN_BUFSIZE  64
#define CFG_TUH_HID_EPOUT_BUFSIZE 64

// ── Logging de depuración TinyUSB ─────────────────────────────────────────
// Descomentar solo para debug profundo (consume mucho RAM/flash)
// #define CFG_TUSB_DEBUG 2

// ── RTOS (ninguno, usamos bare-metal) ────────────────────────────────────
#define CFG_TUSB_OS               OPT_OS_NONE
