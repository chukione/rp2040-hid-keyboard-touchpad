/**
 * ps2_touchpad.h – Driver PS/2 para touchpad reciclado (Relativo + Synaptics Absoluto/W-mode)
 *
 * Protocolo PS/2 implementado con bit-bang open-drain mediante interrupciones
 * en el GPIO de reloj.
 *
 * • Si el touchpad es Synaptics compatible con W-mode (capExtended = 1) y
 *   SYNAPTICS_ABSOLUTE_MODE = 1 en config.h, se activa el modo Absoluto + W-mode
 *   a 80 pps (paquetes de 6 bytes) para soportar:
 *     - Movimiento suave de cursor con 1 dedo
 *     - Scroll vertical (y horizontal opcional) con 2 dedos (W = 0)
 *     - Tap-to-click (1 dedo = clic izq, 2 dedos = clic der, opcional)
 * • En cualquier otro caso (touchpad genérico o error de negociación), cae
 *   automáticamente a modo PS/2 Relativo estándar de 3 bytes.
 */

#pragma once
#include <Arduino.h>
#include "config.h"

// ── Constantes PS/2 estándar ─────────────────────────────────────────────
static constexpr uint8_t PS2_CMD_SET_SCALING_1_1 = 0xE6;
static constexpr uint8_t PS2_CMD_SET_RESOLUTION  = 0xE8;
static constexpr uint8_t PS2_CMD_STATUS          = 0xE9;
static constexpr uint8_t PS2_CMD_SET_REMOTE      = 0xF0;
static constexpr uint8_t PS2_CMD_SET_SAMPLE_RATE = 0xF3;
static constexpr uint8_t PS2_CMD_ENABLE_STREAM   = 0xF4;
static constexpr uint8_t PS2_CMD_DISABLE_STREAM  = 0xF5;
static constexpr uint8_t PS2_CMD_SET_DEFAULTS    = 0xF6;
static constexpr uint8_t PS2_CMD_RESET           = 0xFF;
static constexpr uint8_t PS2_ACK                 = 0xFA;
static constexpr uint8_t PS2_RESEND              = 0xFE;
static constexpr uint8_t PS2_BAT_OK              = 0xAA;

// ── Constantes Synaptics (Interfacing Guide 510-000080-A) ────────────────
static constexpr uint8_t SYN_QUERY_IDENTIFY      = 0x00;
static constexpr uint8_t SYN_QUERY_MODES         = 0x01;
static constexpr uint8_t SYN_QUERY_CAPABILITIES  = 0x02;
static constexpr uint8_t SYN_QUERY_MODEL_ID      = 0x03;

static constexpr uint8_t SYN_MODE_ABSOLUTE       = 0x80;
static constexpr uint8_t SYN_MODE_HIGH_RATE      = 0x40;
static constexpr uint8_t SYN_MODE_DIS_GEST       = 0x04;
static constexpr uint8_t SYN_MODE_W_MODE         = 0x01;

// ── Estado del paquete ────────────────────────────────────────────────────
struct PS2Packet {
    int16_t dx      = 0;     ///< Desplazamiento X (en coordenadas HID)
    int16_t dy      = 0;     ///< Desplazamiento Y (en coordenadas HID)
    int8_t  wheel   = 0;     ///< Scroll vertical HID (+ arriba, - abajo)
    int8_t  pan     = 0;     ///< Scroll horizontal HID (+ derecha, - izquierda)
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

    /** Inicializa GPIOs, resetea el touchpad e intenta Synaptics Absoluto+W (o relativo). */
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

    /** true si opera en modo Synaptics Absoluto + W-mode. */
    bool isAbsoluteMode() const { return _absoluteMode; }

private:
    static constexpr uint8_t RX_BUF_SIZE = 64;
    static constexpr uint8_t RX_BUF_MASK = RX_BUF_SIZE - 1;

    uint8_t _clkPin;
    uint8_t _dataPin;
    bool    _initialized    = false;
    bool    _absoluteMode   = false;
    bool    _capExtended    = false;
    bool    _capMultiFinger = false;
    bool    _capPalmDetect  = false;
    bool    _capFourButtons = false;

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

    // Acumulador de bytes del paquete (3 bytes relativo / 6 bytes absoluto)
    uint8_t  _pktBuf[6]     = {};
    uint8_t  _pktIdx        = 0;
    uint32_t _lastPktByteMs = 0;

    // Estado de seguimiento y gestos (modo Synaptics Absoluto + W-mode)
    bool     _touching              = false;
    uint8_t  _activeFingers         = 0;
    uint8_t  _twoFingerExitCnt      = 0;
    uint8_t  _settleFrames          = 0;
    bool     _hasPrevPos            = false;
    uint16_t _prevX                 = 0;
    uint16_t _prevY                 = 0;
    int32_t  _cursorRemX            = 0;
    int32_t  _cursorRemY            = 0;
    int32_t  _scrollAccX            = 0;
    int32_t  _scrollAccY            = 0;
    int32_t  _scrollRemX            = 0;
    int32_t  _scrollRemY            = 0;
    uint8_t  _scrollAxis            = 0; // 0=ninguno, 1=vertical, 2=horizontal
    bool     _postScrollLocked      = false;
    uint32_t _postScrollLockUntilMs = 0;

    // Estado de tap-to-click
    uint32_t _tapStartMs            = 0;
    uint32_t _tapTravel             = 0;
    uint8_t  _tapMaxFingers         = 0;
    bool     _tapMoved              = false;
    bool     _tapHadPhysBtn         = false;
    uint8_t  _tapClickBtn           = 0; // bit0=izq, bit1=der
    uint32_t _tapReleaseAtMs        = 0;
    bool     _lastPhysLeft          = false;
    bool     _lastPhysRight         = false;
    bool     _lastPhysMiddle        = false;

    // ISR de flanco de bajada del reloj PS/2
    static void _clkISR();

    // ── Bajo nivel (open-drain) ─────────────────────────────────────────
    void    _driveLow(uint8_t pin);
    void    _releaseLine(uint8_t pin);
    void    _writeDataBit(bool bit);
    bool    _waitPin(uint8_t pin, bool level, uint32_t timeoutUs);
    bool    _sendByte(uint8_t data);
    bool    _sendCommandArg(uint8_t cmd, uint8_t arg);
    int16_t _readByte();          ///< Lee un byte del buffer circular; -1 si vacío
    int16_t _readByteTimeout(uint32_t timeoutMs);
    void    _drainBuffer();

    // ── Protocolo Synaptics ─────────────────────────────────────────────
    bool    _synapticsSlicedArg(uint8_t arg);
    bool    _synapticsQuery(uint8_t query, uint8_t out[3]);
    bool    _synapticsSetMode(uint8_t modeByte);
    bool    _initSynapticsAbsolute();
    void    _resetAbsoluteState();

    // ── Procesamiento de paquetes ───────────────────────────────────────
    bool    _updateRelative(PS2Packet& packet);
    bool    _updateAbsolute(PS2Packet& packet);
    void    _processAbsolutePacket(PS2Packet& packet);
};
