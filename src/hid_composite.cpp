/**
 * hid_composite.cpp – Implementación del dispositivo USB Composite HID
 *
 * Descriptores HID conformes a USB HID 1.11 para máxima compatibilidad con
 * Linux (Orange Pi), Android / Samsung DeX y BIOS/UEFI.
 */

#include "hid_composite.h"

// ── Descriptor HID: Teclado (boot protocol, 8 bytes) ─────────────────────
const uint8_t HIDComposite::_descKB[] = {
    HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_KEYBOARD),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),

        // Modificadores (8 bits)
        HID_USAGE_PAGE(HID_USAGE_PAGE_KEYBOARD),
        HID_USAGE_MIN(224),
        HID_USAGE_MAX(231),
        HID_LOGICAL_MIN(0),
        HID_LOGICAL_MAX(1),
        HID_REPORT_COUNT(8),
        HID_REPORT_SIZE(1),
        HID_INPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),

        // Byte reservado
        HID_REPORT_COUNT(1),
        HID_REPORT_SIZE(8),
        HID_INPUT(HID_CONSTANT),

        // LEDs de teclado (5 bits usados + 3 padding)
        HID_USAGE_PAGE(HID_USAGE_PAGE_LED),
        HID_USAGE_MIN(1),
        HID_USAGE_MAX(5),
        HID_REPORT_COUNT(5),
        HID_REPORT_SIZE(1),
        HID_OUTPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),
        HID_REPORT_COUNT(1),
        HID_REPORT_SIZE(3),
        HID_OUTPUT(HID_CONSTANT),

        // 6 keycodes (6 bytes)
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

// ── Descriptor HID: Mouse (3 botones, X/Y, rueda vertical y pan horizontal) ──
const uint8_t HIDComposite::_descMouse[] = {
    HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_MOUSE),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),

        HID_USAGE(HID_USAGE_DESKTOP_POINTER),
        HID_COLLECTION(HID_COLLECTION_PHYSICAL),

            // Botones (3 bits)
            HID_USAGE_PAGE(HID_USAGE_PAGE_BUTTON),
            HID_USAGE_MIN(1),
            HID_USAGE_MAX(3),
            HID_LOGICAL_MIN(0),
            HID_LOGICAL_MAX(1),
            HID_REPORT_COUNT(3),
            HID_REPORT_SIZE(1),
            HID_INPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE),

            // Padding de 5 bits
            HID_REPORT_COUNT(1),
            HID_REPORT_SIZE(5),
            HID_INPUT(HID_CONSTANT),

            // Ejes X, Y y rueda vertical (relativos, -127 a 127)
            HID_USAGE_PAGE(HID_USAGE_PAGE_DESKTOP),
            HID_USAGE(HID_USAGE_DESKTOP_X),
            HID_USAGE(HID_USAGE_DESKTOP_Y),
            HID_USAGE(HID_USAGE_DESKTOP_WHEEL),
            HID_LOGICAL_MIN(0x81),
            HID_LOGICAL_MAX(0x7F),
            HID_REPORT_COUNT(3),
            HID_REPORT_SIZE(8),
            HID_INPUT(HID_DATA | HID_VARIABLE | HID_RELATIVE),

            // Scroll horizontal AC Pan (relativo, -127 a 127)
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

    // Identidad del dispositivo USB (definida desde platformio.ini)
    TinyUSBDevice.setID(USB_VID, USB_PID);
    TinyUSBDevice.setManufacturerDescriptor(USB_MANUFACTURER);
    TinyUSBDevice.setProductDescriptor(USB_PRODUCT);

    // Interfaz 0: teclado
    _hidKB.setPollInterval(2);
    _hidKB.setReportDescriptor(_descKB, _descKBLen);
    _hidKB.setStringDescriptor("PS2-USB Keyboard");
    _hidKB.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
    _hidKB.begin();

    // Interfaz 1: mouse
    _hidMouse.setPollInterval(2);
    _hidMouse.setReportDescriptor(_descMouse, _descMouseLen);
    _hidMouse.setStringDescriptor("PS2-USB Mouse");
    _hidMouse.setBootProtocol(HID_ITF_PROTOCOL_MOUSE);
    _hidMouse.begin();

    // Forzar re-enumeración para asegurar que el host lea el nuevo VID/PID
    // y ambas interfaces HID incluso si ya había iniciado la enumeración antes de setup().
    TinyUSBDevice.detach();
    delay(20);
    TinyUSBDevice.attach();
}

// ── Envío de reportes ─────────────────────────────────────────────────────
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
