// ESP32-CAM UART Communication
// TX = GPIO13, RX = GPIO14
// Connect: GPIO13 → RP2040 GP1 (RX), GPIO14 → RP2040 GP0 (TX)

#include <HardwareSerial.h>

// Use UART1 on custom pins (UART0 is used by the USB-Serial bridge)
HardwareSerial PicoSerial(1);

#define UART_TX_PIN 13
#define UART_RX_PIN 14
#define BAUD_RATE   115200

void setup() {
  Serial.begin(115200);           // USB debug monitor
  Serial.println("ESP32-CAM UART init...");

  // Begin custom UART on GPIO13 (TX) and GPIO14 (RX)
  PicoSerial.begin(BAUD_RATE, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
  Serial.println("UART started on TX=13, RX=14");
}

void loop() {
  // --- Send a message to RP2040 every second ---
  static uint32_t lastSend = 0;
  if (millis() - lastSend >= 1000) {
    lastSend = millis();
    PicoSerial.println("Hello from ESP32-CAM");
    Serial.println("[TX] Hello from ESP32-CAM");
  }

  // --- Receive and echo data from RP2040 ---
  while (PicoSerial.available()) {
    String incoming = PicoSerial.readStringUntil('\n');
    incoming.trim();
    if (incoming.length() > 0) {
      Serial.print("[RX] ");
      Serial.println(incoming);

      // Echo back with a prefix
      PicoSerial.print("ESP32-CAM got: ");
      PicoSerial.println(incoming);
    }
  }
}
