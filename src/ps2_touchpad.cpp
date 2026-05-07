/**
 * ps2_touchpad.cpp – Implementación del driver PS/2 bit-bang
 */

#include "ps2_touchpad.h"

// ── Statics (compartidos con ISR) ─────────────────────────────────────────
volatile uint8_t PS2Touchpad::_rxBuf[32]  = {};
volatile uint8_t PS2Touchpad::_rxHead     = 0;
volatile uint8_t PS2Touchpad::_rxTail     = 0;
volatile uint8_t PS2Touchpad::_recvBits   = 0;
volatile uint8_t PS2Touchpad::_recvByte   = 0;
volatile uint8_t PS2Touchpad::_recvParity = 0;

// Puntero global para que la ISR acceda a los pines (arduino-pico soporta
// attachInterrupt con lambda, pero usamos función estática por compatibilidad)
static PS2Touchpad* _instance = nullptr;

// ── ISR ───────────────────────────────────────────────────────────────────
void PS2Touchpad::_clkISR() {
    if (!_instance) return;

    bool bit = digitalRead(_instance->_dataPin);
    uint8_t bits = _instance->_recvBits;

    if (bits == 0) {
        // Bit de inicio: debe ser 0
        if (!bit) _instance->_recvBits++;
    } else if (bits >= 1 && bits <= 8) {
        // Bits de datos (LSB primero)
        _instance->_recvByte |= (bit << (bits - 1));
        _instance->_recvBits++;
    } else if (bits == 9) {
        // Bit de paridad (ignorado por simplicidad; agregar verificación si se desea)
        _instance->_recvBits++;
    } else if (bits == 10) {
        // Bit de parada: debe ser 1
        if (bit) {
            // Byte completo → guardar en buffer circular
            uint8_t next = (_instance->_rxHead + 1) & 0x1F;
            if (next != _instance->_rxTail) {
                _instance->_rxBuf[_instance->_rxHead] = _instance->_recvByte;
                _instance->_rxHead = next;
            }
        }
        // Resetear estado
        _instance->_recvBits   = 0;
        _instance->_recvByte   = 0;
        _instance->_recvParity = 0;
    }
}

// ── Primitivas de bajo nivel ──────────────────────────────────────────────
void PS2Touchpad::_setDataOutput() {
    pinMode(_dataPin, OUTPUT);
}

void PS2Touchpad::_setDataInput() {
    pinMode(_dataPin, INPUT_PULLUP);
}

void PS2Touchpad::_writeBit(bool bit) {
    digitalWrite(_dataPin, bit ? HIGH : LOW);
}

bool PS2Touchpad::_readBit() {
    return digitalRead(_dataPin);
}

/**
 * Envío de un byte al dispositivo PS/2 (modo host → device).
 * Protocolo: el host inhibe el reloj bajando CLK, luego DATA, suelta CLK,
 * envía 8 bits de datos, paridad impar, bit de parada, y espera ACK.
 */
bool PS2Touchpad::_sendByte(uint8_t data) {
    noInterrupts();
    detachInterrupt(digitalPinToInterrupt(_clkPin));

    // 1. Inhibir comunicación: CLK a LOW ≥100 µs
    pinMode(_clkPin, OUTPUT);
    digitalWrite(_clkPin, LOW);
    delayMicroseconds(150);

    // 2. DATA a LOW (bit de inicio)
    _setDataOutput();
    _writeBit(false);
    delayMicroseconds(10);

    // 3. Soltar CLK → el dispositivo tomará el control del reloj
    pinMode(_clkPin, INPUT_PULLUP);
    delayMicroseconds(10);

    // 4. Esperar que el dispositivo baje CLK
    uint32_t t = micros();
    while (digitalRead(_clkPin)) {
        if (micros() - t > 2000) { interrupts(); return false; }
    }

    // 5. Enviar 8 bits de datos (LSB primero)
    uint8_t parity = 1;
    for (int i = 0; i < 8; i++) {
        bool b = (data >> i) & 1;
        _writeBit(b);
        parity ^= b;

        // Esperar flanco de subida
        t = micros();
        while (!digitalRead(_clkPin)) { if (micros()-t>2000) { interrupts(); return false; } }
        // Esperar flanco de bajada
        while ( digitalRead(_clkPin)) { if (micros()-t>4000) { interrupts(); return false; } }
    }

    // 6. Bit de paridad impar
    _writeBit(parity);
    t = micros();
    while (!digitalRead(_clkPin)) { if (micros()-t>2000) { interrupts(); return false; } }
    while ( digitalRead(_clkPin)) { if (micros()-t>4000) { interrupts(); return false; } }

    // 7. Bit de parada (DATA en alta impedancia)
    _setDataInput();
    t = micros();
    while (!digitalRead(_clkPin)) { if (micros()-t>2000) { interrupts(); return false; } }
    while ( digitalRead(_clkPin)) { if (micros()-t>4000) { interrupts(); return false; } }

    // 8. Esperar ACK del dispositivo (DATA baja)
    t = micros();
    while (_readBit()) { if (micros()-t>2000) { interrupts(); return false; } }
    // Esperar que CLK y DATA vuelvan a alto
    t = micros();
    while (!digitalRead(_clkPin)) { if (micros()-t>2000) { interrupts(); return false; } }

    // 9. Restaurar ISR
    attachInterrupt(digitalPinToInterrupt(_clkPin), _clkISR, FALLING);
    interrupts();
    return true;
}

int16_t PS2Touchpad::_readByte() {
    if (_rxHead == _rxTail) return -1;
    uint8_t b = _rxBuf[_rxTail];
    _rxTail = (_rxTail + 1) & 0x1F;
    return b;
}

void PS2Touchpad::_drainBuffer() {
    _rxHead = _rxTail = 0;
}

// ── API pública ───────────────────────────────────────────────────────────
bool PS2Touchpad::sendCommand(uint8_t cmd) {
    if (!_sendByte(cmd)) return false;
    // Esperar ACK (el dispositivo enviará 0xFA)
    uint32_t t = millis();
    while (millis() - t < 200) {
        int16_t b = _readByte();
        if (b == PS2_ACK) return true;
        if (b >= 0) break; // respuesta inesperada
    }
    return false;
}

bool PS2Touchpad::begin() {
    _instance = this;

    // Configurar pines
    pinMode(_clkPin,  INPUT_PULLUP);
    pinMode(_dataPin, INPUT_PULLUP);
    delay(500); // Dar tiempo al touchpad para arrancar

    // Adjuntar ISR en flanco de bajada del reloj
    attachInterrupt(digitalPinToInterrupt(_clkPin), _clkISR, FALLING);

    // Reset del dispositivo
    _drainBuffer();
    if (!sendCommand(PS2_CMD_RESET)) {
        DBG_PRINTLN("PS2: Reset FAILED");
        return false;
    }

    // Esperar BAT OK (0xAA) y código de dispositivo (0x00 = mouse/touchpad)
    uint32_t t = millis();
    bool gotBat = false;
    while (millis() - t < 2000) {
        int16_t b = _readByte();
        if (b == PS2_BAT_OK) { gotBat = true; }
        if (gotBat && b == 0x00) break; // mouse estándar
    }

    if (!gotBat) {
        DBG_PRINTLN("PS2: No BAT OK");
        return false;
    }

    // Valores por defecto y habilitar modo stream
    sendCommand(PS2_CMD_SET_DEFAULTS);
    delay(10);
    sendCommand(PS2_CMD_ENABLE_STREAM);

    DBG_PRINTLN("PS2: Touchpad OK (modo stream)");
    return true;
}

bool PS2Touchpad::update(PS2Packet& packet) {
    // Leer bytes disponibles del buffer circular
    bool parsed = false;

    while (true) {
        int16_t b = _readByte();
        if (b < 0) break;

        // El primer byte de un paquete siempre tiene el bit 3 en alto
        if (_pktIdx == 0 && !(b & 0x08)) {
            DBG_PRINTLN("PS2: desynced, skipping byte");
            continue;
        }

        _pktBuf[_pktIdx++] = (uint8_t)b;

        if (_pktIdx == 3) {
            // Parsear paquete completo
            uint8_t status = _pktBuf[0];
            int16_t dx     = _pktBuf[1];
            int16_t dy     = _pktBuf[2];

            // Aplicar signo (complemento a dos de 9 bits)
            if (status & 0x10) dx -= 256;
            if (status & 0x20) dy -= 256;

            // Los touchpads invierten Y respecto a pantalla
            dy = -dy;

            packet.left   = (status & 0x01) != 0;
            packet.right  = (status & 0x02) != 0;
            packet.middle = (status & 0x04) != 0;
            packet.dx     = dx * MOUSE_SCALE;
            packet.dy     = dy * MOUSE_SCALE;
            packet.ready  = true;

            _pktIdx = 0;
            parsed  = true;
        }
    }

    return parsed;
}
