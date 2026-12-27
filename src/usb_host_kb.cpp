// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * usb_host_kb.cpp – USB Host HID keyboard implementation (Core 1 → Core 0)
 *
 * - Strictly filters by HID_ITF_PROTOCOL_KEYBOARD to ignore auxiliary
 *   interfaces (multimedia/consumer/vendor/mouse) on composite keyboards.
 * - Never calls Serial from Core 1 to avoid races with TinyUSB CDC on Core 0.
 * - Enqueues an empty report on disconnect to prevent stuck keys.
 */

#include "usb_host_kb.h"

// ── Static singleton instance ────────────────────────────────────────────
USBHostKeyboard* USBHostKeyboard::_instance = nullptr;

// ── TinyUSB Host callbacks (declared extern "C" in hid_host.h) ───────────
extern "C" {

void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance,
                      uint8_t const* desc_report, uint16_t desc_len) {
    (void)desc_report;
    (void)desc_len;

    // Accept only boot-protocol keyboard interfaces
    uint8_t const itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);
    if (itf_protocol != HID_ITF_PROTOCOL_KEYBOARD) {
        return;
    }

    if (USBHostKeyboard::_instance) {
        USBHostKeyboard::onHIDMounted(dev_addr, instance);
    }

    // TinyUSB enumerates boot interfaces in HID_PROTOCOL_BOOT by default;
    // start receiving interrupt-endpoint reports immediately.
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

// ── Internal helpers (Core 1) ────────────────────────────────────────────
void USBHostKeyboard::_enqueueReport(const KeyboardReport& rep) {
    critical_section_enter_blocking(&_cs);
    uint8_t next = (_qHead + 1) & QUEUE_MASK;
    if (next == _qTail) {
        // Queue full: drop oldest report so the latest key state is never lost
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

    // Push an empty report on unmount to release any held keys
    if (wasTrackedKb) {
        KeyboardReport empty = {};
        _instance->_enqueueReport(empty);
    }
}

void USBHostKeyboard::onHIDReport(uint8_t devAddr, uint8_t instance,
                                  uint8_t const* report, uint16_t len) {
    if (!_instance || !report) return;

    // Ensure the report comes from the tracked keyboard interface
    if (!_instance->_connected ||
        _instance->_kbDevAddr != devAddr ||
        _instance->_kbInstance != instance) {
        return;
    }

    // Boot protocol → strictly 8 bytes
    if (len == KB_REPORT_SIZE) {
        KeyboardReport rep;
        memcpy(&rep, report, KB_REPORT_SIZE);
        _instance->_enqueueReport(rep);
    }
}

// ── Public API (Core 0) ──────────────────────────────────────────────────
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
