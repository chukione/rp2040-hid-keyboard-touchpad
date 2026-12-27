/**
 * ps2_diag.cpp – Firmware de diagnóstico AISLADO para el touchpad PS/2
 *
 * Compilar/subir con:   pio run -e ps2diag -t upload && pio device monitor
 *
 * No usa USB Host, ni HID, ni el driver del proyecto. Todo es polling
 * (sin interrupciones) y registra CADA transición de CLK/DATA con su
 * timestamp, como un mini analizador lógico. Así se ve exactamente
 * hasta dónde llega la comunicación con el touchpad.
 *
 * Comandos por el monitor serial (115200, cualquier fin de línea):
 *   l  – test eléctrico de líneas (pull-up / sin pull / pull-down / drive low)
 *   s  – sniff pasivo 2 s (¿el touchpad emite algo por sí solo?)
 *   p  – probe RTS: pide transmitir y ve si el touchpad genera reloj
 *   r  – reset (0xFF) con traza completa; espera BAT 0xAA 0x00
 *   i  – identificar Synaptics (E8 00 x4 + E9) y Device ID (F2)
 *   e  – init mínimo (FF, F6, F4) y luego volcado continuo de bytes
 *   x  – detener volcado
 *   t  – mostrar la última traza cruda de transiciones
 */

#include <Arduino.h>
#include <hardware/gpio.h>
#include <hardware/structs/sio.h>

#ifndef PS2_CLK_PIN
  #define PS2_CLK_PIN  16
#endif
#ifndef PS2_DATA_PIN
  #define PS2_DATA_PIN 17
#endif

static constexpr uint     CLK = PS2_CLK_PIN;
static constexpr uint     DAT = PS2_DATA_PIN;
static constexpr uint32_t CLK_M = 1u << CLK;
static constexpr uint32_t DAT_M = 1u << DAT;

// ── Lectura rápida: bit0 = CLK, bit1 = DATA ──────────────────────────────
static inline uint8_t rd() {
    uint32_t v = sio_hw->gpio_in;
    return ((v & CLK_M) ? 1 : 0) | ((v & DAT_M) ? 2 : 0);
}

// ── Open-drain emulado ───────────────────────────────────────────────────
static inline void lineLow(uint pin)     { gpio_put(pin, 0); gpio_set_dir(pin, GPIO_OUT); }
static inline void lineRelease(uint pin) { gpio_set_dir(pin, GPIO_IN); }

// ── Logger de transiciones ───────────────────────────────────────────────
struct Ev { uint32_t t; uint8_t s; char tag; };
static constexpr int LOG_N = 2048;
static Ev       logBuf[LOG_N];
static int      logLen   = 0;
static uint8_t  logLast  = 0xFF;
static uint32_t logT0    = 0;
static char     curTag   = ' ';   // etiqueta de la fase actual (para la traza)

static void logStart() {
    logLen = 0; logLast = 0xFF; logT0 = time_us_32(); curTag = ' ';
}
static inline uint8_t logPoll() {
    uint8_t s = rd();
    if (s != logLast) {
        logLast = s;
        if (logLen < LOG_N) logBuf[logLen++] = { time_us_32() - logT0, s, curTag };
    }
    return s;
}
static void pollFor(uint32_t us) {
    uint32_t t = time_us_32();
    while (time_us_32() - t < us) logPoll();
}
static bool waitLvl(uint8_t mask, bool level, uint32_t toUs) {
    uint32_t t = time_us_32();
    while (true) {
        uint8_t s = logPoll();
        if (((s & mask) != 0) == level) return true;
        if (time_us_32() - t > toUs) return false;
    }
}

static void printTrace(int from = 0, int maxLines = 400) {
    Serial.printf("  traza: %d transiciones (C=CLK D=DATA, t en us)\n", logLen);
    int n = 0;
    for (int i = from; i < logLen && n < maxLines; i++, n++) {
        Serial.printf("  %8lu  C=%d D=%d  %c\n", (unsigned long)logBuf[i].t,
                      logBuf[i].s & 1, (logBuf[i].s >> 1) & 1, logBuf[i].tag);
    }
    if (logLen - from > maxLines) Serial.println("  ... (truncado)");
}

// ── Decodificar tramas device→host a partir del log ──────────────────────
static int decodeFrames(int from, uint8_t* out, int maxOut, bool verbose) {
    int     nOut = 0, bits = 0;
    uint16_t frame = 0;
    uint8_t prevClk = 1;
    uint32_t lastT = 0;
    for (int i = from; i < logLen; i++) {
        uint8_t clk = logBuf[i].s & 1;
        if (prevClk && !clk) {                        // flanco de bajada
            if (bits && (logBuf[i].t - lastT) > 1000) {
                if (verbose) Serial.printf("  [trama incompleta descartada, %d bits]\n", bits);
                bits = 0; frame = 0;
            }
            lastT = logBuf[i].t;
            uint8_t d = (logBuf[i].s >> 1) & 1;
            frame |= (uint16_t)d << bits;
            if (++bits == 11) {
                uint8_t start = frame & 1, stop = (frame >> 10) & 1, par = (frame >> 9) & 1;
                uint8_t data  = (frame >> 1) & 0xFF;
                uint8_t ones  = __builtin_popcount(data) + par;
                bool ok = (start == 0) && (stop == 1) && (ones & 1);
                if (verbose || !ok)
                    Serial.printf("  rx 0x%02X  start=%d paridad=%s stop=%d %s\n", data, start,
                                  (ones & 1) ? "ok" : "MAL", stop, ok ? "" : "<-- ERROR");
                if (ok && nOut < maxOut) out[nOut++] = data;
                bits = 0; frame = 0;
            }
        }
        prevClk = clk;
    }
    if (bits && verbose) Serial.printf("  [quedaron %d bits sueltos]\n", bits);
    return nOut;
}

// ── Host → Device con traza ──────────────────────────────────────────────
static const char* sendByte(uint8_t data) {
    const char* fail = nullptr;
    curTag = 'I'; lineLow(CLK); pollFor(150);           // inhibir
    curTag = 'R'; lineLow(DAT); pollFor(10);            // request-to-send
    lineRelease(CLK);
    if (!waitLvl(1, true, 2000))   { fail = "CLK no sube tras soltarlo (sin pull-up / línea a GND?)"; goto out; }
    curTag = 'W';
    if (!waitLvl(1, false, 25000)) { fail = "el touchpad NUNCA genera reloj (no responde al RTS)"; goto out; }
    {
        uint8_t par = 1;
        for (int i = 0; i < 8; i++) {
            bool b = (data >> i) & 1; par ^= b;
            curTag = '0' + i;
            if (b) lineRelease(DAT); else lineLow(DAT);
            if (!waitLvl(1, true, 3000) || !waitLvl(1, false, 3000)) { fail = "reloj se detuvo en bits de datos"; goto out; }
        }
        curTag = 'P';
        if (par) lineRelease(DAT); else lineLow(DAT);
        if (!waitLvl(1, true, 3000) || !waitLvl(1, false, 3000)) { fail = "reloj se detuvo en paridad"; goto out; }
    }
    curTag = 'S'; lineRelease(DAT);
    if (!waitLvl(1, true, 3000))  { fail = "reloj se detuvo en stop"; goto out; }
    curTag = 'A';
    if (!waitLvl(2, false, 3000)) { fail = "sin bit de ACK de línea (DATA no baja)"; goto out; }
    if (!waitLvl(1, false, 3000)) { fail = "sin pulso de reloj de ACK"; goto out; }
    if (!waitLvl(1, true, 3000) || !waitLvl(2, true, 3000)) { fail = "bus no vuelve a reposo tras ACK"; goto out; }
out:
    lineRelease(DAT); lineRelease(CLK);
    curTag = '.';
    return fail;
}

// Envía un byte y captura la respuesta durante `respMs`. Devuelve nº bytes.
static int transact(uint8_t cmd, uint32_t respMs, uint8_t* resp, int maxResp, bool verbose) {
    logStart();
    const char* f = sendByte(cmd);
    int sendEnd = logLen;
    if (f) {
        Serial.printf("TX 0x%02X FALLÓ: %s\n", cmd, f);
        printTrace(0, 120);
        return -1;
    }
    pollFor(respMs * 1000);
    int n = decodeFrames(sendEnd, resp, maxResp, verbose);
    Serial.printf("TX 0x%02X ok -> RX:", cmd);
    for (int i = 0; i < n; i++) Serial.printf(" %02X", resp[i]);
    Serial.println(n ? "" : " (nada)");
    return n;
}

// ── Tests ────────────────────────────────────────────────────────────────
static int readWith(uint pin, int mode) {
    lineRelease(pin);
    gpio_set_pulls(pin, mode == 1, mode == 2);
    delayMicroseconds(200);
    int v = gpio_get(pin);
    gpio_set_pulls(pin, true, false);
    return v;
}

static void testLines() {
    Serial.println("\n== Test eléctrico de líneas ==");
    const uint pins[2] = { CLK, DAT };
    const char* names[2] = { "CLK ", "DATA" };
    for (int k = 0; k < 2; k++) {
        uint p = pins[k];
        int pu = readWith(p, 1), np = readWith(p, 0), pd = readWith(p, 2);
        lineLow(p); delayMicroseconds(50); int lo = gpio_get(p); lineRelease(p);
        uint32_t t = time_us_32(); while (!gpio_get(p) && time_us_32() - t < 1000) {}
        uint32_t rise = time_us_32() - t;
        Serial.printf("  %s GP%-2u: pullup=%d  sin-pull=%d  pulldown=%d  drive-low=%d  subida=%luus\n",
                      names[k], p, pu, np, pd, lo, (unsigned long)rise);
        if (!pu)            Serial.println("     !! Lee 0 incluso con pull-up: algo la tiene a GND (touchpad inhibiendo, corto, o pin equivocado)");
        else if (pd)        Serial.println("     OK: hay pull-up externo (touchpad/level-shifter) => la línea SÍ llega a algo");
        else                Serial.println("     ?? Sin pull-up externo: el cable no llega al touchpad o el shifter no tiene lado HV alimentado");
        if (lo)             Serial.println("     !! No se puede bajar la línea: pull-up externo demasiado fuerte o pin no es ese");
    }
}

static void sniff(uint32_t ms) {
    Serial.printf("\n== Sniff pasivo %lu ms (toca/mueve el touchpad) ==\n", (unsigned long)ms);
    logStart(); curTag = '.';
    pollFor(ms * 1000);
    uint8_t b[64];
    int n = decodeFrames(0, b, sizeof(b), false);
    Serial.printf("  %d transiciones, %d bytes:", logLen, n);
    for (int i = 0; i < n; i++) Serial.printf(" %02X", b[i]);
    Serial.println();
}

static void probeRts() {
    Serial.println("\n== Probe RTS (¿el touchpad genera reloj?) ==");
    logStart();
    curTag = 'I'; lineLow(CLK); pollFor(150);
    curTag = 'R'; lineLow(DAT); pollFor(10);
    lineRelease(CLK); curTag = 'W';
    pollFor(30000);                 // DATA queda en 0: el dispositivo verá 0x00 y paridad mala
    lineRelease(DAT); curTag = '.';
    pollFor(5000);
    int falls = 0; for (int i = 1; i < logLen; i++) if ((logBuf[i-1].s & 1) && !(logBuf[i].s & 1)) falls++;
    Serial.printf("  flancos de bajada de CLK generados por el touchpad: %d\n", falls);
    Serial.println(falls >= 10 ? "  => EL TOUCHPAD ESTÁ VIVO y responde al protocolo"
                 : falls     ? "  => responde parcialmente (revisar integridad de señal / niveles)"
                             : "  => NO responde. Revisar alimentación, GND común, CLK/DATA intercambiados, level shifter");
    printTrace(0, 60);
}

static void doReset() {
    Serial.println("\n== Reset 0xFF ==");
    uint8_t r[8];
    int n = transact(0xFF, 1200, r, 8, true);   // BAT tarda 300-750 ms
    if (n < 0) return;
    if (n >= 3 && r[0] == 0xFA && r[1] == 0xAA && r[2] == 0x00) Serial.println("  => RESET OK (FA AA 00)");
    else if (n >= 1 && r[0] == 0xFE) Serial.println("  => RESEND: el touchpad recibió mal el byte (timing/paridad)");
    else if (n >= 1 && r[0] == 0xFC) Serial.println("  => 0xFC: falló el self-test (BAT)");
    else Serial.println("  => respuesta inesperada; usa 't' para ver la traza");
}

static bool cmd(uint8_t c, uint8_t* r, int maxR, uint32_t ms = 50) {
    int n = transact(c, ms, r, maxR, false);
    return n >= 1 && r[0] == 0xFA;
}

static bool synArg(uint8_t arg) {
    uint8_t r[8];
    for (int i = 0; i < 4; i++) {
        if (!cmd(0xE8, r, 8) || !cmd((arg >> (6 - 2 * i)) & 3, r, 8)) return false;
    }
    return true;
}

static bool synQuery(uint8_t q, uint8_t out[3]) {
    uint8_t r[8];
    if (!synArg(q)) return false;
    int n = transact(0xE9, 50, r, 8, false);
    if (n < 4 || r[0] != 0xFA) return false;
    out[0] = r[1]; out[1] = r[2]; out[2] = r[3];
    return true;
}

static void identify() {
    Serial.println("\n== Identificación y Capacidades ==");
    uint8_t r[8], q[3];
    if (cmd(0xF2, r, 8)) Serial.printf("  Device ID: 0x%02X (00 = mouse PS/2)\n", r[1]);
    cmd(0xF5, r, 8);
    if (!synQuery(0x00, q)) { Serial.println("  fallo en Identify"); return; }
    Serial.printf("  Identify: %02X %02X %02X\n", q[0], q[1], q[2]);
    if (q[1] != 0x47) { Serial.println("  => no es Synaptics"); return; }
    Serial.printf("  => SYNAPTICS confirmado, firmware %d.%d, model code 0x%X\n",
                  q[2] & 0x0F, q[0], q[2] >> 4);
    if (synQuery(0x02, q) && q[1] == 0x47) {
        Serial.printf("  Capabilities: %02X %02X %02X  (ext=%d sleep=%d 4btn=%d multiFinger=%d palm=%d)\n",
                      q[0], q[1], q[2], (q[0] >> 7) & 1, (q[2] >> 4) & 1,
                      (q[2] >> 3) & 1, (q[2] >> 1) & 1, q[2] & 1);
    }
    if (synQuery(0x03, q) && !(q[1] & 1)) {
        Serial.printf("  Model ID: %02X %02X %02X  (newAbs=%d sensor=%d)\n",
                      q[0], q[1], q[2], (q[2] >> 7) & 1, q[0] & 0x3F);
    }
}

static int streamMode = 0; // 0=off, 1=relativo 3B, 2=Synaptics absoluto+W 6B
static void initStream() {
    Serial.println("\n== Init relativo + stream ==");
    uint8_t r[8];
    int n = transact(0xFF, 1200, r, 8, false);
    if (n < 3 || r[1] != 0xAA) { Serial.println("  reset no ok; abortando"); return; }
    if (!cmd(0xF6, r, 8)) { Serial.println("  F6 falló"); return; }
    if (!cmd(0xF4, r, 8)) { Serial.println("  F4 falló"); return; }
    Serial.println("  Stream relativo activo: mueve el dedo. 'x' para parar.");
    streamMode = 1;
}

static void initAbsStream() {
    Serial.println("\n== Init Synaptics Absoluto + W-mode (0xC1) ==");
    uint8_t r[8];
    int n = transact(0xFF, 1200, r, 8, false);
    if (n < 3 || r[1] != 0xAA) { Serial.println("  reset no ok; abortando"); return; }
    if (!cmd(0xF5, r, 8)) { Serial.println("  F5 falló"); return; }
    if (!synArg(0xC1) || !cmd(0xF3, r, 8) || !cmd(0x14, r, 8)) { Serial.println("  SetMode 0xC1 falló"); return; }
    delay(20);
    if (!cmd(0xF4, r, 8)) { Serial.println("  F4 falló"); return; }
    Serial.println("  Stream Absoluto+W activo (prueba 1 dedo y 2 dedos; 'x' para parar):");
    streamMode = 2;
}

// Recepción continua (polling) para modo relativo (3B) y absoluto+W (6B)
static void streamPoll() {
    static uint16_t frame = 0; static int bits = 0; static uint8_t prev = 1;
    static uint32_t lastT = 0; static uint8_t pkt[6]; static int pi = 0;
    uint8_t s = rd(); uint8_t clk = s & 1;
    if (prev && !clk) {
        uint32_t now = time_us_32();
        if (bits && now - lastT > 1000) { bits = 0; frame = 0; }
        lastT = now;
        frame |= (uint16_t)((s >> 1) & 1) << bits;
        if (++bits == 11) {
            uint8_t d = (frame >> 1) & 0xFF;
            bool ok = !(frame & 1) && (frame >> 10) && ((__builtin_popcount(d) + ((frame >> 9) & 1)) & 1);
            bits = 0; frame = 0;
            if (!ok) { Serial.println("  [byte con error de trama]"); pi = 0; }
            else if (streamMode == 1) {
                if (pi == 0 && !(d & 0x08)) { Serial.printf("  [desync %02X]\n", d); }
                else {
                    pkt[pi++] = d;
                    if (pi == 3) {
                        int dx = pkt[1] - ((pkt[0] & 0x10) ? 256 : 0);
                        int dy = pkt[2] - ((pkt[0] & 0x20) ? 256 : 0);
                        Serial.printf("  %02X %02X %02X  dx=%4d dy=%4d  L=%d R=%d M=%d\n",
                                      pkt[0], pkt[1], pkt[2], dx, dy,
                                      pkt[0] & 1, (pkt[0] >> 1) & 1, (pkt[0] >> 2) & 1);
                        pi = 0;
                    }
                }
            } else if (streamMode == 2) {
                if (pi == 0 && (d & 0xC8) != 0x80) { /* resync */ }
                else if (pi == 3 && (d & 0xC8) != 0xC0) { pi = ((d & 0xC8) == 0x80) ? 1 : 0; if (pi) pkt[0] = d; }
                else {
                    pkt[pi++] = d;
                    if (pi == 6) {
                        uint8_t  w = ((pkt[0] & 0x30) >> 2) | ((pkt[0] & 0x04) >> 1) | ((pkt[3] & 0x04) >> 2);
                        uint16_t x = ((uint16_t)(pkt[3] & 0x10) << 8) | ((uint16_t)(pkt[1] & 0x0F) << 8) | pkt[4];
                        uint16_t y = ((uint16_t)(pkt[3] & 0x20) << 7) | ((uint16_t)(pkt[1] & 0xF0) << 4) | pkt[5];
                        uint8_t  z = pkt[2];
                        if (z > 0 || (pkt[0] & 0x03)) {
                            Serial.printf("  X=%4u Y=%4u Z=%3u W=%2u  L=%d R=%d\n",
                                          x, y, z, w, pkt[0] & 1, (pkt[0] >> 1) & 1);
                        }
                        pi = 0;
                    }
                }
            }
        }
    }
    prev = clk;
}

static void menu() {
    Serial.printf("\n=== PS/2 DIAG ===  CLK=GP%u  DATA=GP%u\n", CLK, DAT);
    Serial.println(" l=lineas  s=sniff  p=probe RTS  r=reset  i=identificar+caps  e=stream rel  a=stream abs+W  x=stop  t=traza  h=menu");
}

void setup() {
    gpio_init(CLK); gpio_init(DAT);
    gpio_set_pulls(CLK, true, false); gpio_set_pulls(DAT, true, false);
    lineRelease(CLK); lineRelease(DAT);
    Serial.begin(115200);
    uint32_t t = millis(); while (!Serial && millis() - t < 10000) delay(10);
    delay(200);
    menu();
    testLines();
    probeRts();
    doReset();
    menu();
}

void loop() {
    if (streamMode) streamPoll();
    if (Serial.available()) {
        char c = Serial.read();
        switch (c) {
            case 'l': testLines(); break;
            case 's': sniff(2000); break;
            case 'p': probeRts(); break;
            case 'r': doReset(); break;
            case 'i': identify(); break;
            case 'e': initStream(); break;
            case 'a': initAbsStream(); break;
            case 'x': streamMode = 0; Serial.println("stream detenido"); break;
            case 't': printTrace(); break;
            case 'h': menu(); break;
            default: break;
        }
    }
}
