// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * hid_composite.h – USB Composite HID device descriptors and report sender
 *
 * Exposes two HID interfaces to the host (Cyberdeck / Lapdock / SBC / PC):
 *   Interface 0 → Keyboard (HID Keyboard, boot protocol)
 *   Interface 1 → Mouse    (HID Mouse, 3 buttons + X/Y + vertical wheel + horizontal pan)
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include "config.h"
#include "usb_host_kb.h"

class HIDComposite {
public:
    HIDComposite() = default;

    /** Initializes TinyUSB Device with the composite descriptors and re-enumerates if already mounted. */
    void begin();

    /**
     * Attempts to send a keyboard report to the host.
     * @param report 8-byte boot-protocol HID keyboard report.
     * @return true if accepted by the USB endpoint; false if busy or unmounted.
     */
    bool sendKeyboard(const KeyboardReport& report);

    /**
     * Attempts to send a mouse report to the host.
     * @param dx, dy  Relative motion [-127, 127].
     * @param buttons Button bitmask (bit0=left, bit1=right, bit2=middle).
     * @param wheel   Vertical scroll [-127, 127] (+ up, - down).
     * @param pan     Horizontal AC Pan scroll [-127, 127] (+ right, - left).
     * @return true if accepted by the USB endpoint; false if busy or unmounted.
     */
    bool sendMouse(int8_t dx, int8_t dy, uint8_t buttons, int8_t wheel = 0, int8_t pan = 0);

    /** true if the USB host has enumerated this device. */
    bool isMounted() const;

private:
    Adafruit_USBD_HID _hidKB;
    Adafruit_USBD_HID _hidMouse;

    static const uint8_t  _descKB[];
    static const uint16_t _descKBLen;

    static const uint8_t  _descMouse[];
    static const uint16_t _descMouseLen;
};
