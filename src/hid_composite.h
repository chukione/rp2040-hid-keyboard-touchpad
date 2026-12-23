/**
 * hid_composite.h – Descriptor y envío del dispositivo USB Composite HID
 *
 * Expone ante el host (Samsung DeX / Orange Pi vía hub USB) dos interfaces HID:
 *   Interface 0 → Teclado (HID Keyboard, boot protocol)
 *   Interface 1 → Mouse   (HID Mouse, 3 botones + ejes XY relativos)
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include "config.h"
#include "usb_host_kb.h"

class HIDComposite {
public:
    HIDComposite() = default;

    /** Inicializa TinyUSB Device con el descriptor compuesto y re-enumera si ya estaba montado. */
    void begin();

    /**
     * Intenta enviar el reporte de teclado al host.
     * @param report Reporte HID boot-protocol de 8 bytes.
     * @return true si el reporte fue aceptado por el endpoint USB; false si estaba ocupado/no montado.
     */
    bool sendKeyboard(const KeyboardReport& report);

    /**
     * Intenta enviar el reporte de mouse al host.
     * @param dx, dy  Movimiento relativo [-127, 127].
     * @param buttons Máscara de botones (bit0=izq, bit1=der, bit2=med).
     * @return true si el reporte fue aceptado por el endpoint USB; false si estaba ocupado/no montado.
     */
    bool sendMouse(int8_t dx, int8_t dy, uint8_t buttons);

    /** true si el host USB ya enumeró el dispositivo. */
    bool isMounted() const;

private:
    Adafruit_USBD_HID _hidKB;
    Adafruit_USBD_HID _hidMouse;

    static const uint8_t  _descKB[];
    static const uint16_t _descKBLen;

    static const uint8_t  _descMouse[];
    static const uint16_t _descMouseLen;
};
