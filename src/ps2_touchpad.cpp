// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * ps2_touchpad.cpp – Open-drain bit-bang PS/2 driver + Synaptics Absolute/W-mode
 */

#include "ps2_touchpad.h"

// ── Statics (shared with ISR) ────────────────────────────────────────────
volatile uint8_t  PS2Touchpad::_rxBuf[PS2Touchpad::RX_BUF_SIZE] = {};
volatile uint8_t  PS2Touchpad::_rxHead     = 0;
volatile uint8_t  PS2Touchpad::_rxTail     = 0;
volatile uint8_t  PS2Touchpad::_recvBits   = 0;
volatile uint8_t  PS2Touchpad::_recvByte   = 0;
volatile uint8_t  PS2Touchpad::_recvParity = 0;
volatile bool     PS2Touchpad::_parityOk   = false;
volatile uint32_t PS2Touchpad::_lastBitUs  = 0;

static PS2Touchpad* _instance = nullptr;

// Max inter-bit gap within a single PS/2 byte (typical clock: 60–160 µs/bit)
static constexpr uint32_t PS2_BIT_TIMEOUT_US      = 2000;

// Synaptics Absolute + W-mode gesture engine thresholds
static constexpr uint8_t  SYN_Z_TOUCH_HIGH        = 32;   ///< Min Z pressure to engage touch
static constexpr uint8_t  SYN_Z_TOUCH_LOW         = 24;   ///< Z below which touch releases (hysteresis)
static constexpr int32_t  SYN_MAX_STEP_DELTA      = 800;  ///< Reject physically impossible 12.5 ms jumps
static constexpr int32_t  SYN_SCROLL_AXIS_THRESH  = 60;   ///< Min travel to lock vertical vs horizontal scroll
static constexpr uint32_t SYN_POST_SCROLL_LOCK_MS = 120;  ///< Brief cursor lockout after exiting 2-finger scroll
static constexpr uint32_t SYN_TAP_MAX_MS          = 200;  ///< Max duration for a valid tap
static constexpr uint32_t SYN_TAP_MAX_MOVE        = 150;  ///< Max accumulated travel for a valid tap
static constexpr uint32_t SYN_TAP_CLICK_HOLD_MS   = 30;   ///< Hold time of virtual tap click

// ── ISR ──────────────────────────────────────────────────────────────────
void PS2Touchpad::_clkISR() {
    if (!_instance) return;

    uint32_t now = micros();
    if (_recvBits > 0 && (now - _lastBitUs) > PS2_BIT_TIMEOUT_US) {
        // Long pause or prior noise: reset byte framing
        _recvBits   = 0;
        _recvByte   = 0;
        _recvParity = 0;
        _parityOk   = false;
    }
    _lastBitUs = now;

    bool bit = digitalRead(_instance->_dataPin);
    uint8_t bits = _recvBits;

    if (bits == 0) {
        // Start bit: must be 0
        if (!bit) {
            _recvBits   = 1;
            _recvByte   = 0;
            _recvParity = 1; // Odd parity accumulator starts at 1
            _parityOk   = false;
        }
    } else if (bits >= 1 && bits <= 8) {
        // Data bits (LSB first)
        if (bit) {
            _recvByte   |= (uint8_t)(1u << (bits - 1));
            _recvParity ^= 1;
        }
        _recvBits = bits + 1;
    } else if (bits == 9) {
        // Odd parity bit
        _parityOk = (bit == (_recvParity != 0));
        _recvBits = 10;
    } else if (bits == 10) {
        // Stop bit: must be 1 with valid parity
        if (bit && _parityOk) {
            uint8_t next = (_rxHead + 1) & RX_BUF_MASK;
            if (next != _rxTail) {
                _rxBuf[_rxHead] = _recvByte;
                _rxHead = next;
            }
        }
        _recvBits   = 0;
        _recvByte   = 0;
        _recvParity = 0;
        _parityOk   = false;
    }
}

// ── Low-level open-drain primitives ──────────────────────────────────────
void PS2Touchpad::_driveLow(uint8_t pin) {
    // Write LOW before switching to OUTPUT to avoid a push-pull HIGH glitch
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
}

void PS2Touchpad::_releaseLine(uint8_t pin) {
    pinMode(pin, INPUT_PULLUP);
}

void PS2Touchpad::_writeDataBit(bool bit) {
    if (bit) {
        _releaseLine(_dataPin);
    } else {
        _driveLow(_dataPin);
    }
}

bool PS2Touchpad::_waitPin(uint8_t pin, bool level, uint32_t timeoutUs) {
    uint32_t start = micros();
    while ((bool)digitalRead(pin) != level) {
        if ((micros() - start) > timeoutUs) {
            return false;
        }
    }
    return true;
}

/**
 * Host-to-device PS/2 byte transmission (open-drain).
 *
 * Avoids disabling all core interrupts (`noInterrupts`) so TinyUSB Device
 * stays responsive on Core 0; detaches only the `_clkPin` ISR and always
 * restores it on exit (success or error).
 */
bool PS2Touchpad::_sendByte(uint8_t data) {
    detachInterrupt(digitalPinToInterrupt(_clkPin));

    bool ok = false;
    uint8_t failStep = 0;

    do {
        // 1. Inhibit bus: pull CLK LOW for >= 100 µs
        _driveLow(_clkPin);
        delayMicroseconds(120);

        // 2. Request-to-Send: pull DATA LOW (start bit)
        _driveLow(_dataPin);
        delayMicroseconds(10);

        // 3. Release CLK and wait for it to actually rise HIGH (RC rise time of pull-up)
        //    before waiting for the device to pull CLK LOW; otherwise at 120 MHz the
        //    residual LOW from step 1 is misread as the first clock edge.
        _releaseLine(_clkPin);
        if (!_waitPin(_clkPin, true, 2000)) { failStep = 3; break; }

        // 4. Wait for the device to pull CLK LOW (PS/2 spec: up to 15 ms)
        if (!_waitPin(_clkPin, false, 20000)) { failStep = 4; break; }

        // 5. Clock out 8 data bits (LSB first) while CLK is LOW
        uint8_t parity = 1;
        bool dataOk = true;
        for (int i = 0; i < 8; i++) {
            bool b = ((data >> i) & 1) != 0;
            _writeDataBit(b);
            if (b) parity ^= 1;

            // Rising edge (device samples bit) followed by falling edge
            if (!_waitPin(_clkPin, true,  2000)) { dataOk = false; failStep = 51; break; }
            if (!_waitPin(_clkPin, false, 2000)) { dataOk = false; failStep = 52; break; }
        }
        if (!dataOk) break;

        // 6. Odd parity bit
        _writeDataBit(parity != 0);
        if (!_waitPin(_clkPin, true,  2000)) { failStep = 61; break; }
        if (!_waitPin(_clkPin, false, 2000)) { failStep = 62; break; }

        // 7. Stop bit: release DATA (pull-up brings it HIGH)
        _releaseLine(_dataPin);
        if (!_waitPin(_clkPin, true, 2000)) { failStep = 7; break; }

        // 8. Wait for device line-control ACK: DATA LOW, CLK pulse LOW, then both HIGH
        if (!_waitPin(_dataPin, false, 2000)) { failStep = 81; break; }
        if (!_waitPin(_clkPin,  false, 2000)) { failStep = 82; break; }
        if (!_waitPin(_clkPin,  true,  2000)) { failStep = 83; break; }
        if (!_waitPin(_dataPin, true,  2000)) { failStep = 84; break; }

        ok = true;
    } while (false);

    // 9. Guaranteed cleanup on success or error: release bus and restore ISR
    _releaseLine(_dataPin);
    _releaseLine(_clkPin);
    _recvBits   = 0;
    _recvByte   = 0;
    _recvParity = 0;
    _parityOk   = false;
    _lastBitUs  = 0;
    attachInterrupt(digitalPinToInterrupt(_clkPin), _clkISR, FALLING);

#ifdef DEBUG_SERIAL
    if (!ok) {
        Serial.print("PS2: _sendByte(0x");
        Serial.print(data, HEX);
        Serial.print(") timeout at step ");
        Serial.println(failStep);
    }
#else
    (void)failStep;
#endif

    return ok;
}

int16_t PS2Touchpad::_readByte() {
    uint8_t tail = _rxTail;
    if (_rxHead == tail) return -1;
    uint8_t b = _rxBuf[tail];
    _rxTail = (tail + 1) & RX_BUF_MASK;
    return b;
}

int16_t PS2Touchpad::_readByteTimeout(uint32_t timeoutMs) {
    uint32_t t = millis();
    while ((millis() - t) < timeoutMs) {
        int16_t b = _readByte();
        if (b >= 0) return b;
    }
    return -1;
}

void PS2Touchpad::_drainBuffer() {
    noInterrupts();
    _rxHead     = 0;
    _rxTail     = 0;
    _recvBits   = 0;
    _recvByte   = 0;
    _recvParity = 0;
    _parityOk   = false;
    _lastBitUs  = 0;
    interrupts();
    _pktIdx = 0;
}

// ── PS/2 commands & Synaptics special sequences ──────────────────────────
bool PS2Touchpad::sendCommand(uint8_t cmd) {
    for (int attempt = 0; attempt < 2; attempt++) {
        if (!_sendByte(cmd)) return false;

        // Wait for ACK (0xFA) or RESEND (0xFE)
        uint32_t t = millis();
        bool resend = false;
        while ((millis() - t) < 200) {
            int16_t b = _readByte();
            if (b < 0) continue;
            if (b == PS2_ACK) return true;
            if (b == PS2_RESEND) {
                resend = true;
                break;
            }
#ifdef DEBUG_SERIAL
            Serial.print("PS2: cmd 0x");
            Serial.print(cmd, HEX);
            Serial.print(" -> unexpected rx 0x");
            Serial.println(b, HEX);
#endif
            return false;
        }
        if (!resend) {
#ifdef DEBUG_SERIAL
            Serial.print("PS2: cmd 0x");
            Serial.print(cmd, HEX);
            Serial.println(" -> no response (timeout waiting for ACK)");
#endif
            break;
        }
    }
    return false;
}

bool PS2Touchpad::_sendCommandArg(uint8_t cmd, uint8_t arg) {
    // Synaptics spec §3.2.3: if an argument triggers RESEND, retransmit the full command
    for (int attempt = 0; attempt < 2; attempt++) {
        if (sendCommand(cmd) && sendCommand(arg)) {
            return true;
        }
        delay(5);
    }
    return false;
}

bool PS2Touchpad::_synapticsSlicedArg(uint8_t arg) {
    // Synaptics spec §3.5: 4x Set Resolution (0xE8) encoding 2 bits each (MSB first)
    for (int i = 0; i < 4; i++) {
        uint8_t bits = (uint8_t)((arg >> (6 - 2 * i)) & 0x03);
        if (!_sendCommandArg(PS2_CMD_SET_RESOLUTION, bits)) {
            return false;
        }
    }
    return true;
}

bool PS2Touchpad::_synapticsQuery(uint8_t query, uint8_t out[3]) {
    if (!_synapticsSlicedArg(query)) return false;
    if (!sendCommand(PS2_CMD_STATUS)) return false;
    for (int i = 0; i < 3; i++) {
        int16_t b = _readByteTimeout(200);
        if (b < 0) return false;
        out[i] = (uint8_t)b;
    }
    return true;
}

bool PS2Touchpad::_synapticsSetMode(uint8_t modeByte) {
    // Synaptics spec §3.5.2: 4x Set Resolution + Set Sample Rate 20 (0xF3 0x14)
    if (!_synapticsSlicedArg(modeByte)) return false;
    return _sendCommandArg(PS2_CMD_SET_SAMPLE_RATE, 0x14);
}

void PS2Touchpad::_resetAbsoluteState() {
    _touching              = false;
    _activeFingers         = 0;
    _twoFingerExitCnt      = 0;
    _settleFrames          = 0;
    _hasPrevPos            = false;
    _prevX                 = 0;
    _prevY                 = 0;
    _cursorRemX            = 0;
    _cursorRemY            = 0;
    _scrollAccX            = 0;
    _scrollAccY            = 0;
    _scrollRemX            = 0;
    _scrollRemY            = 0;
    _scrollAxis            = 0;
    _postScrollLocked      = false;
    _postScrollLockUntilMs = 0;
    _tapStartMs            = 0;
    _tapTravel             = 0;
    _tapMaxFingers         = 0;
    _tapMoved              = false;
    _tapHadPhysBtn         = false;
    _tapClickBtn           = 0;
    _tapReleaseAtMs        = 0;
    _lastPhysLeft          = false;
    _lastPhysRight         = false;
    _lastPhysMiddle        = false;
    _pktIdx                = 0;
    _lastPktByteMs         = 0;
}

bool PS2Touchpad::_initSynapticsAbsolute() {
    // Leading inert command recommended by Synaptics spec §3.5
    if (!sendCommand(PS2_CMD_DISABLE_STREAM)) return false;

    // 1. Query $00: Identify TouchPad
    uint8_t id[3] = {};
    if (!_synapticsQuery(SYN_QUERY_IDENTIFY, id)) return false;
    if (id[1] != 0x47) return false; // Not a Synaptics touchpad

    uint8_t fwMajor = id[2] & 0x0F;

#ifdef DEBUG_SERIAL
    uint8_t fwMinor = id[0];
    Serial.print("PS2: Synaptics detected fw ");
    Serial.print(fwMajor);
    Serial.print(".");
    Serial.println(fwMinor);
#endif

    if (fwMajor < 4) return false;

    // 2. Query $02: Read Capabilities
    uint8_t cap[3] = {};
    if (!_synapticsQuery(SYN_QUERY_CAPABILITIES, cap)) return false;
    if (cap[1] != 0x47 || !(cap[0] & 0x80)) {
        DBG_PRINTLN("PS2: Synaptics pad lacks capExtended/W-mode");
        return false;
    }

    _capExtended    = true;
    _capFourButtons = (cap[2] & 0x08) != 0;
    _capMultiFinger = (cap[2] & 0x02) != 0;
    _capPalmDetect  = (cap[2] & 0x01) != 0;

    // 3. Query $03: Read Model ID (check infoNewAbs)
    uint8_t model[3] = {};
    bool newAbs = true;
    if (_synapticsQuery(SYN_QUERY_MODEL_ID, model) && !(model[1] & 0x01)) {
        newAbs = (model[2] & 0x80) != 0;
    }

#ifdef DEBUG_SERIAL
    Serial.print("PS2: caps=0x");
    Serial.print(cap[0], HEX);
    if (cap[2] < 0x10) Serial.print("0");
    Serial.print(cap[2], HEX);
    Serial.print(" multiFinger=");
    Serial.print(_capMultiFinger ? 1 : 0);
    Serial.print(" palm=");
    Serial.print(_capPalmDetect ? 1 : 0);
    Serial.print(" newAbs=");
    Serial.println(newAbs ? 1 : 0);
    if (!_capMultiFinger && _capPalmDetect) {
        Serial.println("PS2: note -> capMultiFinger=0, using wide-W fallback for 2-finger scroll");
    }
#endif

    if (!newAbs) return false;

    // 4. Enable Absolute mode + 80 pps + W-mode (0xC1)
    //    IMPORTANT: Do NOT send Set Defaults (0xF6) afterward — it clears the Absolute bit.
    uint8_t modeByte = SYN_MODE_ABSOLUTE | SYN_MODE_HIGH_RATE | SYN_MODE_W_MODE;
    if (!_synapticsSetMode(modeByte)) {
        DBG_PRINTLN("PS2: Synaptics SetMode(0xC1) FAILED");
        return false;
    }
    delay(20);

    // 5. Enable 6-byte Absolute packet streaming
    if (!sendCommand(PS2_CMD_ENABLE_STREAM)) {
        DBG_PRINTLN("PS2: Enable Stream (Absolute) FAILED");
        return false;
    }

    return true;
}

// ── Public API ───────────────────────────────────────────────────────────
bool PS2Touchpad::begin() {
    _instance       = this;
    _initialized    = false;
    _absoluteMode   = false;
    _capExtended    = false;
    _capMultiFinger = false;
    _capPalmDetect  = false;
    _capFourButtons = false;
    _resetAbsoluteState();

    // Put bus lines in idle state (open-drain with pull-up)
    _releaseLine(_clkPin);
    _releaseLine(_dataPin);
    delay(800); // Synaptics spec §3.3: power-on self-test & calibration takes 300–1000 ms (typ. 750 ms)

#ifdef DEBUG_SERIAL
    Serial.print("PS2: idle -> CLK(GP");
    Serial.print(_clkPin);
    Serial.print(")=");
    Serial.print(digitalRead(_clkPin));
    Serial.print(" DATA(GP");
    Serial.print(_dataPin);
    Serial.print(")=");
    Serial.println(digitalRead(_dataPin));
#endif

    // Attach falling-edge ISR on clock line
    attachInterrupt(digitalPinToInterrupt(_clkPin), _clkISR, FALLING);

    // Software reset (up to 2 attempts in case power-on self-test was still finishing)
    _drainBuffer();
    bool resetOk = sendCommand(PS2_CMD_RESET);
    if (!resetOk) {
        delay(100);
        _drainBuffer();
        resetOk = sendCommand(PS2_CMD_RESET);
    }
    if (!resetOk) {
        DBG_PRINTLN("PS2: Reset FAILED");
        return false;
    }

    // Wait for BAT OK (0xAA) and Device ID (0x00 = standard PS/2 mouse/touchpad)
    uint32_t t = millis();
    bool gotBat = false;
    bool gotId  = false;
    while ((millis() - t) < 2000) {
        int16_t b = _readByte();
        if (b < 0) continue;
        if (!gotBat) {
            if (b == PS2_BAT_OK) gotBat = true;
        } else {
            if (b == 0x00) {
                gotId = true;
                break;
            }
        }
    }

    if (!gotBat || !gotId) {
        DBG_PRINTLN("PS2: No BAT OK / Device ID");
        return false;
    }

#if SYNAPTICS_ABSOLUTE_MODE
    if (_initSynapticsAbsolute()) {
        _drainBuffer();
        _resetAbsoluteState();
        _absoluteMode = true;
        _initialized  = true;
        DBG_PRINTLN("PS2: Synaptics Absolute + W-mode OK (2-finger scroll active)");
        return true;
    }
    DBG_PRINTLN("PS2: Falling back to standard PS/2 Relative mode");
    _drainBuffer();
#endif

    // Fallback: restore defaults and enable standard 3-byte Relative stream mode
    if (!sendCommand(PS2_CMD_SET_DEFAULTS)) {
        DBG_PRINTLN("PS2: Set Defaults FAILED");
        return false;
    }
    delay(10);
    if (!sendCommand(PS2_CMD_ENABLE_STREAM)) {
        DBG_PRINTLN("PS2: Enable Stream FAILED");
        return false;
    }

    _drainBuffer();
    _initialized = true;
    DBG_PRINTLN("PS2: TouchPad OK (Relative stream mode)");
    return true;
}

bool PS2Touchpad::update(PS2Packet& packet) {
    packet.ready = false;
    packet.dx    = 0;
    packet.dy    = 0;
    packet.wheel = 0;
    packet.pan   = 0;

    if (!_initialized) return false;
    return _absoluteMode ? _updateAbsolute(packet) : _updateRelative(packet);
}

// ── Standard Relative mode (3 bytes) ─────────────────────────────────────
bool PS2Touchpad::_updateRelative(PS2Packet& packet) {
    while (true) {
        int16_t b = _readByte();
        if (b < 0) return false;

        // Byte 0 of a standard PS/2 packet always has bit 3 set
        if (_pktIdx == 0 && !(b & 0x08)) {
            continue;
        }

        _pktBuf[_pktIdx++] = (uint8_t)b;

        if (_pktIdx == 3) {
            uint8_t status = _pktBuf[0];
            int16_t dx     = _pktBuf[1];
            int16_t dy     = _pktBuf[2];

            // Sign-extend 9-bit two's-complement deltas and clamp on overflow
            if (status & 0x40) {
                dx = (status & 0x10) ? -255 : 255;
            } else if (status & 0x10) {
                dx -= 256;
            }

            if (status & 0x80) {
                dy = (status & 0x20) ? -255 : 255;
            } else if (status & 0x20) {
                dy -= 256;
            }

            // In PS/2 +Y is up; in USB HID Mouse +Y is down
            dy = -dy;

            packet.left   = (status & 0x01) != 0;
            packet.right  = (status & 0x02) != 0;
            packet.middle = (status & 0x04) != 0;
            packet.dx     = dx * MOUSE_SCALE;
            packet.dy     = dy * MOUSE_SCALE;
            packet.wheel  = 0;
            packet.pan    = 0;
            packet.ready  = true;

            _pktIdx = 0;
            return true;
        }
    }
}

// ── Synaptics Absolute + W-mode (6 bytes) ────────────────────────────────
bool PS2Touchpad::_updateAbsolute(PS2Packet& packet) {
    uint32_t now = millis();

    // Guarantee virtual tap click release even if PS/2 packet stream stops
    if (_tapClickBtn != 0 && (int32_t)(now - _tapReleaseAtMs) >= 0) {
        _tapClickBtn  = 0;
        packet.left   = _lastPhysLeft;
        packet.right  = _lastPhysRight;
        packet.middle = _lastPhysMiddle;
        packet.dx     = 0;
        packet.dy     = 0;
        packet.wheel  = 0;
        packet.pan    = 0;
        packet.ready  = true;
        return true;
    }

    while (true) {
        int16_t b = _readByte();
        if (b < 0) return false;

        now = millis();
        // Spec §3.6: bytes within the same packet arrive <= 20 ms apart
        if (_pktIdx > 0 && (now - _lastPktByteMs) > 50) {
            _pktIdx = 0;
        }
        _lastPktByteMs = now;

        // Strict framing sync per Figure 3-19 (Wmode = 1):
        //   Byte 0: bit7=1, bit6=0, bit3=0 -> (b & 0xC8) == 0x80
        //   Byte 3: bit7=1, bit6=1, bit3=0 -> (b & 0xC8) == 0xC0
        if (_pktIdx == 0) {
            if ((b & 0xC8) != 0x80) continue;
        } else if (_pktIdx == 3) {
            if ((b & 0xC8) != 0xC0) {
                if ((b & 0xC8) == 0x80) {
                    _pktBuf[0] = (uint8_t)b;
                    _pktIdx    = 1;
                } else {
                    _pktIdx = 0;
                }
                continue;
            }
        }

        _pktBuf[_pktIdx++] = (uint8_t)b;

        if (_pktIdx == 6) {
            _pktIdx = 0;
            _processAbsolutePacket(packet);
            if (packet.ready) return true;
        }
    }
}

void PS2Touchpad::_processAbsolutePacket(PS2Packet& packet) {
    const uint8_t* p = _pktBuf;

    // Exact bit layout per Figure 3-19 (Synaptics 510-000080-A, p. 42)
    uint8_t  w = (uint8_t)(((p[0] & 0x30) >> 2) | ((p[0] & 0x04) >> 1) | ((p[3] & 0x04) >> 2));
    uint16_t x = (uint16_t)(((uint16_t)(p[3] & 0x10) << 8) | ((uint16_t)(p[1] & 0x0F) << 8) | p[4]);
    uint16_t y = (uint16_t)(((uint16_t)(p[3] & 0x20) << 7) | ((uint16_t)(p[1] & 0xF0) << 4) | p[5]);
    uint8_t  z = p[2];

    // W == 3 is reserved / pass-through guest packet: ignore without altering state
    if (w == 3) {
        packet.ready = false;
        return;
    }

    bool physLeft   = (p[0] & 0x01) != 0;
    bool physRight  = (p[0] & 0x02) != 0;
    bool physMiddle = false;

    _lastPhysLeft   = physLeft;
    _lastPhysRight  = physRight;
    _lastPhysMiddle = physMiddle;

    uint32_t now = millis();

    // 1. Touch detection with Z hysteresis
    if (!_touching) {
        if (z >= SYN_Z_TOUCH_HIGH) _touching = true;
    } else {
        if (z < SYN_Z_TOUCH_LOW) _touching = false;
    }

    // 2. Finger count for this frame
    uint8_t rawFingers = 0;
    if (_touching) {
        if (_capMultiFinger) {
            if (w == 0)      rawFingers = 2;
            else if (w == 1) rawFingers = 3;
            else if (w >= 4) rawFingers = 1;
            else             rawFingers = (_activeFingers > 0) ? _activeFingers : 1;
        } else if (_capPalmDetect) {
            // Fallback for pads without capMultiFinger: two fingers report high W width
            rawFingers = (w >= SYN_WIDE_W_SCROLL_MIN) ? 2 : 1;
        } else {
            rawFingers = 1;
        }
    }

    // 3. Debounce 2 -> 1 finger transitions to prevent flicker when fingers touch
    uint8_t fingers = rawFingers;
    if (_activeFingers == 2 && rawFingers == 1) {
        if (++_twoFingerExitCnt < 4) {
            fingers = 2;
        }
    } else {
        _twoFingerExitCnt = 0;
    }

    if (physLeft || physRight) {
        _tapHadPhysBtn = true;
    }

    // 4. Finger-count state transitions
    if (fingers != _activeFingers) {
        if (_activeFingers == 0 && fingers > 0) {
            _tapStartMs    = now;
            _tapTravel     = 0;
            _tapMaxFingers = fingers;
            _tapMoved      = false;
            _tapHadPhysBtn = (physLeft || physRight);
            _scrollAxis    = 0;
        }

        if (fingers > _tapMaxFingers) {
            _tapMaxFingers = fingers;
        }

        if (_activeFingers == 2) {
            // Briefly lock cursor movement after scrolling to suppress lift jitter
            _postScrollLocked      = true;
            _postScrollLockUntilMs = now + SYN_POST_SCROLL_LOCK_MS;
            _scrollAccX            = 0;
            _scrollAccY            = 0;
            _scrollRemX            = 0;
            _scrollRemY            = 0;
            _scrollAxis            = 0;
        }

        if (fingers == 0 && _activeFingers > 0) {
#if ENABLE_TAP_CLICK
            if (!_tapMoved && !_tapHadPhysBtn && (now - _tapStartMs) <= SYN_TAP_MAX_MS) {
                if (_tapMaxFingers == 1) {
                    _tapClickBtn    = 0x01; // 1 finger = left click
                    _tapReleaseAtMs = now + SYN_TAP_CLICK_HOLD_MS;
                } else if (_tapMaxFingers == 2) {
                    _tapClickBtn    = 0x02; // 2 fingers = right click
                    _tapReleaseAtMs = now + SYN_TAP_CLICK_HOLD_MS;
                }
            }
#endif
            _scrollAxis = 0;
        }

        _activeFingers = fingers;
        _hasPrevPos    = false;
        // Skip 2 frames (~25 ms) so Synaptics' internal decaying average settles on new midpoint
        _settleFrames  = (fingers > 0) ? 2 : 0;
        _cursorRemX    = 0;
        _cursorRemY    = 0;
    }

    // Clear post-scroll cursor lockout once expired
    if (_postScrollLocked && (int32_t)(now - _postScrollLockUntilMs) >= 0) {
        _postScrollLocked = false;
    }

    // 5. Compute cursor or scroll deltas when finger count is stable
    int16_t outDx    = 0;
    int16_t outDy    = 0;
    int8_t  outWheel = 0;
    int8_t  outPan   = 0;

    if (fingers > 0 && rawFingers == fingers) {
        if (_settleFrames > 0) {
            _settleFrames--;
            _prevX      = x;
            _prevY      = y;
            _hasPrevPos = true;
        } else if (!_hasPrevPos) {
            _prevX      = x;
            _prevY      = y;
            _hasPrevPos = true;
        } else {
            int32_t rawDx = (int32_t)x - (int32_t)_prevX;
            int32_t rawDy = (int32_t)y - (int32_t)_prevY;
            _prevX = x;
            _prevY = y;

            if (abs(rawDx) <= SYN_MAX_STEP_DELTA && abs(rawDy) <= SYN_MAX_STEP_DELTA) {
                _tapTravel += (uint32_t)(abs(rawDx) + abs(rawDy));
                if (_tapTravel > SYN_TAP_MAX_MOVE) {
                    _tapMoved = true;
                }

                if (fingers == 1) {
                    bool isPalm = (_capPalmDetect && _capMultiFinger && w >= 14);
                    if (!isPalm && !_postScrollLocked) {
                        // Suppress minor capacitive micro-jitter while stationary
                        if (abs(rawDx) <= 2) rawDx = 0;
                        if (abs(rawDy) <= 2) rawDy = 0;

                        // In Synaptics +Y is up; in USB HID Mouse +Y is down
                        _cursorRemX += rawDx * MOUSE_SCALE;
                        _cursorRemY += (-rawDy) * MOUSE_SCALE;

                        outDx = (int16_t)(_cursorRemX / ABS_CURSOR_DIV);
                        outDy = (int16_t)(_cursorRemY / ABS_CURSOR_DIV);
                        _cursorRemX -= (int32_t)outDx * ABS_CURSOR_DIV;
                        _cursorRemY -= (int32_t)outDy * ABS_CURSOR_DIV;
                    }
                } else if (fingers == 2) {
                    const int32_t dir = SCROLL_NATURAL ? -1 : 1;

                    if (_scrollAxis == 0) {
                        _scrollAccX += rawDx;
                        _scrollAccY += rawDy;
                        int32_t ax = abs(_scrollAccX);
                        int32_t ay = abs(_scrollAccY);
                        if (ay >= SYN_SCROLL_AXIS_THRESH && ay >= ax) {
                            _scrollAxis = 1; // vertical
                            _scrollRemY = _scrollAccY * dir;
                        } else if (SCROLL_HORIZONTAL && ax >= SYN_SCROLL_AXIS_THRESH && ax > ay) {
                            _scrollAxis = 2; // horizontal
                            _scrollRemX = _scrollAccX * dir;
                        }
                    } else if (_scrollAxis == 1) {
                        _scrollRemY += rawDy * dir;
                    } else if (_scrollAxis == 2 && SCROLL_HORIZONTAL) {
                        _scrollRemX += rawDx * dir;
                    }

                    if (_scrollAxis == 1) {
                        int32_t ticks = _scrollRemY / ABS_SCROLL_DIV;
                        if (ticks != 0) {
                            outWheel = (int8_t)constrain(ticks, -127, 127);
                            _scrollRemY -= (int32_t)outWheel * ABS_SCROLL_DIV;
                        }
                    } else if (_scrollAxis == 2 && SCROLL_HORIZONTAL) {
                        int32_t ticks = _scrollRemX / ABS_PAN_DIV;
                        if (ticks != 0) {
                            outPan = (int8_t)constrain(ticks, -127, 127);
                            _scrollRemX -= (int32_t)outPan * ABS_PAN_DIV;
                        }
                    }
                }
            }
        }
    }

    // 6. Populate output packet combining physical buttons and virtual tap clicks
    packet.left   = physLeft  || ((_tapClickBtn & 0x01) != 0);
    packet.right  = physRight || ((_tapClickBtn & 0x02) != 0);
    packet.middle = physMiddle;
    packet.dx     = outDx;
    packet.dy     = outDy;
    packet.wheel  = outWheel;
    packet.pan    = outPan;
    packet.ready  = true;
}
