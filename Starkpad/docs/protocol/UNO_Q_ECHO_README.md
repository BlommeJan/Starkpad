# UNO Q SHIDP Bridge Firmware

This firmware runs on the Arduino UNO Q's MCU and bridges SHIDP frames from Linux to the Seeed XIAO RP2040.

## Overview

```
Linux App (LVGL)
    │
    ▼ RouterBridge
UNO Q MCU (this firmware)
    │
    ▼ SoftwareSerial TX (Pin 1) @ 115200 baud
Seeed XIAO RP2040 RX (D7)
    │
    ▼ USB HID → Your PC
```

## How It Works

1. Linux sends hex-encoded SHIDP frames via RouterBridge
2. MCU's `shidp_frame()` callback receives the hex string
3. MCU decodes hex to 8 binary bytes
4. MCU sends raw bytes to Pin 1 TX via SoftwareSerial @ 115200 baud
5. RP2040 receives bytes, validates checksum, outputs USB HID

## Wiring

```
Arduino UNO Q          Seeed XIAO RP2040
─────────────          ─────────────────
TX (Pin 1)  ────────►  D7 (RX / GPIO1)
GND         ────────►  GND
```

## Upload Instructions

1. Open `echobridgetoserial.ino` in Arduino IDE
2. Select board: **Arduino UNO R4 WiFi** (or UNO Q equivalent)
3. Click Upload

## Testing

From Linux on the UNO Q:

```bash
# Test echo (should blink MCU LED 3 times)
arduino-bridge notify echo "test"

# Send key 'A' (should type 'a' on PC)
arduino-bridge notify shidp "AA010000040000AF"
```

## Why 115200 baud?

- RouterBridge uses Serial1 internally
- We use SoftwareSerial for Pin 1 TX
- SoftwareSerial can't reliably handle 460800 baud
- 115200 is rock-solid and still < 1ms latency per key
