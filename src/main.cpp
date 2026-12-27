/**
 * main.cpp – Punto de entrada del firmware PS2-USB Bridge
 *
 * ┌──────────────────────────────────────────────────────────────┐
 * │               RP2040 — PS2-USB HID Bridge                    │
 * │                                                              │
 * │   [Touchpad PS/2]─GP16/GP17──▶ ps2_touchpad.cpp             │
 * │                                          │                   │
 * │   [Teclado USB]──GP14/GP15──▶ usb_host_kb.cpp               │
 * │   (USB Host PIO)                         │                   │
 * │                                          ▼                   │
 * │                              hid_composite.cpp               │
 * │                                          │                   │
 * │             [micro-USB]──▶ Hub USB ──▶ DeX / Orange Pi      │
 * └──────────────────────────────────────────────────────────────┘
 *
 * Arquitectura dual-core:
 * • Core 0: Touchpad PS/2 (ISR + parsing) y envío USB Device HID
 * • Core 1: USBHost.task() (PIO-USB para teclado externo)
 *
 * Requisitos:
 * • F_CPU múltiplo de 12 MHz (120 MHz en platformio.ini) para Pico-PIO-USB.
 */

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <pio_usb.h>
#include <hardware/clocks.h>

#include "config.h"
#include "ps2_touchpad.h"
#include "usb_host_kb.h"
#include "hid_composite.h"

// ── Instancias globales ───────────────────────────────────────────────────
PS2Touchpad       touchpad;
USBHostKeyboard   usbKb;
HIDComposite      composite;
Adafruit_USBH_Host USBHost;

// ── Estado de envío HID (solo Core 0) ────────────────────────────────────
static KeyboardReport lastSentKbReport = {};
static KeyboardReport pendingKbReport  = {};
static bool           kbNeedsFlush     = false;
static bool           lastKbConnected  = false;

static int32_t        accumDx          = 0;
static int32_t        accumDy          = 0;
static int32_t        accumWheel       = 0;
static int32_t        accumPan         = 0;
static uint8_t        pendingButtons   = 0;
static uint8_t        lastSentButtons  = 0;
static bool           hasPendingBtnEvt = false;

// ──────────────────────────────────────────────────────────────────────────
//  CORE 1 – USB Host task (PIO-USB)
// ──────────────────────────────────────────────────────────────────────────
void setup1() {
    // Esperar a que Core 0 inicialice el spinlock y la instancia de usbKb
    while (!usbKb.isInitialized()) {
        delay(1);
    }

    // Verificar requisito de reloj de Pico-PIO-USB (múltiplo exacto de 12 MHz)
    uint32_t cpuHz = clock_get_hz(clk_sys);
    if ((cpuHz % 12000000UL) != 0) {
        // Sin reloj válido no arrancamos PIO-USB para evitar colgar el bus
        while (true) {
            delay(100);
        }
    }

    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = USB_HOST_DP_PIN;

    USBHost.configure_pio_usb(1, &pio_cfg);
    USBHost.begin(1);
}

void loop1() {
    USBHost.task();
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Setup
// ──────────────────────────────────────────────────────────────────────────
void setup() {
    // 1. Inicializar cola sincronizada para Core 1 antes de arrancar USB Host
    usbKb.begin();

    // 2. Registrar interfaces HID ANTES de cualquier retardo/Serial y
    //    re-enumerar si el host ya había enumerado el dispositivo.
    composite.begin();

#ifdef DEBUG_SERIAL
    Serial.begin(115200);
    // Esperar hasta 4 s a que el Monitor Serial se conecte para no perder el log inicial
    uint32_t serialWaitStart = millis();
    while (!Serial && (millis() - serialWaitStart) < 4000) {
        delay(10);
    }
    delay(100);
    DBG_PRINTLN("=== PS2-USB Bridge iniciado ===");
#endif

    // 3. Inicializar touchpad PS/2
    if (!touchpad.begin()) {
        DBG_PRINTLN("WARN: Touchpad PS/2 no detectado. Solo se retransmitirá teclado.");
    }

    DBG_PRINTLN("Setup completo.");
}

// ──────────────────────────────────────────────────────────────────────────
//  CORE 0 – Loop principal
// ──────────────────────────────────────────────────────────────────────────
void loop() {
    // ── 1. Procesar teclado USB Host ─────────────────────────────────────
    bool kbConnected = usbKb.isConnected();
    if (kbConnected != lastKbConnected) {
        lastKbConnected = kbConnected;
        DBG_PRINTLN(kbConnected ? "USB Host: Teclado conectado"
                                : "USB Host: Teclado desconectado");
    }

    // Solo extraer el siguiente reporte de la cola cuando el anterior ya se envió
    if (!kbNeedsFlush) {
        KeyboardReport rep;
        if (usbKb.popReport(rep)) {
            if (memcmp(&rep, &lastSentKbReport, sizeof(KeyboardReport)) != 0) {
                pendingKbReport = rep;
                kbNeedsFlush = true;
            }
        }
    }

    if (kbNeedsFlush && composite.isMounted()) {
        if (composite.sendKeyboard(pendingKbReport)) {
            lastSentKbReport = pendingKbReport;
            kbNeedsFlush = false;
        }
    }

    // ── 2. Procesar touchpad PS/2 ────────────────────────────────────────
    if (!composite.isMounted()) {
        // Drenar paquetes mientras no estemos enumerados para mantener el
        // protocolo PS/2 sincronizado sin acumular saltos de cursor.
        PS2Packet ps2pkt;
        while (touchpad.update(ps2pkt)) {
            uint8_t buttons = 0;
            if (ps2pkt.left)   buttons |= 0x01;
            if (ps2pkt.right)  buttons |= 0x02;
            if (ps2pkt.middle) buttons |= 0x04;
            pendingButtons  = buttons;
            lastSentButtons = buttons;
        }
        accumDx          = 0;
        accumDy          = 0;
        accumWheel       = 0;
        accumPan         = 0;
        hasPendingBtnEvt = false;
        return;
    }

    // Si no hay un cambio de botón esperando a enviarse, leer paquetes PS/2
    // acumulando desplazamientos y scroll hasta que cambie el estado de botones.
    if (!hasPendingBtnEvt) {
        PS2Packet ps2pkt;
        while (touchpad.update(ps2pkt)) {
            accumDx    += ps2pkt.dx;
            accumDy    += ps2pkt.dy;
            accumWheel += ps2pkt.wheel;
            accumPan   += ps2pkt.pan;

            uint8_t buttons = 0;
            if (ps2pkt.left)   buttons |= 0x01;
            if (ps2pkt.right)  buttons |= 0x02;
            if (ps2pkt.middle) buttons |= 0x04;

            if (buttons != pendingButtons) {
                pendingButtons   = buttons;
                hasPendingBtnEvt = true;
                // Detener lectura para no fusionar un clic rápido con su liberación
                break;
            }
        }
    }

    // Enviar reporte de mouse si hay movimiento, scroll o cambio de botones
    bool btnChanged = (pendingButtons != lastSentButtons);
    bool hasMove    = (abs(accumDx) >= MOVE_THRESHOLD) || (abs(accumDy) >= MOVE_THRESHOLD);
    bool hasScroll  = (accumWheel != 0) || (accumPan != 0);

    if (btnChanged || hasMove || hasScroll) {
        int8_t sendDx    = (abs(accumDx) >= MOVE_THRESHOLD) ? (int8_t)constrain(accumDx, -127, 127) : 0;
        int8_t sendDy    = (abs(accumDy) >= MOVE_THRESHOLD) ? (int8_t)constrain(accumDy, -127, 127) : 0;
        int8_t sendWheel = (int8_t)constrain(accumWheel, -127, 127);
        int8_t sendPan   = (int8_t)constrain(accumPan, -127, 127);

        if (composite.sendMouse(sendDx, sendDy, pendingButtons, sendWheel, sendPan)) {
            accumDx          -= sendDx;
            accumDy          -= sendDy;
            accumWheel       -= sendWheel;
            accumPan         -= sendPan;
            lastSentButtons   = pendingButtons;
            hasPendingBtnEvt  = false;
        }
    }
}
