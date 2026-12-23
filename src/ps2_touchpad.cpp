/**
 * ps2_touchpad.cpp – Implementación del driver PS/2 bit-bang open-drain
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

// Timeout máximo entre bits de un mismo byte PS/2 (reloj típico: 60–100 µs/bit)
static constexpr uint32_t PS2_BIT_TIMEOUT_US = 2000;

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

    do {
        // 1. Inhibir comunicación: CLK a LOW ≥ 100 µs
        _driveLow(_clkPin);
        delayMicroseconds(120);

        // 2. Request-to-Send: DATA a LOW (bit de inicio)
        _driveLow(_dataPin);
        delayMicroseconds(10);

        // 3. Soltar CLK → el dispositivo toma el control del reloj
        _releaseLine(_clkPin);

        // 4. Esperar a que el dispositivo baje CLK (spec PS/2: hasta 15 ms)
        if (!_waitPin(_clkPin, false, 20000)) break;

        // 5. Enviar 8 bits de datos (LSB primero) mientras CLK está LOW
        uint8_t parity = 1;
        bool dataOk = true;
        for (int i = 0; i < 8; i++) {
            bool b = ((data >> i) & 1) != 0;
            _writeDataBit(b);
            if (b) parity ^= 1;

            // Flanco de subida (el dispositivo muestrea el bit) y luego bajada
            if (!_waitPin(_clkPin, true,  2000)) { dataOk = false; break; }
            if (!_waitPin(_clkPin, false, 2000)) { dataOk = false; break; }
        }
        if (!dataOk) break;

        // 6. Bit de paridad impar
        _writeDataBit(parity != 0);
        if (!_waitPin(_clkPin, true,  2000)) break;
        if (!_waitPin(_clkPin, false, 2000)) break;

        // 7. Bit de parada: liberar DATA (pull-up lo lleva a HIGH)
        _releaseLine(_dataPin);
        if (!_waitPin(_clkPin, true, 2000)) break;

        // 8. Esperar ACK del dispositivo: DATA baja, pulso de reloj LOW, y retorno a HIGH
        if (!_waitPin(_dataPin, false, 2000)) break;
        if (!_waitPin(_clkPin,  false, 2000)) break;
        if (!_waitPin(_clkPin,  true,  2000)) break;
        if (!_waitPin(_dataPin, true,  2000)) break;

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

    return ok;
}

int16_t PS2Touchpad::_readByte() {
    uint8_t tail = _rxTail;
    if (_rxHead == tail) return -1;
    uint8_t b = _rxBuf[tail];
    _rxTail = (tail + 1) & RX_BUF_MASK;
    return b;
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

// ── API pública ───────────────────────────────────────────────────────────
bool PS2Touchpad::sendCommand(uint8_t cmd) {
    for (int attempt = 0; attempt < 2; attempt++) {
        if (!_sendByte(cmd)) return false;

        // Esperar ACK (0xFA) o RESEND (0xFE)
        uint32_t t = millis();
        bool resend = false;
        while ((millis() - t) < 200) {
            int16_t b = _readByte();
            if (b == PS2_ACK) return true;
            if (b == PS2_RESEND) {
                resend = true;
                break;
            }
            if (b >= 0) return false; // respuesta inesperada
        }
        if (!resend) break;
    }
    return false;
}

bool PS2Touchpad::begin() {
    _instance    = this;
    _initialized = false;

    // Configurar pines en reposo (open-drain con pull-up)
    _releaseLine(_clkPin);
    _releaseLine(_dataPin);
    delay(500); // Dar tiempo al touchpad para completar su encendido inicial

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

    // Valores por defecto y habilitar modo stream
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
    DBG_PRINTLN("PS2: Touchpad OK (modo stream)");
    return true;
}

bool PS2Touchpad::update(PS2Packet& packet) {
    packet.ready = false;

    while (true) {
        int16_t b = _readByte();
        if (b < 0) return false;

        // El primer byte de un paquete estándar siempre tiene el bit 3 en alto
        if (_pktIdx == 0 && !(b & 0x08)) {
            DBG_PRINTLN("PS2: desynced, skipping byte");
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
            packet.ready  = true;

            _pktIdx = 0;
            // Retornar de inmediato para que loop() procese cada paquete sin descartar ninguno
            return true;
        }
    }
}
