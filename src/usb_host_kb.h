// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * usb_host_kb.h – USB Host keyboard abstraction layer for RP2040
 *
 * The RP2040 acts as a USB Host via PIO-USB (Core 1).
 * TinyUSB Host callbacks run on Core 1 and push 8-byte boot-protocol HID
 * keyboard reports into a ring buffer protected by `critical_section_t` so
 * Core 0 can consume them without race conditions, torn reads, or dropped
 * key press/release transitions.
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <pico/critical_section.h>
#include "config.h"

// ── Boot-protocol HID keyboard report size ───────────────────────────────
static constexpr uint8_t KB_REPORT_SIZE = 8;

// ── HID keyboard report structure (boot protocol) ────────────────────────
struct KeyboardReport {
    uint8_t modifier;        ///< Modifier bitmask (Ctrl, Shift, Alt, GUI)
    uint8_t reserved;
    uint8_t keycodes[6];     ///< Up to 6 simultaneous keycodes
};
static_assert(sizeof(KeyboardReport) == KB_REPORT_SIZE, "KeyboardReport must be 8 bytes");

// ── USB Host keyboard manager ────────────────────────────────────────────
class USBHostKeyboard {
public:
    USBHostKeyboard() = default;

    /**
     * Initializes the critical_section spinlock and registers the singleton instance.
     * Call from Core 0 (setup) before starting USBHost.begin() on Core 1.
     */
    void begin();

    /** true once begin() has completed initialization. */
    bool isInitialized() const { return _initialized; }

    /**
     * Safely (core-safe) pops the next pending keyboard report.
     * Call from Core 0 (loop).
     * @param out Destination copy of the popped report.
     * @return true if a pending report was available.
     */
    bool popReport(KeyboardReport& out);

    /** true if a boot-protocol HID keyboard is currently connected. */
    bool isConnected() const { return _connected; }

    // ── TinyUSB Host callbacks (invoked from Core 1) ────────────────────
    static void onHIDMounted(uint8_t devAddr, uint8_t instance);
    static void onHIDUnmounted(uint8_t devAddr, uint8_t instance);
    static void onHIDReport(uint8_t devAddr, uint8_t instance,
                            uint8_t const* report, uint16_t len);

    static USBHostKeyboard* _instance;

private:
    static constexpr uint8_t QUEUE_SIZE = 16;
    static constexpr uint8_t QUEUE_MASK = QUEUE_SIZE - 1;

    void _enqueueReport(const KeyboardReport& rep);

    critical_section_t _cs          = {};
    KeyboardReport     _queue[QUEUE_SIZE] = {};
    uint8_t            _qHead       = 0;
    uint8_t            _qTail       = 0;

    volatile bool      _initialized = false;
    volatile bool      _connected   = false;
    uint8_t            _kbDevAddr   = 0;
    uint8_t            _kbInstance  = 0;
};
