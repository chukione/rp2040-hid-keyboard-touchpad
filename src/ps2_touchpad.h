/**
 * ps2_touchpad.h – Driver PS/2 para touchpad reciclado
 *
 * Protocolo PS/2 implementado con bit-bang open-drain mediante interrupciones
 * en el GPIO de reloj. Compatible con touchpads de portátil que exponen un
 * bus PS/2 estándar (Synaptics, ALPS, etc.).
 *
 * Estructura del paquete de movimiento (modo stream estándar, 3 bytes):
 *   Byte 0: [Y ovf][X ovf][Y sgn][X sgn][1][MID][RGT][LFT]
 *   Byte 1: Δx  (desplazamiento X)
 *   Byte 2: Δy  (desplazamiento Y)
 */

#pragma once
#include <Arduino.h>
#include "config.h"

// ── Constantes PS/2 ──────────────────────────────────────────────────────
static constexpr uint8_t PS2_CMD_RESET          = 0xFF;
static constexpr uint8_t PS2_CMD_ENABLE_STREAM  = 0xF4;
static constexpr uint8_t PS2_CMD_SET_DEFAULTS   = 0xF6;
static constexpr uint8_t PS2_CMD_SET_REMOTE     = 0xF0;
static constexpr uint8_t PS2_CMD_STATUS         = 0xE9;
static constexpr uint8_t PS2_ACK                = 0xFA;
static constexpr uint8_t PS2_RESEND             = 0xFE;
static constexpr uint8_t PS2_BAT_OK             = 0xAA;

// ── Estado del paquete ────────────────────────────────────────────────────
struct PS2Packet {
    int16_t dx      = 0;     ///< Desplazamiento X (en coordenadas HID)
    int16_t dy      = 0;     ///< Desplazamiento Y (en coordenadas HID)
    bool    left    = false;
    bool    right   = false;
    bool    middle  = false;
    bool    ready   = false; ///< true cuando hay un paquete completo disponible
};

// ── Clase driver PS/2 ─────────────────────────────────────────────────────
class PS2Touchpad {
public:
    PS2Touchpad(uint8_t clkPin = PS2_CLK_PIN, uint8_t dataPin = PS2_DATA_PIN)
        : _clkPin(clkPin), _dataPin(dataPin) {}

    /** Inicializa GPIOs, resetea el touchpad y lo pone en modo stream. */
    bool begin();

    /**
     * Llama desde loop(). Procesa a lo sumo UN paquete completo por llamada
     * para no perder movimientos ni transiciones rápidas de botones.
     * @return true si se obtuvo un paquete completo en `packet`.
     */
    bool update(PS2Packet& packet);

    /** Envía un comando al touchpad y espera ACK (0xFA). */
    bool sendCommand(uint8_t cmd);

    /** true si el touchpad se inicializó correctamente. */
    bool isReady() const { return _initialized; }

private:
    static constexpr uint8_t RX_BUF_SIZE = 32;
    static constexpr uint8_t RX_BUF_MASK = RX_BUF_SIZE - 1;

    uint8_t _clkPin;
    uint8_t _dataPin;
    bool    _initialized = false;

    // Buffer circular de recepción (ISR escribe _rxHead, Core 0 lee _rxTail)
    static volatile uint8_t  _rxBuf[RX_BUF_SIZE];
    static volatile uint8_t  _rxHead;
    static volatile uint8_t  _rxTail;

    // Estado de recepción de bit actual (solo ISR, reiniciado con IRQ off)
    static volatile uint8_t  _recvBits;
    static volatile uint8_t  _recvByte;
    static volatile uint8_t  _recvParity;
    static volatile bool     _parityOk;
    static volatile uint32_t _lastBitUs;

    // Acumulador de bytes del paquete de 3 bytes
    uint8_t _pktBuf[3] = {};
    uint8_t _pktIdx    = 0;

    // ISR de flanco de bajada del reloj PS/2
    static void _clkISR();

    // ── Bajo nivel (open-drain) ─────────────────────────────────────────
    void    _driveLow(uint8_t pin);
    void    _releaseLine(uint8_t pin);
    void    _writeDataBit(bool bit);
    bool    _waitPin(uint8_t pin, bool level, uint32_t timeoutUs);
    bool    _sendByte(uint8_t data);
    int16_t _readByte();          ///< Lee un byte del buffer circular; -1 si vacío
    void    _drainBuffer();
};
