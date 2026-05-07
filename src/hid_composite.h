/**
 * hid_composite.h – Descriptor y envío del dispositivo USB Composite HID
 *
 * Expone ante la SBC un dispositivo con DOS interfaces HID:
 *   Interface 0 → Teclado (HID Keyboard, boot protocol)
 *   Interface 1 → Mouse   (HID Mouse, 3 botones + XY)
 *
 * Se usa Adafruit TinyUSB como capa de abstracción del stack USB Device.
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include "usb_host_kb.h"
#include "ps2_touchpad.h"

class HIDComposite {
public:
    HIDComposite() = default;

    /** Inicializa TinyUSB Device con el descriptor compuesto. */
    void begin();

    /**
     * Envía el reporte de teclado al host (SBC).
     * @param report Reporte HID boot-protocol de 8 bytes.
     */
    void sendKeyboard(const KeyboardReport& report);

    /**
     * Envía el reporte de mouse al host (SBC).
     * @param dx, dy  Movimiento relativo.
     * @param buttons Máscara de botones (bit0=izq, bit1=der, bit2=med).
     */
    void sendMouse(int8_t dx, int8_t dy, uint8_t buttons);

    /** Envía reporte de mouse vacío (sin movimiento ni botones). */
    void sendMouseIdle();

    /** true si el host USB (SBC) ya enumeró el dispositivo. */
    bool isMounted() const;

private:
    // Instancias TinyUSB para cada interfaz
    Adafruit_USBD_HID _hidKB;
    Adafruit_USBD_HID _hidMouse;

    // Descriptor de reporte HID para teclado (boot protocol)
    static const uint8_t _descKB[];
    static const uint16_t _descKBLen;

    // Descriptor de reporte HID para mouse
    static const uint8_t _descMouse[];
    static const uint16_t _descMouseLen;
};
