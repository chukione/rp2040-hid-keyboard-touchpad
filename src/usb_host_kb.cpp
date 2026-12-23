/**
 * usb_host_kb.cpp – Implementación USB Host para teclado HID (Core 1 → Core 0)
 *
 * - Filtra estrictamente por HID_ITF_PROTOCOL_KEYBOARD para ignorar interfaces
 *   auxiliares (multimedia/consumer/vendor/mouse) presentes en teclados
 *   compuestos o detrás de hubs USB.
 * - No llama a Serial desde Core 1 para evitar condiciones de carrera con
 *   TinyUSB Device CDC en Core 0.
 * - Al desconectar el teclado, encola un reporte vacío para evitar teclas pegadas.
 */

#include "usb_host_kb.h"

// ── Instancia estática ────────────────────────────────────────────────────
USBHostKeyboard* USBHostKeyboard::_instance = nullptr;

// ── Callbacks TinyUSB Host (declarados extern "C" en hid_host.h) ─────────
extern "C" {

void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      uint8_t const* desc_report, uint16_t desc_len) {
    (void)desc_report;
    (void)desc_len;

    // Aceptar únicamente interfaces de teclado boot protocol
    uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);
    if (itf_protocol != HID_ITF_PROTOCOL_KEYBOARD) {
        return;
    }

    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onHIDMounted(dev_addr, instance);
    }

    // TinyUSB ya enumera interfaces boot en HID_PROTOCOL_BOOT por defecto;
    // iniciamos directamente la recepción por endpoint de interrupción.
    tuh_hid_receive_report(dev_addr, instance);
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance) {
    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onHIDUnmounted(dev_addr, instance);
    }
}

void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance,
                                uint8_t const* report, uint16_t len) {
    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onHIDReport(dev_addr, instance, report, len);
    }
    tuh_hid_receive_report(dev_addr, instance);
}

} // extern "C"

// ── Helpers internos (Core 1) ─────────────────────────────────────────────
void USBHostKeyboard::_enqueueReport(const KeyboardReport& rep) {
    critical_section_enter_blocking(&_cs);
    uint8_t next = (_qHead + 1) & QUEUE_MASK;
    if (next == _qTail) {
        // Cola llena: descartar el reporte más antiguo para no perder el estado actual
        _qTail = (_qTail + 1) & QUEUE_MASK;
    }
    _queue[_qHead] = rep;
    _qHead = next;
    critical_section_exit(&_cs);
}

void USBHostKeyboard::onHIDMounted(uint8_t devAddr, uint8_t instance) {
    if (!_instance) return;

    critical_section_enter_blocking(&_instance->_cs);
    if (!_instance->_connected) {
        _instance->_kbDevAddr  = devAddr;
        _instance->_kbInstance = instance;
        _instance->_connected  = true;
    }
    critical_section_exit(&_instance->_cs);
}

void USBHostKeyboard::onHIDUnmounted(uint8_t devAddr, uint8_t instance) {
    if (!_instance) return;

    bool wasTrackedKb = false;
    critical_section_enter_blocking(&_instance->_cs);
    if (_instance->_connected &&
        _instance->_kbDevAddr == devAddr &&
        _instance->_kbInstance == instance) {
        _instance->_connected  = false;
        _instance->_kbDevAddr  = 0;
        _instance->_kbInstance = 0;
        wasTrackedKb = true;
    }
    critical_section_exit(&_instance->_cs);

    // Enviar reporte vacío al desmontar para liberar cualquier tecla pulsada
    if (wasTrackedKb) {
        KeyboardReport empty = {};
        _instance->_enqueueReport(empty);
    }
}

void USBHostKeyboard::onHIDReport(uint8_t devAddr, uint8_t instance,
                                  uint8_t const* report, uint16_t len) {
    if (!_instance || !report) return;

    // Verificar que el reporte proviene de la interfaz de teclado activa
    if (!_instance->_connected ||
        _instance->_kbDevAddr != devAddr ||
        _instance->_kbInstance != instance) {
        return;
    }

    // Boot protocol → exactamente 8 bytes
    if (len == KB_REPORT_SIZE) {
        KeyboardReport rep;
        memcpy(&rep, report, KB_REPORT_SIZE);
        _instance->_enqueueReport(rep);
    }
}

// ── API pública (Core 0) ──────────────────────────────────────────────────
void USBHostKeyboard::begin() {
    critical_section_init(&_cs);
    _qHead      = 0;
    _qTail      = 0;
    _connected  = false;
    _kbDevAddr  = 0;
    _kbInstance = 0;
    _instance   = this;
    __dmb();
    _initialized = true;
}

bool USBHostKeyboard::popReport(KeyboardReport& out) {
    bool hasData = false;
    critical_section_enter_blocking(&_cs);
    if (_qHead != _qTail) {
        out = _queue[_qTail];
        _qTail = (_qTail + 1) & QUEUE_MASK;
        hasData = true;
    }
    critical_section_exit(&_cs);
    return hasData;
}
