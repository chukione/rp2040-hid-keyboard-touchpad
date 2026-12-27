/**
 * ps2_touchpad.cpp – Driver PS/2 bit-bang open-drain + Synaptics Absoluto/W-mode
 */

#include "ps2_touchpad.h"

// ── Statics (compartidos con ISR) ─────────────────────────────────────────
volatile uint8_t  PS2Touchpad::_rxBuf[PS2Touchpad::RX_BUF_SIZE] = {};
volatile uint8_t  PS2Touchpad::_rxHead     = 0;
volatile uint8_t  PS2Touchpad::_rxTail     = 0;
volatile uint8_t  PS2Touchpad::_recvBits   = 0;
volatile uint8_t  PS2Touchpad::_recvByte   = 0;
volatile uint8_t  PS2Touchpad::_recvParity = 0;
volatile bool     PS2Touchpad::_parityOk   = false;
volatile uint32_t PS2Touchpad::_lastBitUs  = 0;

static PS2Touchpad* _instance = nullptr;

// Timeout máximo entre bits de un mismo byte PS/2 (reloj típico: 60–160 µs/bit)
static constexpr uint32_t PS2_BIT_TIMEOUT_US      = 2000;

// Umbrales del motor de gestos Synaptics Absoluto + W-mode
static constexpr uint8_t  SYN_Z_TOUCH_HIGH        = 32;   ///< Z mínimo para detectar contacto
static constexpr uint8_t  SYN_Z_TOUCH_LOW         = 24;   ///< Z por debajo del cual se suelta (histéresis)
static constexpr int32_t  SYN_MAX_STEP_DELTA      = 800;  ///< Salto imposible en 12.5 ms (descarte de ruido)
static constexpr int32_t  SYN_SCROLL_AXIS_THRESH  = 60;   ///< Recorrido mínimo para fijar eje de scroll
static constexpr uint32_t SYN_POST_SCROLL_LOCK_MS = 120;  ///< Bloqueo breve de cursor al salir de 2 dedos
static constexpr uint32_t SYN_TAP_MAX_MS          = 200;  ///< Duración máxima de un tap
static constexpr uint32_t SYN_TAP_MAX_MOVE        = 150;  ///< Desplazamiento máximo acumulado en un tap
static constexpr uint32_t SYN_TAP_CLICK_HOLD_MS   = 30;   ///< Duración del clic virtual generado por tap

// ── ISR ───────────────────────────────────────────────────────────────────
void PS2Touchpad::_clkISR() {
    if (!_instance) return;

    uint32_t now = micros();
    if (_recvBits > 0 && (now - _lastBitUs) > PS2_BIT_TIMEOUT_US) {
        // Pausa larga o ruido previo: reiniciar sincronización de byte
        _recvBits   = 0;
        _recvByte   = 0;
        _recvParity = 0;
        _parityOk   = false;
    }
    _lastBitUs = now;

    bool bit = digitalRead(_instance->_dataPin);
    uint8_t bits = _recvBits;

    if (bits == 0) {
        // Bit de inicio: debe ser 0
        if (!bit) {
            _recvBits   = 1;
            _recvByte   = 0;
            _recvParity = 1; // Paridad impar: comienza en 1
            _parityOk   = false;
        }
    } else if (bits >= 1 && bits <= 8) {
        // Bits de datos (LSB primero)
        if (bit) {
            _recvByte   |= (uint8_t)(1u << (bits - 1));
            _recvParity ^= 1;
        }
        _recvBits = bits + 1;
    } else if (bits == 9) {
        // Bit de paridad impar
        _parityOk = (bit == (_recvParity != 0));
        _recvBits = 10;
    } else if (bits == 10) {
        // Bit de parada: debe ser 1 y paridad válida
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

// ── Primitivas de bajo nivel (open-drain) ─────────────────────────────────
void PS2Touchpad::_driveLow(uint8_t pin) {
    // Escribir LOW antes de pasar a OUTPUT evita un glitch push-pull HIGH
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
 * Envío de un byte al dispositivo PS/2 (modo host → device, open-drain).
 *
 * No deshabilita todas las interrupciones del núcleo (`noInterrupts`) durante
 * el envío para no bloquear el stack TinyUSB Device en Core 0; simplemente
 * desacopla la ISR de `_clkPin` y la restaura SIEMPRE al terminar (éxito o error).
 */
bool PS2Touchpad::_sendByte(uint8_t data) {
    detachInterrupt(digitalPinToInterrupt(_clkPin));

    bool ok = false;
    uint8_t failStep = 0;

    do {
        // 1. Inhibir comunicación: CLK a LOW ≥ 100 µs
        _driveLow(_clkPin);
        delayMicroseconds(120);

        // 2. Request-to-Send: DATA a LOW (bit de inicio)
        _driveLow(_dataPin);
        delayMicroseconds(10);

        // 3. Soltar CLK → esperar a que realmente suba a HIGH (tiempo de subida RC del pull-up)
        //    antes de esperar a que el dispositivo baje CLK; si no, a 120 MHz se lee el LOW
        //    residual del paso 1 y se rompe el Request-to-Send.
        _releaseLine(_clkPin);
        if (!_waitPin(_clkPin, true, 2000)) { failStep = 3; break; }

        // 4. Esperar a que el dispositivo baje CLK (spec PS/2: hasta 15 ms)
        if (!_waitPin(_clkPin, false, 20000)) { failStep = 4; break; }

        // 5. Enviar 8 bits de datos (LSB primero) mientras CLK está LOW
        uint8_t parity = 1;
        bool dataOk = true;
        for (int i = 0; i < 8; i++) {
            bool b = ((data >> i) & 1) != 0;
            _writeDataBit(b);
            if (b) parity ^= 1;

            // Flanco de subida (el dispositivo muestrea el bit) y luego bajada
            if (!_waitPin(_clkPin, true,  2000)) { dataOk = false; failStep = 51; break; }
            if (!_waitPin(_clkPin, false, 2000)) { dataOk = false; failStep = 52; break; }
        }
        if (!dataOk) break;

        // 6. Bit de paridad impar
        _writeDataBit(parity != 0);
        if (!_waitPin(_clkPin, true,  2000)) { failStep = 61; break; }
        if (!_waitPin(_clkPin, false, 2000)) { failStep = 62; break; }

        // 7. Bit de parada: liberar DATA (pull-up lo lleva a HIGH)
        _releaseLine(_dataPin);
        if (!_waitPin(_clkPin, true, 2000)) { failStep = 7; break; }

        // 8. Esperar ACK del dispositivo: DATA baja, pulso de reloj LOW, y retorno a HIGH
        if (!_waitPin(_dataPin, false, 2000)) { failStep = 81; break; }
        if (!_waitPin(_clkPin,  false, 2000)) { failStep = 82; break; }
        if (!_waitPin(_clkPin,  true,  2000)) { failStep = 83; break; }
        if (!_waitPin(_dataPin, true,  2000)) { failStep = 84; break; }

        ok = true;
    } while (false);

    // 9. Cleanup garantizado en éxito y en error: liberar bus y restaurar ISR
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
        Serial.print(") timeout en paso ");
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

// ── Comandos PS/2 y secuencias especiales Synaptics ──────────────────────
bool PS2Touchpad::sendCommand(uint8_t cmd) {
    for (int attempt = 0; attempt < 2; attempt++) {
        if (!_sendByte(cmd)) return false;

        // Esperar ACK (0xFA) o RESEND (0xFE)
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
            Serial.print(" -> rx inesperado 0x");
            Serial.println(b, HEX);
#endif
            return false;
        }
        if (!resend) {
#ifdef DEBUG_SERIAL
            Serial.print("PS2: cmd 0x");
            Serial.print(cmd, HEX);
            Serial.println(" -> sin respuesta (timeout esperando ACK)");
#endif
            break;
        }
    }
    return false;
}

bool PS2Touchpad::_sendCommandArg(uint8_t cmd, uint8_t arg) {
    // Spec Synaptics §3.2.3: si el argumento provoca RESEND, reenviar comando completo
    for (int attempt = 0; attempt < 2; attempt++) {
        if (sendCommand(cmd) && sendCommand(arg)) {
            return true;
        }
        delay(5);
    }
    return false;
}

bool PS2Touchpad::_synapticsSlicedArg(uint8_t arg) {
    // Spec Synaptics §3.5: 4 comandos Set Resolution (0xE8) codificando 2 bits c/u (MSB primero)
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
    // Spec Synaptics §3.5.2: 4x Set Resolution + Set Sample Rate 20 (0xF3 0x14)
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
    // Comando inerte previo recomendado por §3.5
    if (!sendCommand(PS2_CMD_DISABLE_STREAM)) return false;

    // 1. Query $00: Identify TouchPad
    uint8_t id[3] = {};
    if (!_synapticsQuery(SYN_QUERY_IDENTIFY, id)) return false;
    if (id[1] != 0x47) return false; // No es Synaptics

    uint8_t fwMajor = id[2] & 0x0F;

#ifdef DEBUG_SERIAL
    uint8_t fwMinor = id[0];
    Serial.print("PS2: Synaptics detectado fw ");
    Serial.print(fwMajor);
    Serial.print(".");
    Serial.println(fwMinor);
#endif

    if (fwMajor < 4) return false;

    // 2. Query $02: Read Capabilities
    uint8_t cap[3] = {};
    if (!_synapticsQuery(SYN_QUERY_CAPABILITIES, cap)) return false;
    if (cap[1] != 0x47 || !(cap[0] & 0x80)) {
        DBG_PRINTLN("PS2: Synaptics sin capExtended/W-mode");
        return false;
    }

    _capExtended    = true;
    _capFourButtons = (cap[2] & 0x08) != 0;
    _capMultiFinger = (cap[2] & 0x02) != 0;
    _capPalmDetect  = (cap[2] & 0x01) != 0;

    // 3. Query $03: Read Model ID (verificar infoNewAbs)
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
        Serial.println("PS2: aviso -> capMultiFinger=0, usando respaldo por ancho W");
    }
#endif

    if (!newAbs) return false;

    // 4. Activar Modo Absoluto + 80 pps + W-mode (0xC1)
    //    IMPORTANTE: NO enviar Set Defaults (0xF6) después porque borra el bit Absolute.
    uint8_t modeByte = SYN_MODE_ABSOLUTE | SYN_MODE_HIGH_RATE | SYN_MODE_W_MODE;
    if (!_synapticsSetMode(modeByte)) {
        DBG_PRINTLN("PS2: Synaptics SetMode(0xC1) FAILED");
        return false;
    }
    delay(20);

    // 5. Habilitar stream de paquetes absolutos de 6 bytes
    if (!sendCommand(PS2_CMD_ENABLE_STREAM)) {
        DBG_PRINTLN("PS2: Enable Stream (Absoluto) FAILED");
        return false;
    }

    return true;
}

// ── API pública ───────────────────────────────────────────────────────────
bool PS2Touchpad::begin() {
    _instance       = this;
    _initialized    = false;
    _absoluteMode   = false;
    _capExtended    = false;
    _capMultiFinger = false;
    _capPalmDetect  = false;
    _capFourButtons = false;
    _resetAbsoluteState();

    // Configurar pines en reposo (open-drain con pull-up)
    _releaseLine(_clkPin);
    _releaseLine(_dataPin);
    delay(800); // Spec Synaptics §3.3: power-on self-test y calibración tarda 300–1000 ms (típico 750 ms)

#ifdef DEBUG_SERIAL
    Serial.print("PS2: reposo -> CLK(GP");
    Serial.print(_clkPin);
    Serial.print(")=");
    Serial.print(digitalRead(_clkPin));
    Serial.print(" DATA(GP");
    Serial.print(_dataPin);
    Serial.print(")=");
    Serial.println(digitalRead(_dataPin));
#endif

    // Adjuntar ISR en flanco de bajada del reloj
    attachInterrupt(digitalPinToInterrupt(_clkPin), _clkISR, FALLING);

    // Reset del dispositivo (hasta 2 intentos por si aún estaba en auto-test)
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

    // Esperar BAT OK (0xAA) y código de dispositivo (0x00 = mouse/touchpad)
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
        DBG_PRINTLN("PS2: Synaptics Absoluto + W-mode OK (scroll 2 dedos activo)");
        return true;
    }
    DBG_PRINTLN("PS2: Fallback a modo PS/2 relativo estándar");
    _drainBuffer();
#endif

    // Fallback: valores por defecto y habilitar modo stream relativo estándar (3 bytes)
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
    DBG_PRINTLN("PS2: Touchpad OK (modo stream relativo)");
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

// ── Modo Relativo estándar (3 bytes) ─────────────────────────────────────
bool PS2Touchpad::_updateRelative(PS2Packet& packet) {
    while (true) {
        int16_t b = _readByte();
        if (b < 0) return false;

        // El primer byte de un paquete estándar siempre tiene el bit 3 en alto
        if (_pktIdx == 0 && !(b & 0x08)) {
            continue;
        }

        _pktBuf[_pktIdx++] = (uint8_t)b;

        if (_pktIdx == 3) {
            uint8_t status = _pktBuf[0];
            int16_t dx     = _pktBuf[1];
            int16_t dy     = _pktBuf[2];

            // Aplicar signo (complemento a dos de 9 bits) y saturar en overflow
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

            // En PS/2 +Y es hacia arriba; en USB HID Mouse +Y es hacia abajo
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

// ── Modo Synaptics Absoluto + W-mode (6 bytes) ───────────────────────────
bool PS2Touchpad::_updateAbsolute(PS2Packet& packet) {
    uint32_t now = millis();

    // Garantizar liberación de clic virtual por tap aunque cesen los paquetes PS/2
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
        // Spec §3.6: bytes de un mismo paquete llegan separados ≤ 20 ms
        if (_pktIdx > 0 && (now - _lastPktByteMs) > 50) {
            _pktIdx = 0;
        }
        _lastPktByteMs = now;

        // Sincronización estricta según Figura 3-19 (Wmode = 1):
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

    // Decodificación exacta Figura 3-19 (Synaptics 510-000080-A, p. 42)
    uint8_t  w = (uint8_t)(((p[0] & 0x30) >> 2) | ((p[0] & 0x04) >> 1) | ((p[3] & 0x04) >> 2));
    uint16_t x = (uint16_t)(((uint16_t)(p[3] & 0x10) << 8) | ((uint16_t)(p[1] & 0x0F) << 8) | p[4]);
    uint16_t y = (uint16_t)(((uint16_t)(p[3] & 0x20) << 7) | ((uint16_t)(p[1] & 0xF0) << 4) | p[5]);
    uint8_t  z = p[2];

    // W == 3 está reservado / paquetes pass-through de TrackPoint: ignorar sin alterar estado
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

    // 1. Detección de contacto con histéresis en Z
    if (!_touching) {
        if (z >= SYN_Z_TOUCH_HIGH) _touching = true;
    } else {
        if (z < SYN_Z_TOUCH_LOW) _touching = false;
    }

    // 2. Número de dedos detectado en este paquete
    uint8_t rawFingers = 0;
    if (_touching) {
        if (_capMultiFinger) {
            if (w == 0)      rawFingers = 2;
            else if (w == 1) rawFingers = 3;
            else if (w >= 4) rawFingers = 1;
            else             rawFingers = (_activeFingers > 0) ? _activeFingers : 1;
        } else if (_capPalmDetect) {
            // Respaldo para pads sin capMultiFinger: dos dedos reportan W alto
            rawFingers = (w >= SYN_WIDE_W_SCROLL_MIN) ? 2 : 1;
        } else {
            rawFingers = 1;
        }
    }

    // 3. Antirrebote al salir de 2 dedos -> 1 dedo (evita saltos si los dedos se juntan)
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

    // 4. Transiciones en cantidad de dedos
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
            // Bloquear cursor brevemente tras hacer scroll para evitar sacudidas al soltar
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
                    _tapClickBtn    = 0x01; // 1 dedo = clic izquierdo
                    _tapReleaseAtMs = now + SYN_TAP_CLICK_HOLD_MS;
                } else if (_tapMaxFingers == 2) {
                    _tapClickBtn    = 0x02; // 2 dedos = clic derecho
                    _tapReleaseAtMs = now + SYN_TAP_CLICK_HOLD_MS;
                }
            }
#endif
            _scrollAxis = 0;
        }

        _activeFingers = fingers;
        _hasPrevPos    = false;
        // Dejar 2 paquetes (~25 ms) para que converja el filtro interno al cambiar punto medio
        _settleFrames  = (fingers > 0) ? 2 : 0;
        _cursorRemX    = 0;
        _cursorRemY    = 0;
    }

    // Desbloquear cooldown post-scroll cuando expire
    if (_postScrollLocked && (int32_t)(now - _postScrollLockUntilMs) >= 0) {
        _postScrollLocked = false;
    }

    // 5. Calcular deltas de cursor o scroll cuando el estado de dedos es estable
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
                        // Eliminar micro-jitter capacitivo cuando el dedo está quieto
                        if (abs(rawDx) <= 2) rawDx = 0;
                        if (abs(rawDy) <= 2) rawDy = 0;

                        // En Synaptics +Y es hacia arriba; en USB HID Mouse +Y es hacia abajo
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

    // 6. Rellenar paquete de salida combinando botones físicos y tap virtual
    packet.left   = physLeft  || ((_tapClickBtn & 0x01) != 0);
    packet.right  = physRight || ((_tapClickBtn & 0x02) != 0);
    packet.middle = physMiddle;
    packet.dx     = outDx;
    packet.dy     = outDy;
    packet.wheel  = outWheel;
    packet.pan    = outPan;
    packet.ready  = true;
}
