from machine import UART, Pin
import ujson
import time

# GP0 = TX  →  ESP32-CAM GPIO14 (RX)
# GP1 = RX  ←  ESP32-CAM GPIO13 (TX)
# (Confirmed from working old code: ESP32 TX=13, RX=14)
uart = UART(0, baudrate=115200, tx=Pin(0), rx=Pin(1),
            bits=8, parity=None, stop=1,
            timeout=100, timeout_char=100)

print("Pico ready — TX=GP0, RX=GP1")

RESP_TIMEOUT_MS = 6000
MAX_REQ_RETRIES = 3
REQ_RETRY_DELAY = 500


def send_ack(ok: int):
    """Send ACK immediately — always call BEFORE any sleep()."""
    uart.write(ujson.dumps({"ok": ok}) + "\n")
    print(f"[ACK] ok={ok}")


def flush_uart():
    """Drain stale bytes from RX buffer before sending a new request."""
    discarded = 0
    while uart.any():
        uart.read(uart.any())
        discarded += 1
    if discarded:
        print(f"[FLUSH] Cleared {discarded} stale read(s)")


def request_data() -> str | None:
    """
    Send {"req":1} and wait for {"status":...} from ESP32.
    Retries up to MAX_REQ_RETRIES times.
    Returns raw JSON string on success, None on failure.
    """
    for attempt in range(1, MAX_REQ_RETRIES + 1):
        print(f"[REQ] Attempt {attempt}/{MAX_REQ_RETRIES}")
        flush_uart()

        uart.write(ujson.dumps({"req": 1}) + "\n")

        deadline = time.ticks_add(time.ticks_ms(), RESP_TIMEOUT_MS)

        while time.ticks_diff(deadline, time.ticks_ms()) > 0:
            if uart.any():
                line = uart.readline()
                if not line:
                    continue
                json_str = line.decode().strip()
                if not json_str:
                    continue

                print(f"[REQ] Received: '{json_str}'")

                if "status" in json_str:
                    return json_str          # success

                if "ping" in json_str:
                    print("[REQ] Ping from ESP32 — ignoring")
                    continue

                print(f"[REQ] Unexpected: '{json_str}'")

            time.sleep_ms(10)

        print(f"[REQ] Timeout on attempt {attempt}")
        if attempt < MAX_REQ_RETRIES:
            time.sleep_ms(REQ_RETRY_DELAY)

    print("[REQ] FAILED — no response after all retries")
    return None


# Give ESP32 time to finish setup()
time.sleep_ms(500)

# ── Main loop ─────────────────────────────────────────────────────────────────
while True:
    raw = request_data()

    if raw is None:
        print("[WARN] No data from ESP32. Retrying in 2 s...")
        time.sleep(2)
        continue

    try:
        data = ujson.loads(raw)
    except Exception as e:
        print(f"[JSON] Parse error: {e}  raw='{raw}'")
        send_ack(0)
        time.sleep_ms(500)
        continue

    print("[DICT]", data)
    status = data.get("status", -1)

    if status == 0:
        print("Idle")
        send_ack(1)           # ACK before any sleep
        time.sleep_ms(1000)

    elif status == 1:
        print("Working")
        for i, item in enumerate(data.get("codes", [])):
            print(f"  Code {i}: X={item.get('x',0)} Y={item.get('y',0)} OK={item.get('ok',0)}")
        send_ack(1)           # ACK before long sleep
        time.sleep(3)

    else:
        print(f"[WARN] Unknown status {status}")
        send_ack(1)

    time.sleep_ms(10)
