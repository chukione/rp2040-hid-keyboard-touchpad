// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * ps2_touchpad.h – PS/2 driver for salvaged laptop touchpads (Relative + Synaptics Absolute/W-mode)
 *
 * Open-drain bit-bang PS/2 implementation using a falling-edge GPIO interrupt
 * on the clock line.
 *
 * • When a W-mode-capable Synaptics touchpad (capExtended = 1) is detected and
 *   SYNAPTICS_ABSOLUTE_MODE = 1 in config.h, enables 6-byte Absolute + W-mode
 *   at 80 pps to support:
 *     - Smooth single-finger cursor tracking
 *     - Two-finger vertical (and optional horizontal) scrolling (W = 0)
 *     - Tap-to-click (1-finger = left click, 2-finger = right click, optional)
 * • Otherwise (generic touchpad or negotiation failure), falls back cleanly
 *   to standard 3-byte PS/2 Relative stream mode.
 */

#pragma once
#include <Arduino.h>
#include "config.h"

// ── Standard PS/2 constants ──────────────────────────────────────────────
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

// ── Synaptics protocol constants (Interfacing Guide 510-000080-A) ────────
static constexpr uint8_t SYN_QUERY_IDENTIFY      = 0x00;
static constexpr uint8_t SYN_QUERY_MODES         = 0x01;
static constexpr uint8_t SYN_QUERY_CAPABILITIES  = 0x02;
static constexpr uint8_t SYN_QUERY_MODEL_ID      = 0x03;

static constexpr uint8_t SYN_MODE_ABSOLUTE       = 0x80;
static constexpr uint8_t SYN_MODE_HIGH_RATE      = 0x40;
static constexpr uint8_t SYN_MODE_DIS_GEST       = 0x04;
static constexpr uint8_t SYN_MODE_W_MODE         = 0x01;

// ── Decoded packet output ────────────────────────────────────────────────
struct PS2Packet {
    int16_t dx      = 0;     ///< Relative X displacement (HID coordinates)
    int16_t dy      = 0;     ///< Relative Y displacement (HID coordinates)
    int8_t  wheel   = 0;     ///< Vertical scroll wheel (+ up, - down)
    int8_t  pan     = 0;     ///< Horizontal AC Pan (+ right, - left)
    bool    left    = false;
    bool    right   = false;
    bool    middle  = false;
    bool    ready   = false; ///< true when a complete packet is ready
};

// ── PS/2 TouchPad driver class ───────────────────────────────────────────
class PS2Touchpad {
public:
    PS2Touchpad(uint8_t clkPin = PS2_CLK_PIN, uint8_t dataPin = PS2_DATA_PIN)
        : _clkPin(clkPin), _dataPin(dataPin) {}

    /** Initializes GPIOs, resets the touchpad, and enables Synaptics Absolute+W (or Relative fallback). */
    bool begin();

    /**
     * Call from loop(). Processes at most ONE complete packet per call so
     * fast motion and rapid button transitions are never merged or dropped.
     * @return true if a complete packet was written into `packet`.
     */
    bool update(PS2Packet& packet);

    /** Sends a PS/2 command byte and waits for ACK (0xFA). */
    bool sendCommand(uint8_t cmd);

    /** true if the touchpad initialized successfully. */
    bool isReady() const { return _initialized; }

    /** true if operating in Synaptics Absolute + W-mode. */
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

    // Receive ring buffer (ISR writes _rxHead, Core 0 reads _rxTail)
    static volatile uint8_t  _rxBuf[RX_BUF_SIZE];
    static volatile uint8_t  _rxHead;
    static volatile uint8_t  _rxTail;

    // Current frame receive state (ISR only, reset with IRQ disabled)
    static volatile uint8_t  _recvBits;
    static volatile uint8_t  _recvByte;
    static volatile uint8_t  _recvParity;
    static volatile bool     _parityOk;
    static volatile uint32_t _lastBitUs;

    // Packet assembly buffer (3 bytes Relative / 6 bytes Absolute)
    uint8_t  _pktBuf[6]     = {};
    uint8_t  _pktIdx        = 0;
    uint32_t _lastPktByteMs = 0;

    // Tracking and gesture state (Synaptics Absolute + W-mode)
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
    uint8_t  _scrollAxis            = 0; // 0=none, 1=vertical, 2=horizontal
    bool     _postScrollLocked      = false;
    uint32_t _postScrollLockUntilMs = 0;

    // Tap-to-click state
    uint32_t _tapStartMs            = 0;
    uint32_t _tapTravel             = 0;
    uint8_t  _tapMaxFingers         = 0;
    bool     _tapMoved              = false;
    bool     _tapHadPhysBtn         = false;
    uint8_t  _tapClickBtn           = 0; // bit0=left, bit1=right
    uint32_t _tapReleaseAtMs        = 0;
    bool     _lastPhysLeft          = false;
    bool     _lastPhysRight         = false;
    bool     _lastPhysMiddle        = false;

    // Falling-edge PS/2 clock ISR
    static void _clkISR();

    // ── Low-level open-drain primitives ─────────────────────────────────
    void    _driveLow(uint8_t pin);
    void    _releaseLine(uint8_t pin);
    void    _writeDataBit(bool bit);
    bool    _waitPin(uint8_t pin, bool level, uint32_t timeoutUs);
    bool    _sendByte(uint8_t data);
    bool    _sendCommandArg(uint8_t cmd, uint8_t arg);
    int16_t _readByte();          ///< Reads one byte from ring buffer; -1 if empty
    int16_t _readByteTimeout(uint32_t timeoutMs);
    void    _drainBuffer();

    // ── Synaptics protocol helpers ──────────────────────────────────────
    bool    _synapticsSlicedArg(uint8_t arg);
    bool    _synapticsQuery(uint8_t query, uint8_t out[3]);
    bool    _synapticsSetMode(uint8_t modeByte);
    bool    _initSynapticsAbsolute();
    void    _resetAbsoluteState();

    // ── Packet parsers ──────────────────────────────────────────────────
    bool    _updateRelative(PS2Packet& packet);
    bool    _updateAbsolute(PS2Packet& packet);
    void    _processAbsolutePacket(PS2Packet& packet);
};
