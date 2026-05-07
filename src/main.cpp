/**
 * main.cpp – Punto de entrada del firmware PS2-USB Bridge
 *
 * ┌──────────────────────────────────────────────────────────────┐
 * │               RP2040 — PS2-USB HID Bridge                    │
 * │                                                              │
 * │   [Touchpad PS/2]─GP14/GP15──▶ ps2_touchpad.cpp             │
 * │                                          │                   │
 * │   [Teclado USB]──GP20/GP21──▶ usb_host_kb.cpp               │
 * │   (USB Host PIO)                         │                   │
 * │                                          ▼                   │
 * │                              hid_composite.cpp               │
 * │                                          │                   │
 * │                          [micro-USB]──▶ SBC (Composite HID) │
 * └──────────────────────────────────────────────────────────────┘
 *
 * Notas de arquitectura:
 * ─────────────────────
 * • Core 0: loop principal (PS/2 update, USB device send)
 * • Core 1: tuh_task() del USB host (aislado en core1 para timing)
 *
 * El RP2040 tiene dos núcleos; separamos el polling del USB Host
 * en core1 para no interferir con el timing crítico del PS/2.
 *
 * IMPORTANTE:  arduino-pico con PIO-USB requiere que:
 *   1. USB_HOST_DP_PIN sea el pin D+ (GP20 por defecto).
 *   2. tusb_config.h declare CFG_TUH_RPI_PIO_USB 1.
 *   3. Se llame a rp2040.enableDoubleResetBootloader() si se quiere
 *      acceso a UF2 fácil (opcional).
 */

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <pio_usb.h>              // Pico-PIO-USB (incluido en arduino-pico)

#include "config.h"
#include "ps2_touchpad.h"
#include "usb_host_kb.h"
#include "hid_composite.h"

// ── Instancias globales ───────────────────────────────────────────────────
PS2Touchpad    touchpad;
USBHostKeyboard usbKb;
HIDComposite   composite;

// ── Variables de control ──────────────────────────────────────────────────
static KeyboardReport lastKbReport  = {};
static bool           kbNeedsFlush  = false;
static uint32_t       lastMouseSend = 0;

// ──────────────────────────────────────────────────────────────────────────
//  CORE 1 – USB Host task
//  El stack tuh_task() es bloqueante mientras espera eventos;
//  corre en core1 para no interferir con PS/2 en core0.
// ──────────────────────────────────────────────────────────────────────────
void setup1() {
    // Configurar PIO-USB en los pines definidos
    pio_usb_configuration_t pioCfg = PIO_USB_DEFAULT_CONFIG;
    pioCfg.pin_dp = USB_HOST_DP_PIN;  // D+ (D- = D+ + 1 automáticamente)

    // Inicializar TinyUSB Host con PIO-USB
    TinyUSBHost.configure_pio_usb(1, &pioCfg);
    TinyUSBHost.begin(1);             // bus 1 = PIO-USB

    usbKb.begin();
}

void loop1() {
    // Procesar eventos del USB host continuamente
    TinyUSBHost.task();
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Setup
// ──────────────────────────────────────────────────────────────────────────
void setup() {
#ifdef DEBUG_SERIAL
    Serial.begin(115200);
    // Esperar puerto serial (hasta 3 segundos)
    uint32_t t = millis();
    while (!Serial && millis() - t < 3000) {}
    DBG_PRINTLN("=== PS2-USB Bridge iniciado ===");
#endif

    // ── USB Device (Composite HID) ─────────────────────────────────────
    // IMPORTANTE: composite.begin() DEBE llamarse antes de que el stack
    // USB device se active.  arduino-pico lo activa al final de setup().
    composite.begin();

    // ── PS/2 Touchpad ──────────────────────────────────────────────────
    if (!touchpad.begin()) {
        DBG_PRINTLN("WARN: Touchpad PS/2 no detectado. Solo se retransmitirá teclado.");
    }

    DBG_PRINTLN("Setup completo. Esperando enumeración USB...");
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Loop principal
// ──────────────────────────────────────────────────────────────────────────
void loop() {
    // ── 1. Procesar teclado USB Host ─────────────────────────────────────
    if (usbKb.update()) {
        const KeyboardReport& rep = usbKb.getReport();

        // Solo enviar si el reporte cambió (evitar spam USB)
        if (memcmp(&rep, &lastKbReport, sizeof(KeyboardReport)) != 0) {
            memcpy(&lastKbReport, &rep, sizeof(KeyboardReport));
            kbNeedsFlush = true;
        }
    }

    if (kbNeedsFlush && composite.isMounted()) {
        composite.sendKeyboard(lastKbReport);
        kbNeedsFlush = false;
    }

    // ── 2. Procesar touchpad PS/2 ─────────────────────────────────────
    PS2Packet ps2pkt;
    if (touchpad.update(ps2pkt) && ps2pkt.ready) {
        // Aplicar umbral mínimo para filtrar ruido
        int8_t dx = 0, dy = 0;
        if (abs(ps2pkt.dx) >= MOVE_THRESHOLD) dx = (int8_t)constrain(ps2pkt.dx, -127, 127);
        if (abs(ps2pkt.dy) >= MOVE_THRESHOLD) dy = (int8_t)constrain(ps2pkt.dy, -127, 127);

        uint8_t buttons = 0;
        if (ps2pkt.left)   buttons |= 0x01;
        if (ps2pkt.right)  buttons |= 0x02;
        if (ps2pkt.middle) buttons |= 0x04;

        composite.sendMouse(dx, dy, buttons);
        lastMouseSend = millis();
    }

    // ── 3. Idle keepalive del mouse (cada 50 ms sin movimiento) ──────────
    // Algunos hosts esperan reportes periódicos para detectar desconexión.
    if (millis() - lastMouseSend > 50) {
        composite.sendMouseIdle();
        lastMouseSend = millis();
    }
}
