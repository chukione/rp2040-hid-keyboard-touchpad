/**
 * usb_host_kb.h – Capa de abstracción para teclado USB conectado al RP2040
 *
 * El RP2040 actúa como USB HOST mediante PIO-USB (Core 1).
 * Los callbacks de TinyUSB Host se ejecutan en Core 1 y depositan los reportes
 * HID (boot protocol de 8 bytes) en una cola circular protegida con
 * `critical_section_t` para que Core 0 los consuma sin condiciones de carrera,
 * sin lecturas rasgadas y sin perder pulsaciones ni liberaciones.
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <pico/critical_section.h>
#include "config.h"

// ── Tamaño de un reporte HID de teclado (boot protocol) ──────────────────
static constexpr uint8_t KB_REPORT_SIZE = 8;

// ── Estructura de reporte HID teclado (boot protocol) ────────────────────
struct KeyboardReport {
    uint8_t modifier;        ///< Máscara de modificadores (Ctrl, Shift, etc.)
    uint8_t reserved;
    uint8_t keycodes[6];     ///< Hasta 6 teclas simultáneas
};
static_assert(sizeof(KeyboardReport) == KB_REPORT_SIZE, "KeyboardReport debe ser de 8 bytes");

// ── Clase gestora del teclado USB host ───────────────────────────────────
class USBHostKeyboard {
public:
    USBHostKeyboard() = default;

    /**
     * Inicializa el spinlock/critical_section y registra la instancia singleton.
     * Llamar desde Core 0 (setup) antes de arrancar USBHost.begin() en Core 1.
     */
    void begin();

    /** true una vez que begin() completó la inicialización. */
    bool isInitialized() const { return _initialized; }

    /**
     * Extrae de forma segura (thread/core-safe) el siguiente reporte pendiente.
     * Llamar desde Core 0 (loop).
     * @param out Copia del reporte extraído.
     * @return true si había un reporte pendiente.
     */
    bool popReport(KeyboardReport& out);

    /** true si hay un teclado HID boot conectado actualmente. */
    bool isConnected() const { return _connected; }

    // ── Callbacks TinyUSB Host (invocados desde Core 1) ─────────────────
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
