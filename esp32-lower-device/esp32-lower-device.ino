#include <BluetoothSerial.h>

// ── Pin RS485 ────────────────────────────────────────────
#define RX_PIN  26
#define TX_PIN  27
#define DE_RE   25

// ── Pin Relay Perangkat Bawah ─────────────────────────────
#define R1_PIN  19
#define R2_PIN  21
#define R3_PIN  18
#define R4_PIN  17
#define R5_PIN  16
#define R6_PIN  22

// ── Logic Relay (aktif HIGH) ──────────────────────────────
#define RELAY_ON  HIGH
#define RELAY_OFF LOW

// ── Jumlah Relay ─────────────────────────────────────────
#define RELAY_COUNT_LOWER  6
#define RELAY_COUNT_UPPER  12

// ── Timeout tunggu respon STM32 (ms) ─────────────────────
#define RS485_TIMEOUT  1000

BluetoothSerial SerialBT;

const int relayPins[RELAY_COUNT_LOWER] = {
    R1_PIN, R2_PIN, R3_PIN, R4_PIN, R5_PIN, R6_PIN
};

bool relayState[RELAY_COUNT_LOWER]  = {false};
bool srState[RELAY_COUNT_UPPER]     = {false};

String btBuffer  = "";
String usbBuffer = "";
String rs485Buf  = "";

// ── Log ke Serial USB ─────────────────────────────────────
void log(const String &msg)
{
    Serial.println("[LOG] " + msg);
}

// ─────────────────────────────────────────────────────────
void setRelay(int idx, bool on)
{
    relayState[idx] = on;
    digitalWrite(relayPins[idx], on ? RELAY_ON : RELAY_OFF);
    log("Relay R" + String(idx + 1) + " -> " + (on ? "ON" : "OFF"));
}

// ─────────────────────────────────────────────────────────
void rs485Send(const String &cmd)
{
    log("RS485 TX -> " + cmd);
    digitalWrite(DE_RE, HIGH);
    delayMicroseconds(500);          // bus settle sebelum transmit
    Serial2.print(cmd);
    Serial2.flush();                 // tunggu TX selesai
    delayMicroseconds(500);          // pastikan bit terakhir sudah keluar
    digitalWrite(DE_RE, LOW);
    delay(5);                        // tunggu echo tiba
    while (Serial2.available()) Serial2.read();  // buang echo diri sendiri
}

// ─────────────────────────────────────────────────────────
void parseRS485Response(const String &resp)
{
    log("RS485 RX <- " + resp);
    for (int i = 0; i < RELAY_COUNT_UPPER; i++) {
        // pakai " SR" atau awal string agar SR1 tidak cocok ke SR10/SR11/SR12
        String key = String(i == 0 ? "" : " ") + "SR" + String(i + 1) + "=";
        int idx = (i == 0) ? resp.indexOf("SR1=") : resp.indexOf(key);
        if (idx != -1) {
            int valStart = idx + (i == 0 ? 4 : key.length());
            String val = resp.substring(valStart, valStart + 3);
            srState[i] = val.startsWith("ON");
        }
    }
}

// ─────────────────────────────────────────────────────────
bool waitRS485Response()
{
    unsigned long t = millis();
    rs485Buf = "";
    while (millis() - t < RS485_TIMEOUT) {
        while (Serial2.available()) {
            char c = (char)Serial2.read();
            if (c == '\n') {
                parseRS485Response(rs485Buf);
                rs485Buf = "";
                return true;
            } else if (c != '\r') {
                rs485Buf += c;
            }
        }
        // akumulasi data BT/USB agar tidak hilang saat menunggu respons
        while (SerialBT.available()) {
            char c = (char)SerialBT.read();
            if (c != '\r') btBuffer += c;
        }
        while (Serial.available()) {
            char c = (char)Serial.read();
            if (c != '\r') usbBuffer += c;
        }
    }
    log("RS485 TIMEOUT - tidak ada respon STM32");
    return false;
}

// ─────────────────────────────────────────────────────────
String buildStatus()
{
    String s = "";
    for (int i = 0; i < RELAY_COUNT_LOWER; i++) {
        if (i > 0) s += " ";
        s += "R" + String(i + 1) + "=" + (relayState[i] ? "ON" : "OFF");
    }
    for (int i = 0; i < RELAY_COUNT_UPPER; i++) {
        s += " SR" + String(i + 1) + "=" + (srState[i] ? "ON" : "OFF");
    }
    return s;
}

// ─────────────────────────────────────────────────────────
void processCommand(String cmd, bool fromBT)
{
    cmd.trim();
    if (cmd.length() == 0) return;

    String src = fromBT ? "BT" : "USB";
    log("CMD [" + src + "] -> " + cmd);

    if (cmd == "STATE") {
        // Kirim status saat ini tanpa ubah apapun
        String status = buildStatus();
        log("STATUS -> " + status);
        if (fromBT) SerialBT.println(status);
        else        Serial.println(status);
        return;

    } else if (cmd.startsWith("SR")) {
        rs485Send(cmd + "\r\n");
        waitRS485Response();

    } else if (cmd.startsWith("R")) {
        int spaceIdx = cmd.indexOf(' ');
        if (spaceIdx == -1) return;

        int num    = cmd.substring(1, spaceIdx).toInt();
        String act = cmd.substring(spaceIdx + 1);
        act.trim();

        if (num < 1 || num > RELAY_COUNT_LOWER) {
            log("ERROR: nomor relay tidak valid: " + String(num));
            return;
        }
        setRelay(num - 1, act == "ON");

    } else {
        log("ERROR: perintah tidak dikenal: " + cmd);
        return;
    }

    String status = buildStatus();
    log("STATUS -> " + status);

    if (fromBT) {
        SerialBT.println(status);
    } else {
        Serial.println(status);
    }
}

// ─────────────────────────────────────────────────────────
void setup()
{
    Serial.begin(115200);
    log("=== ESP32 Lower Device Boot ===");

    // Init relay — semua OFF
    for (int i = 0; i < RELAY_COUNT_LOWER; i++) {
        pinMode(relayPins[i], OUTPUT);
        digitalWrite(relayPins[i], RELAY_OFF);
    }
    log("Relay init OK - semua OFF");

    // Init RS485
    Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
    pinMode(DE_RE, OUTPUT);
    digitalWrite(DE_RE, LOW);
    log("RS485 init OK");

    // Init Bluetooth
    SerialBT.begin("onboard-controller");
    log("Bluetooth siap: KontrolPerangkat");
    log("==============================");
}

// ─────────────────────────────────────────────────────────
void loop()
{
    // Baca dari Bluetooth
    while (SerialBT.available()) {
        char c = (char)SerialBT.read();
        if (c == '\n') {
            processCommand(btBuffer, true);
            btBuffer = "";
        } else if (c != '\r') {
            btBuffer += c;
        }
    }

    // Baca dari Serial USB (untuk debugging dari PC)
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n') {
            processCommand(usbBuffer, false);
            usbBuffer = "";
        } else if (c != '\r') {
            usbBuffer += c;
        }
    }
}
