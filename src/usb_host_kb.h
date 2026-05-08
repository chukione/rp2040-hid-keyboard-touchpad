/**
 * usb_host_kb.h – Capa de abstracción para teclado USB conectado al RP2040
 *
 * El RP2040 actúa como USB HOST mediante el segundo puerto USB (PIO-USB).
 * Se utiliza la librería Adafruit TinyUSB en modo host + el stack de
 * arduino-pico que incluye soporte PIO-USB (pio_usb).
 *
 * El teclado conectado envía reportes HID estándar (boot protocol o report
 * protocol). Esta capa los recibe, los almacena, y los reenvía transparentemente
 * al descriptor HID del dispositivo compuesto hacia la SBC.
 *
 * NOTA: arduino-pico ≥ 3.x incluye Pico-PIO-USB integrado.
 *       El host USB se configura en los pines GP20/GP21 (D+/D-).
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include "config.h"

// ── Tamaño máximo de un reporte HID de teclado (boot protocol) ───────────
static constexpr uint8_t KB_REPORT_SIZE = 8;

// ── Estructura de reporte HID teclado (boot protocol) ────────────────────
struct KeyboardReport {
    uint8_t modifier;        ///< Máscara de modificadores (Ctrl, Shift, etc.)
    uint8_t reserved;
    uint8_t keycodes[6];     ///< Hasta 6 teclas simultáneas
};

// ── Clase gestora del teclado USB host ───────────────────────────────────
class USBHostKeyboard {
public:
    USBHostKeyboard() = default;

    /**
     * Inicializa el stack USB Host (PIO-USB).
     * Debe llamarse antes de begin() del stack TinyUSB device.
     */
    void begin();

    /**
     * Llama periódicamente desde loop().
     * Procesa eventos del host USB y actualiza el reporte actual.
     * @return true si hay un nuevo reporte disponible.
     */
    bool update();

    /** Accede al reporte HID actual (listo para reenviar). */
    const KeyboardReport& getReport() const { return _report; }

    /** true si hay un teclado físicamente conectado. */
    bool isConnected() const { return _connected; }

    // ── Callbacks TinyUSB (llamados por el stack; no usar directamente) ──
    static void onHIDReport(uint8_t devAddr, uint8_t instance,
                            uint8_t const* report, uint16_t len);
    static void onDevMounted(uint8_t devAddr);
    static void onDevUnmounted(uint8_t devAddr);

    // Puntero estático accesible por los callbacks globales de TinyUSB
    static USBHostKeyboard* _instance;

private:
    KeyboardReport _report     = {};
    bool           _connected  = false;
    bool           _newReport  = false;
};
