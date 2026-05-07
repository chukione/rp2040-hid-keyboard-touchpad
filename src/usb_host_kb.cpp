/**
 * usb_host_kb.cpp – Implementación USB Host para teclado HID
 *
 * Usa el stack TinyUSB en modo host con PIO-USB (Pico-PIO-USB).
 * Los callbacks de TinyUSB se registran globalmente y delegan
 * a la instancia singleton de USBHostKeyboard.
 */

#include "usb_host_kb.h"

// ── Instancia estática ────────────────────────────────────────────────────
USBHostKeyboard* USBHostKeyboard::_instance = nullptr;

// ── Callbacks TinyUSB Host (deben ser funciones globales con extern "C") ─

// Llamado cuando se monta un dispositivo HID
void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      uint8_t const* desc_report, uint16_t desc_len) {
    (void)desc_report; (void)desc_len;
    DBG_PRINT("USB Host: HID montado dev=");
    DBG_PRINTLN(dev_addr);

    // Solicitar reportes en modo boot protocol (más sencillo y universal)
    tuh_hid_set_protocol(dev_addr, instance, HID_PROTOCOL_BOOT);

    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onDevMounted(dev_addr);
    }

    // Arrancar recepción de reportes
    tuh_hid_receive_report(dev_addr, instance);
}

// Llamado cuando se desmonta un dispositivo HID
void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance) {
    (void)instance;
    DBG_PRINT("USB Host: HID desmontado dev=");
    DBG_PRINTLN(dev_addr);

    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onDevUnmounted(dev_addr);
    }
}

// Llamado cuando llega un reporte HID
void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                 uint8_t const* report, uint16_t len) {
    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onHIDReport(dev_addr, instance, report, len);
    }
    // Solicitar siguiente reporte
    tuh_hid_receive_report(dev_addr, instance);
}

// ── Implementación de callbacks estáticos ────────────────────────────────
void USBHostKeyboard::onDevMounted(uint8_t devAddr) {
    (void)devAddr;
    if (_instance) _instance->_connected = true;
}

void USBHostKeyboard::onDevUnmounted(uint8_t devAddr) {
    (void)devAddr;
    if (_instance) {
        _instance->_connected = false;
        _instance->_report    = {};
    }
}

void USBHostKeyboard::onHIDReport(uint8_t devAddr, uint8_t instance,
                                   uint8_t const* report, uint16_t len) {
    (void)devAddr; (void)instance;
    if (!_instance) return;

    // Boot protocol → reporte de 8 bytes fijos
    if (len >= KB_REPORT_SIZE) {
        memcpy(&_instance->_report, report, KB_REPORT_SIZE);
        _instance->_newReport = true;
    }
}

// ── API pública ───────────────────────────────────────────────────────────
void USBHostKeyboard::begin() {
    _instance = this;
    // La inicialización del host USB (tusb_init) se llama en main.cpp
    // después de configurar pio_usb con los pines correctos.
    DBG_PRINTLN("USB Host KB: listo");
}

bool USBHostKeyboard::update() {
    // El stack TinyUSB host se procesa mediante tuh_task() en loop()
    if (_newReport) {
        _newReport = false;
        return true;
    }
    return false;
}
