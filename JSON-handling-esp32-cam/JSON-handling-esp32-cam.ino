#include <HardwareSerial.h>

HardwareSerial PicoSerial(1);

// GPIO13 = TX  →  Pico GP1 (RX)
// GPIO14 = RX  ←  Pico GP0 (TX)
#define UART_TX_PIN 13
#define UART_RX_PIN 14
#define BAUD_RATE 115200

#define ACK_TIMEOUT 5000
#define MAX_RETRIES 3
#define RETRY_DELAY 300
#define WATCHDOG_MS 10000

static bool toggle = false;
static uint32_t lastReqTime = 0;
static bool seenFirstReq = false;
static bool busySending = false;

// ─────────────────────────────────────────────────────────────────────────────

void setup()
{
    Serial.begin(115200);
    delay(100);
    PicoSerial.begin(BAUD_RATE, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
    Serial.println("[UART] Ready — TX=13, RX=14");
}

// ── Key presence check — handles both {"req":1} and {"req": 1} ───────────────
bool hasKey(const String &s, const char *key)
{
    return s.indexOf(key) != -1;
}

// ─────────────────────────────────────────────────────────────────────────────

int waitForAck()
{
    unsigned long start = millis();

    while (millis() - start < ACK_TIMEOUT)
    {
        if (PicoSerial.available())
        {
            String msg = PicoSerial.readStringUntil('\n');
            msg.trim();
            if (msg.length() == 0)
                continue;

            Serial.print("[RX-ACK] ");
            Serial.println(msg);

            // Check for "ok" key — covers {"ok":1} and {"ok": 1}
            if (hasKey(msg, "\"ok\""))
            {
                if (hasKey(msg, ":1") || hasKey(msg, ": 1"))
                    return 1;
                if (hasKey(msg, ":0") || hasKey(msg, ": 0"))
                    return 0;
            }

            if (hasKey(msg, "\"req\""))
            {
                Serial.println("[INFO] Stale req during ACK wait — discarding");
                lastReqTime = millis();
            }
        }
        delay(10);
    }
    return -1;
}

// ─────────────────────────────────────────────────────────────────────────────

bool sendWithRetry(const String &json)
{
    busySending = true;

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++)
    {
        Serial.printf("[TRY %d/%d] %s\n", attempt, MAX_RETRIES, json.c_str());
        PicoSerial.flush();
        PicoSerial.println(json);

        int ack = waitForAck();
        if (ack == 1)
        {
            Serial.println("[ACK] OK");
            busySending = false;
            return true;
        }
        Serial.printf("[ACK] %s on attempt %d\n",
                      ack == 0 ? "Negative" : "Timeout", attempt);

        if (attempt < MAX_RETRIES)
            delay(RETRY_DELAY);
    }

    Serial.println("[FAIL] No ACK after all retries");
    busySending = false;
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────

void loop()
{
    if (PicoSerial.available())
    {
        String incoming = PicoSerial.readStringUntil('\n');
        incoming.trim();
        if (incoming.length() == 0)
            return;

        Serial.print("[RX] ");
        Serial.println(incoming);

        // FIX: check for "req" key only — immune to spacing differences
        if (hasKey(incoming, "\"req\""))
        {
            lastReqTime = millis();
            seenFirstReq = true;

            String msg;
            if (!toggle)
            {
                msg = "{\"status\":0}";
            }
            else
            {
                msg = "{\"status\":1,\"codes\":"
                      "[{\"x\":100,\"y\":100,\"ok\":0},"
                      "{\"x\":200,\"y\":200,\"ok\":1}]}";
            }
            toggle = !toggle;

            if (!sendWithRetry(msg))
            {
                Serial.println("[WARN] Pico did not ACK");
            }
        }
    }

    if (seenFirstReq && !busySending &&
        (millis() - lastReqTime >= WATCHDOG_MS))
    {
        Serial.println("[WATCHDOG] Pico silent — sending ping");
        PicoSerial.println("{\"ping\":1}");
        lastReqTime = millis();
    }
}