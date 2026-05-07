/**
 * ps2_touchpad.h – Driver PS/2 para touchpad reciclado
 *
 * Protocolo PS/2 implementado con bit-bang mediante interrupciones
 * en el GPIO de reloj.  Compatible con la mayoría de touchpads de
 * portátil que exponen un conector PS/2 interno (Synaptics, ALPS, etc.)
 *
 * Flujo de datos PS/2:
 *   - El dispositivo (touchpad) envía paquetes de 3 bytes al host.
 *   - Cada byte: 1 bit de inicio, 8 bits de datos, 1 bit de paridad, 1 de parada.
 *   - El reloj lo genera el dispositivo; el host muestrea en el flanco descendente.
 *
 * Estructura del paquete de movimiento (modo stream estándar):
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
static constexpr uint8_t PS2_BAT_OK             = 0xAA;

// ── Estado del paquete ────────────────────────────────────────────────────
struct PS2Packet {
    int16_t dx      = 0;   ///< Desplazamiento X
    int16_t dy      = 0;   ///< Desplazamiento Y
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
     * Llama desde loop().  Si hay un paquete completo en el buffer de recepción,
     * lo parsea y actualiza `packet`.
     * @return true si se procesó un nuevo paquete.
     */
    bool update(PS2Packet& packet);

    /** Envía un comando al touchpad y espera ACK. */
    bool sendCommand(uint8_t cmd);

private:
    uint8_t _clkPin;
    uint8_t _dataPin;

    // Buffer de recepción (ISR y loop comparten, protegidos con volatile)
    static volatile uint8_t  _rxBuf[32];
    static volatile uint8_t  _rxHead;
    static volatile uint8_t  _rxTail;

    // Estado de recepción de bit actual (ISR)
    static volatile uint8_t  _recvBits;
    static volatile uint8_t  _recvByte;
    static volatile uint8_t  _recvParity;

    // Acumulador de bytes del paquete de 3 bytes
    uint8_t _pktBuf[3] = {};
    uint8_t _pktIdx    = 0;

    // ISR de flanco de bajada del reloj PS/2
    static void IRAM_ATTR _clkISR();

    // ── Bajo nivel ──────────────────────────────────────────────────────
    void     _setDataOutput();
    void     _setDataInput();
    void     _writeBit(bool bit);
    bool     _readBit();
    bool     _sendByte(uint8_t data);
    int16_t  _readByte();          ///< Lee un byte del buffer circular; -1 si vacío
    void     _drainBuffer();
};
