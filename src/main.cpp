// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * main.cpp – Entry point for the PS2-USB HID Bridge firmware
 *
 * ┌──────────────────────────────────────────────────────────────┐
 * │               RP2040 — PS2-USB HID Bridge                    │
 * │                                                              │
 * │   [PS/2 TouchPad]─GP16/GP17──▶ ps2_touchpad.cpp             │
 * │                                          │                   │
 * │   [USB Keyboard]──GP14/GP15──▶ usb_host_kb.cpp              │
 * │   (PIO-USB Host)                         │                   │
 * │                                          ▼                   │
 * │                              hid_composite.cpp               │
 * │                                          │                   │
 * │           [micro-USB]──▶ Cyberdeck / 3D-Printed Lapdock     │
 * └──────────────────────────────────────────────────────────────┘
 *
 * Dual-core architecture:
 * • Core 0: PS/2 TouchPad (ISR + Synaptics parsing) and USB Device HID output
 * • Core 1: USBHost.task() (PIO-USB polling for external keyboard)
 *
 * Requirements:
 * • F_CPU must be an exact multiple of 12 MHz (120 MHz in platformio.ini) for Pico-PIO-USB.
 */

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <pio_usb.h>
#include <hardware/clocks.h>

#include "config.h"
#include "ps2_touchpad.h"
#include "usb_host_kb.h"
#include "hid_composite.h"

// ── Global instances ─────────────────────────────────────────────────────
PS2Touchpad        touchpad;
USBHostKeyboard    usbKb;
HIDComposite       composite;
Adafruit_USBH_Host USBHost;

// ── HID transmission state (Core 0 only) ─────────────────────────────────
static KeyboardReport lastSentKbReport = {};
static KeyboardReport pendingKbReport  = {};
static bool           kbNeedsFlush     = false;
static bool           lastKbConnected  = false;

static int32_t        accumDx          = 0;
static int32_t        accumDy          = 0;
static int32_t        accumWheel       = 0;
static int32_t        accumPan         = 0;
static uint8_t        pendingButtons   = 0;
static uint8_t        lastSentButtons  = 0;
static bool           hasPendingBtnEvt = false;

// ──────────────────────────────────────────────────────────────────────────
//  CORE 1 – USB Host task (PIO-USB)
// ──────────────────────────────────────────────────────────────────────────
void setup1() {
    // Wait until Core 0 initializes the spinlock and usbKb singleton
    while (!usbKb.isInitialized()) {
        delay(1);
    }

    // Verify Pico-PIO-USB clock requirement (exact multiple of 12 MHz)
    uint32_t cpuHz = clock_get_hz(clk_sys);
    if ((cpuHz % 12000000UL) != 0) {
        // Do not start PIO-USB with an invalid system clock
        while (true) {
            delay(100);
        }
    }

    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = USB_HOST_DP_PIN;

    USBHost.configure_pio_usb(1, &pio_cfg);
    USBHost.begin(1);
}

void loop1() {
    USBHost.task();
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Setup
// ──────────────────────────────────────────────────────────────────────────
void setup() {
    // 1. Initialize synchronized queue for Core 1 before USB Host starts
    usbKb.begin();

    // 2. Register HID interfaces BEFORE any delay/Serial wait and
    //    re-enumerate if the host already began enumeration.
    composite.begin();

#ifdef DEBUG_SERIAL
    Serial.begin(115200);
    // Wait up to 4 s for the Serial Monitor to connect so startup logs aren't missed
    uint32_t serialWaitStart = millis();
    while (!Serial && (millis() - serialWaitStart) < 4000) {
        delay(10);
    }
    delay(100);
    DBG_PRINTLN("=== PS2-USB Bridge started ===");
#endif

    // 3. Initialize PS/2 touchpad
    if (!touchpad.begin()) {
        DBG_PRINTLN("WARN: PS/2 touchpad not detected. Forwarding keyboard only.");
    }

    DBG_PRINTLN("Setup complete.");
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Main loop
// ──────────────────────────────────────────────────────────────────────────
void loop() {
    // ── 1. Process USB Host keyboard ─────────────────────────────────────
    bool kbConnected = usbKb.isConnected();
    if (kbConnected != lastKbConnected) {
        lastKbConnected = kbConnected;
        DBG_PRINTLN(kbConnected ? "USB Host: Keyboard connected"
                                : "USB Host: Keyboard disconnected");
    }

    // Pop the next queued report only once the previous one has been sent
    if (!kbNeedsFlush) {
        KeyboardReport rep;
        if (usbKb.popReport(rep)) {
            if (memcmp(&rep, &lastSentKbReport, sizeof(KeyboardReport)) != 0) {
                pendingKbReport = rep;
                kbNeedsFlush = true;
            }
        }
    }

    if (kbNeedsFlush && composite.isMounted()) {
        if (composite.sendKeyboard(pendingKbReport)) {
            lastSentKbReport = pendingKbReport;
            kbNeedsFlush = false;
        }
    }

    // ── 2. Process PS/2 touchpad ─────────────────────────────────────────
    if (!composite.isMounted()) {
        // Drain packets while unmounted to keep the PS/2 stream synchronized
        // without accumulating stale cursor jumps.
        PS2Packet ps2pkt;
        while (touchpad.update(ps2pkt)) {
            uint8_t buttons = 0;
            if (ps2pkt.left)   buttons |= 0x01;
            if (ps2pkt.right)  buttons |= 0x02;
            if (ps2pkt.middle) buttons |= 0x04;
            pendingButtons  = buttons;
            lastSentButtons = buttons;
        }
        accumDx          = 0;
        accumDy          = 0;
        accumWheel       = 0;
        accumPan         = 0;
        hasPendingBtnEvt = false;
        return;
    }

    // If no button edge is waiting to be sent, drain PS/2 packets while
    // accumulating motion and scroll deltas until button state changes.
    if (!hasPendingBtnEvt) {
        PS2Packet ps2pkt;
        while (touchpad.update(ps2pkt)) {
            accumDx    += ps2pkt.dx;
            accumDy    += ps2pkt.dy;
            accumWheel += ps2pkt.wheel;
            accumPan   += ps2pkt.pan;

            uint8_t buttons = 0;
            if (ps2pkt.left)   buttons |= 0x01;
            if (ps2pkt.right)  buttons |= 0x02;
            if (ps2pkt.middle) buttons |= 0x04;

            if (buttons != pendingButtons) {
                pendingButtons   = buttons;
                hasPendingBtnEvt = true;
                // Stop draining so a fast click isn't merged with its release
                break;
            }
        }
    }

    // Send HID mouse report whenever there is motion, scroll, or a button change
    bool btnChanged = (pendingButtons != lastSentButtons);
    bool hasMove    = (abs(accumDx) >= MOVE_THRESHOLD) || (abs(accumDy) >= MOVE_THRESHOLD);
    bool hasScroll  = (accumWheel != 0) || (accumPan != 0);

    if (btnChanged || hasMove || hasScroll) {
        int8_t sendDx    = (abs(accumDx) >= MOVE_THRESHOLD) ? (int8_t)constrain(accumDx, -127, 127) : 0;
        int8_t sendDy    = (abs(accumDy) >= MOVE_THRESHOLD) ? (int8_t)constrain(accumDy, -127, 127) : 0;
        int8_t sendWheel = (int8_t)constrain(accumWheel, -127, 127);
        int8_t sendPan   = (int8_t)constrain(accumPan, -127, 127);

        if (composite.sendMouse(sendDx, sendDy, pendingButtons, sendWheel, sendPan)) {
            accumDx          -= sendDx;
            accumDy          -= sendDy;
            accumWheel       -= sendWheel;
            accumPan         -= sendPan;
            lastSentButtons   = pendingButtons;
            hasPendingBtnEvt  = false;
        }
    }
}
