# SHIDP Receiver Firmware

Serial Human Interface Device Protocol (SHIDP) v1.1 receiver for Seeed XIAO RP2040.

## Overview

This firmware receives SHIDP frames over UART from the Arduino UNO Q and converts them to USB HID reports (keyboard, mouse, consumer control) that appear as a standard USB input device to the host PC.

## Hardware Requirements

- Seeed Studio XIAO RP2040
- Arduino UNO Q (sender)
- 2 jumper wires

## Wiring

```
Arduino UNO Q          Seeed XIAO RP2040
─────────────          ─────────────────
TX (Pin 1)  ────────►  D7 (RX / GPIO1)
GND         ────────►  GND
```

**Important Notes:**
- The UNO Q headers operate at 3.3V, which is compatible with the RP2040
- Keep wires short (<10cm) for reliable 115200 baud communication
- The RP2040's USB connects to your PC
- Baud rate is 115200 (limited by SoftwareSerial on UNO Q MCU)

## Arduino IDE Setup

1. **Install the RP2040 board support:**
   - Open Arduino IDE
   - Go to File → Preferences
   - Add to "Additional Board Manager URLs":
     ```
     https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
     ```
   - Go to Tools → Board → Boards Manager
   - Search for "RP2040" and install "Raspberry Pi Pico/RP2040"

2. **Select the board:**
   - Tools → Board → Raspberry Pi RP2040 Boards → Seeed XIAO RP2040

3. **Configure USB Stack:**
   - Tools → USB Stack → Adafruit TinyUSB

4. **Upload:**
   - Connect the XIAO RP2040 via USB while holding the BOOT button
   - Select the correct port
   - Click Upload

## Protocol Specification

SHIDP uses fixed 8-byte frames:

| Byte | Name     | Description                           |
|------|----------|---------------------------------------|
| 0    | SYNC     | Always 0xAA                          |
| 1    | TYPE     | 0x01=Key, 0x02=Mouse, 0x03=Media     |
| 2    | ACTION   | 0x00=Tap, 0x01=Down, 0x02=Up         |
| 3    | P1       | Payload byte 1                       |
| 4    | P2       | Payload byte 2                       |
| 5    | P3       | Payload byte 3                       |
| 6    | P4       | Payload byte 4                       |
| 7    | CHECKSUM | XOR of bytes 0-6                     |

### Keyboard Frames (TYPE=0x01)
- P1: Modifier bitmask (Ctrl=0x01, Shift=0x02, Alt=0x04, GUI=0x08)
- P2: HID keycode
- P3, P4: Reserved (0)

### Mouse Frames (TYPE=0x02)
- P1: dx (signed int8, -127 to +127)
- P2: dy (signed int8)
- P3: wheel (signed int8)
- P4: button bitmask (Left=0x01, Right=0x02, Middle=0x04)

### Media Frames (TYPE=0x03)
- P1: Usage code low byte
- P2: Usage code high byte
- P3, P4: Reserved (0)

## Safety Features

### Watchdog Auto-Release
If no valid frame is received within 80ms, all keys and buttons are automatically released. This prevents "stuck key" situations if the sender crashes or the connection is interrupted.

### Checksum Validation
Invalid frames are silently discarded. Only frames with correct XOR checksums trigger HID output.

## Debugging

Connect the RP2040 to your PC and open the Serial Monitor at 115200 baud to see:
- Initialization status
- Frame statistics (received count, invalid count)

## Troubleshooting

**No HID output:**
- Check wiring (TX→RX, GND→GND)
- Verify baud rate matches (460800)
- Open Serial Monitor to see frame statistics
- Ensure USB Stack is set to "Adafruit TinyUSB"
- The built-in LED turns on when frames are received

**Intermittent operation:**
- Use shorter wires
- Check for loose connections
- Verify the UNO Q sender is running SHIDP

**Keys getting stuck:**
- This should be impossible due to the 80ms watchdog
- If it happens, unplug the RP2040 USB briefly

## License

Part of the Starkpad project.
