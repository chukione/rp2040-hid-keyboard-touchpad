// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * hid_composite.cpp – USB Composite HID device implementation
 *
 * USB HID 1.11 compliant descriptors for broad compatibility with
 * Linux (Raspberry Pi / Orange Pi), Android / Samsung DeX, and BIOS/UEFI.
 */

#include "hid_composite.h"

// ── HID Descriptor: Keyboard (boot protocol, 8 bytes) ────────────────────
const uint8_t HIDComposite::_descKB[] = {
    HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_KEYBOARD),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),

        // Modifier keys (8 bits)
        HID_USAGE_PAGE(HID_USAGE_PAGE_KEYBOARD),
        HID_USAGE_MIN(224),
        HID_USAGE_MAX(231),
        HID_LOGICAL_MIN(0),
        HID_LOGICAL_MAX(1),
        HID_REPORT_COUNT(8),
        HID_REPORT_SIZE(1),
        HID_INPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),

        // Reserved byte
        HID_REPORT_COUNT(1),
        HID_REPORT_SIZE(8),
        HID_INPUT(HID_CONSTANT),

        // Keyboard LEDs (5 bits used + 3 bits padding)
        HID_USAGE_PAGE(HID_USAGE_PAGE_LED),
        HID_USAGE_MIN(1),
        HID_USAGE_MAX(5),
        HID_REPORT_COUNT(5),
        HID_REPORT_SIZE(1),
        HID_OUTPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),
        HID_REPORT_COUNT(1),
        HID_REPORT_SIZE(3),
        HID_OUTPUT(HID_CONSTANT),

        // 6 simultaneous keycodes (6 bytes)
        HID_USAGE_PAGE(HID_USAGE_PAGE_KEYBOARD),
        HID_USAGE_MIN(0),
        HID_USAGE_MAX_N(255, 2),
        HID_LOGICAL_MIN(0),
        HID_LOGICAL_MAX_N(255, 2),
        HID_REPORT_COUNT(6),
        HID_REPORT_SIZE(8),
        HID_INPUT(HID_DATA | HID_ARRAY | HID_ABSOLUTE),

    HID_COLLECTION_END
};
const uint16_t HIDComposite::_descKBLen = sizeof(_descKB);

// ── HID Descriptor: Mouse (3 buttons, X/Y, vertical wheel, horizontal pan) ──
const uint8_t HIDComposite::_descMouse[] = {
    HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_MOUSE),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),

        HID_USAGE(HID_USAGE_DESKTOP_POINTER),
        HID_COLLECTION(HID_COLLECTION_PHYSICAL),

            // Buttons (3 bits)
            HID_USAGE_PAGE(HID_USAGE_PAGE_BUTTON),
            HID_USAGE_MIN(1),
            HID_USAGE_MAX(3),
            HID_LOGICAL_MIN(0),
            HID_LOGICAL_MAX(1),
            HID_REPORT_COUNT(3),
            HID_REPORT_SIZE(1),
            HID_INPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),

            // 5-bit padding
            HID_REPORT_COUNT(1),
            HID_REPORT_SIZE(5),
            HID_INPUT(HID_CONSTANT),

            // X, Y axes and vertical wheel (relative, -127 to 127)
            HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
            HID_USAGE(HID_USAGE_DESKTOP_X),
            HID_USAGE(HID_USAGE_DESKTOP_Y),
            HID_USAGE(HID_USAGE_DESKTOP_WHEEL),
            HID_LOGICAL_MIN(0x81),
            HID_LOGICAL_MAX(0x7F),
            HID_REPORT_COUNT(3),
            HID_REPORT_SIZE(8),
            HID_INPUT(HID_DATA | HID_VARIABLE | HID_RELATIVE),

            // Horizontal scroll AC Pan (relative, -127 to 127)
            HID_USAGE_PAGE(HID_USAGE_PAGE_CONSUMER),
            HID_USAGE_N(HID_USAGE_CONSUMER_AC_PAN, 2),
            HID_LOGICAL_MIN(0x81),
            HID_LOGICAL_MAX(0x7F),
            HID_REPORT_COUNT(1),
            HID_REPORT_SIZE(8),
            HID_INPUT(HID_DATA | HID_VARIABLE | HID_RELATIVE),

        HID_COLLECTION_END,
    HID_COLLECTION_END
};
const uint16_t HIDComposite::_descMouseLen = sizeof(_descMouse);

// ── begin() ──────────────────────────────────────────────────────────────
void HIDComposite::begin() {
    if (!TinyUSBDevice.isInitialized()) {
        TinyUSBDevice.begin(0);
    }

    // USB device identity (configured in platformio.ini)
    TinyUSBDevice.setID(USB_VID, USB_PID);
    TinyUSBDevice.setManufacturerDescriptor(USB_MANUFACTURER);
    TinyUSBDevice.setProductDescriptor(USB_PRODUCT);

    // Interface 0: keyboard
    _hidKB.setPollInterval(2);
    _hidKB.setReportDescriptor(_descKB, _descKBLen);
    _hidKB.setStringDescriptor("PS2-USB Keyboard");
    _hidKB.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
    _hidKB.begin();

    // Interface 1: mouse
    _hidMouse.setPollInterval(2);
    _hidMouse.setReportDescriptor(_descMouse, _descMouseLen);
    _hidMouse.setStringDescriptor("PS2-USB Mouse");
    _hidMouse.setBootProtocol(HID_ITF_PROTOCOL_MOUSE);
    _hidMouse.begin();

    // Force USB re-enumeration so the host reads the custom VID/PID and
    // both HID interfaces even if enumeration already began before setup().
    TinyUSBDevice.detach();
    delay(20);
    TinyUSBDevice.attach();
}

// ── Report transmission ──────────────────────────────────────────────────
bool HIDComposite::isMounted() const {
    return TinyUSBDevice.mounted();
}

bool HIDComposite::sendKeyboard(const KeyboardReport& report) {
    if (!isMounted()) return false;
    if (TinyUSBDevice.suspended()) {
        TinyUSBDevice.remoteWakeup();
        return false;
    }
    if (!_hidKB.ready()) return false;
    return _hidKB.sendReport(0, &report, sizeof(report));
}

bool HIDComposite::sendMouse(int8_t dx, int8_t dy, uint8_t buttons, int8_t wheel, int8_t pan) {
    if (!isMounted()) return false;
    if (TinyUSBDevice.suspended()) {
        TinyUSBDevice.remoteWakeup();
        return false;
    }
    if (!_hidMouse.ready()) return false;

    uint8_t buf[5];
    buf[0] = buttons & 0x07;
    buf[1] = (uint8_t)dx;
    buf[2] = (uint8_t)dy;
    buf[3] = (uint8_t)wheel;
    buf[4] = (uint8_t)pan;
    return _hidMouse.sendReport(0, buf, sizeof(buf));
}
