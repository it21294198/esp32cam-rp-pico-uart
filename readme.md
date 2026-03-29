##ESP32-CAM UART code using pins 14 and 13 with (Arduino/C++) and RP2040 Pico code (MicroPython)

###Key points:

#### Wiring — cross the TX/RX lines and share GND:

```txt
ESP32-CAM GPIO13 (TX) → Pico GP1 (RX)
ESP32-CAM GPIO14 (RX) ← Pico GP0 (TX)
GND → GND (both boards)
```

```py
# RP2040 Pico — UART0 Communication with ESP32-CAM
# GP0 = TX (→ ESP32-CAM GPIO14 / RX)
# GP1 = RX (← ESP32-CAM GPIO13 / TX)

from machine import UART, Pin
import time

# UART0: GP0=TX, GP1=RX
uart = UART(0, baudrate=115200, tx=Pin(0), rx=Pin(1),
            bits=8, parity=None, stop=1)

print("RP2040 UART ready on GP0(TX) / GP1(RX)")

counter = 0

while True:
    # --- Send a message to ESP32-CAM every second ---
    msg = f"Hello from Pico #{counter}\n"
    uart.write(msg)
    print(f"[TX] {msg.strip()}")
    counter += 1

    # --- Poll for incoming data ---
    deadline = time.ticks_add(time.ticks_ms(), 1000)
    while time.ticks_diff(deadline, time.ticks_ms()) > 0:
        if uart.any():
            line = uart.readline()
            if line:
                try:
                    decoded = line.decode().strip()
                    print(f"[RX] {decoded}")
                except Exception:
                    print(f"[RX raw] {line}")
        time.sleep_ms(10)
```

ESP32 Results
```txt
ESP32-CAM UART init...
UART started on TX=14, RX=13
[TX] Hello from ESP32-CAM
[TX] Hello from ESP32-CAM
[TX] Hello from ESP32-CAM
[TX] Hello from ESP32-CAM
[TX] Hello from ESP32-CAM
[RX] Hello from Pico #0
[TX] Hello from ESP32-CAM
[RX] Hello from Pico #1
[TX] Hello from ESP32-CAM
[RX] Hello from Pico #2
```

RP Pico Results
```txt
MPY: soft reboot
RP2040 UART ready on GP0(TX) / GP1(RX)
[TX] Hello from Pico #0
[RX] ESP32-CAM got: Hello from Pico #0
[RX] Hello from ESP32-CAM
[TX] Hello from Pico #1
[RX] ESP32-CAM got: Hello from Pico #1
[RX] Hello from ESP32-CAM
[TX] Hello from Pico #2
[RX] ESP32-CAM got: Hello from Pico #2
[RX] Hello from ESP
[RX] 32-CAM
[TX] Hello from Pico #3
[RX] ESP32-CAM got: Hello from Pico #3
[RX] Hello from ESP32-CAM
[TX] Hello from Pico #4
```
