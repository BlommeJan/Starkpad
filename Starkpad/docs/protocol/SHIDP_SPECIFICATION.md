# SHIDP v1.1 Protocol Specification

**Serial Human Interface Device Protocol** - A lightweight serial protocol for transmitting HID (keyboard, mouse, media) commands over UART.

## Overview

SHIDP is a fixed 8-byte frame protocol designed for reliable transmission of HID commands from a Linux application to a USB HID device (via an intermediate MCU and RP2040). It supports keyboard, mouse, and media control commands with built-in error detection.

## Frame Format

All SHIDP frames are exactly **8 bytes**:

```
[SYNC] [TYPE] [ACTION] [P1] [P2] [P3] [P4] [CHECKSUM]
  0      1      2      3    4    5    6       7
```

### Frame Structure

| Byte | Name     | Description                           | Value Range |
|------|----------|---------------------------------------|-------------|
| 0    | SYNC     | Frame synchronization byte            | Always `0xAA` |
| 1    | TYPE     | Frame type (keyboard/mouse/media)     | `0x01-0x04` |
| 2    | ACTION   | Action type (tap/down/up)             | `0x00-0x02` |
| 3    | P1       | Payload byte 1                       | `0x00-0xFF` |
| 4    | P2       | Payload byte 2                       | `0x00-0xFF` |
| 5    | P3       | Payload byte 3                       | `0x00-0xFF` |
| 6    | P4       | Payload byte 4                       | `0x00-0xFF` |
| 7    | CHECKSUM | XOR checksum of bytes 0-6            | `0x00-0xFF` |

### Checksum Calculation

The checksum is calculated as the **XOR of bytes 0-6**:

```python
checksum = 0
for byte in frame[0:7]:
    checksum ^= byte
frame[7] = checksum
```

**Example:**
```python
frame = [0xAA, 0x01, 0x00, 0x00, 0x04, 0x00, 0x00]
checksum = 0xAA ^ 0x01 ^ 0x00 ^ 0x00 ^ 0x04 ^ 0x00 ^ 0x00
checksum = 0xAF
```

## Frame Types

| Value | Type   | Description                    |
|-------|--------|--------------------------------|
| `0x01` | KEY    | Keyboard key press/release     |
| `0x02` | MOUSE  | Mouse movement/buttons          |
| `0x03` | MEDIA  | Consumer control (media keys)  |
| `0x04` | MACRO  | Marker frame (no HID output)   |

## Action Types

| Value | Action | Description                          |
|-------|--------|--------------------------------------|
| `0x00` | TAP    | Press then immediately release       |
| `0x01` | DOWN   | Press and hold                       |
| `0x02` | UP     | Release previously pressed key/button |

## Keyboard Frames (TYPE=0x01)

Transmit keyboard key presses with optional modifier keys.

### Payload Format

- **P1:** Modifier bitmask (see Modifier Keys below)
- **P2:** USB HID keycode (see HID Keycodes)
- **P3:** Reserved (must be `0x00`)
- **P4:** Reserved (must be `0x00`)

### Modifier Keys (P1 bitmask)

| Bit | Mask | Modifier | Description        |
|-----|------|----------|--------------------|
| 0   | `0x01` | LCTRL  | Left Control       |
| 1   | `0x02` | LSHIFT | Left Shift         |
| 2   | `0x04` | LALT   | Left Alt           |
| 3   | `0x08` | LGUI   | Left GUI (Win/Cmd) |
| 4   | `0x10` | RCTRL  | Right Control      |
| 5   | `0x20` | RSHIFT | Right Shift        |
| 6   | `0x40` | RALT   | Right Alt          |
| 7   | `0x80` | RGUI   | Right GUI          |

### Common HID Keycodes (P2)

| Keycode | Key | Keycode | Key | Keycode | Key |
|---------|-----|---------|-----|---------|-----|
| `0x04` | A | `0x05` | B | `0x06` | C |
| `0x07` | D | `0x08` | E | `0x09` | F |
| `0x0A` | G | `0x0B` | H | `0x0C` | I |
| `0x0D` | J | `0x0E` | K | `0x0F` | L |
| `0x10` | M | `0x11` | N | `0x12` | O |
| `0x13` | P | `0x14` | Q | `0x15` | R |
| `0x16` | S | `0x17` | T | `0x18` | U |
| `0x19` | V | `0x1A` | W | `0x1B` | X |
| `0x1C` | Y | `0x1D` | Z | `0x1E` | 1 |
| `0x1F` | 2 | `0x20` | 3 | `0x21` | 4 |
| `0x22` | 5 | `0x23` | 6 | `0x24` | 7 |
| `0x25` | 8 | `0x26` | 9 | `0x27` | 0 |
| `0x28` | Enter | `0x29` | Esc | `0x2A` | Backspace |
| `0x2B` | Tab | `0x2C` | Space | `0x2D` | - |
| `0x2E` | = | `0x2F` | [ | `0x30` | ] |
| `0x31` | \ | `0x33` | ; | `0x34` | ' |
| `0x35` | ` | `0x36` | , | `0x37` | . |
| `0x38` | / | `0x39` | Caps Lock | `0x3A` | F1 |
| `0x3B` | F2 | `0x3C` | F3 | `0x3D` | F4 |
| `0x3E` | F5 | `0x3F` | F6 | `0x40` | F7 |
| `0x41` | F8 | `0x42` | F9 | `0x43` | F10 |
| `0x44` | F11 | `0x45` | F12 | `0x4C` | Delete |

### Keyboard Frame Examples

**Key 'A' (no modifiers):**
```
AA 01 00 00 04 00 00 AF
│  │  │  │  │  │  │  └─ Checksum
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (keycode: A = 0x04)
│  │  │  └───────────── P1 (modifiers: none = 0x00)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (keyboard = 0x01)
└────────────────────── SYNC (0xAA)
```

**Ctrl+A:**
```
AA 01 00 01 04 00 00 AE
│  │  │  │  │  │  │  └─ Checksum (0xAE)
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (keycode: A = 0x04)
│  │  │  └───────────── P1 (modifiers: LCTRL = 0x01)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (keyboard = 0x01)
└────────────────────── SYNC (0xAA)
```

**Shift+B:**
```
AA 01 00 02 05 00 00 AC
│  │  │  │  │  │  │  └─ Checksum (0xAC)
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (keycode: B = 0x05)
│  │  │  └───────────── P1 (modifiers: LSHIFT = 0x02)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (keyboard = 0x01)
└────────────────────── SYNC (0xAA)
```

**Ctrl+Shift+C:**
```
AA 01 00 03 06 00 00 AB
│  │  │  │  │  │  │  └─ Checksum (0xAB)
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (keycode: C = 0x06)
│  │  │  └───────────── P1 (modifiers: LCTRL|LSHIFT = 0x03)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (keyboard = 0x01)
└────────────────────── SYNC (0xAA)
```

## Mouse Frames (TYPE=0x02)

Transmit mouse movement, scroll wheel, and button states.

### Payload Format

- **P1:** dx (signed int8, X-axis delta: -127 to +127)
- **P2:** dy (signed int8, Y-axis delta: -127 to +127)
- **P3:** wheel (signed int8, scroll wheel delta: -127 to +127)
- **P4:** Button bitmask (see Mouse Buttons below)

### Mouse Buttons (P4 bitmask)

| Bit | Mask | Button  | Description |
|-----|------|---------|-------------|
| 0   | `0x01` | LEFT    | Left mouse button |
| 1   | `0x02` | RIGHT   | Right mouse button |
| 2   | `0x04` | MIDDLE  | Middle mouse button |
| 3   | `0x08` | BACK    | Back button |
| 4   | `0x10` | FORWARD | Forward button |

### Mouse Frame Examples

**Move right 10 pixels:**
```
AA 02 00 0A 00 00 00 A8
│  │  │  │  │  │  │  └─ Checksum (0xA8)
│  │  │  │  │  │  └──── P4 (buttons: none = 0x00)
│  │  │  │  │  └─────── P3 (wheel: 0)
│  │  │  │  └────────── P2 (dy: 0)
│  │  │  └───────────── P1 (dx: +10 = 0x0A)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (mouse = 0x02)
└────────────────────── SYNC (0xAA)
```

**Left click:**
```
AA 02 00 00 00 00 01 A9
│  │  │  │  │  │  │  └─ Checksum (0xA9)
│  │  │  │  │  │  └──── P4 (buttons: LEFT = 0x01)
│  │  │  │  │  └─────── P3 (wheel: 0)
│  │  │  │  └────────── P2 (dy: 0)
│  │  │  └───────────── P1 (dx: 0)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (mouse = 0x02)
└────────────────────── SYNC (0xAA)
```

**Scroll up:**
```
AA 02 00 00 00 01 00 A9
│  │  │  │  │  │  │  └─ Checksum (0xA9)
│  │  │  │  │  │  └──── P4 (buttons: none = 0x00)
│  │  │  │  │  └─────── P3 (wheel: +1 = 0x01)
│  │  │  │  └────────── P2 (dy: 0)
│  │  │  └───────────── P1 (dx: 0)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (mouse = 0x02)
└────────────────────── SYNC (0xAA)
```

**Move diagonally and right-click:**
```
AA 02 00 05 0A 00 02 9C
│  │  │  │  │  │  │  └─ Checksum (0x9C)
│  │  │  │  │  │  └──── P4 (buttons: RIGHT = 0x02)
│  │  │  │  │  └─────── P3 (wheel: 0)
│  │  │  │  └────────── P2 (dy: +10 = 0x0A)
│  │  │  └───────────── P1 (dx: +5 = 0x05)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (mouse = 0x02)
└────────────────────── SYNC (0xAA)
```

## Media Frames (TYPE=0x03)

Transmit consumer control commands (volume, playback, etc.).

### Payload Format

- **P1:** Usage code low byte (little-endian)
- **P2:** Usage code high byte (little-endian)
- **P3:** Reserved (must be `0x00`)
- **P4:** Reserved (must be `0x00`)

The usage code is a 16-bit value stored in little-endian format (low byte first).

### Common Media Usage Codes

| Usage Code | Key        | Description           |
|------------|------------|-----------------------|
| `0x00CD`   | PLAY_PAUSE | Play/Pause toggle     |
| `0x00B7`   | STOP       | Stop playback         |
| `0x00B5`   | NEXT       | Next track            |
| `0x00B6`   | PREV       | Previous track        |
| `0x00E9`   | VOL_UP     | Volume up             |
| `0x00EA`   | VOL_DOWN   | Volume down           |
| `0x00E2`   | MUTE       | Mute toggle           |

### Media Frame Examples

**Volume Up:**
```
AA 03 00 E9 00 00 00 42
│  │  │  │  │  │  │  └─ Checksum (0x42)
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (usage high: 0x00)
│  │  │  └───────────── P1 (usage low: 0xE9 = VOL_UP)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (media = 0x03)
└────────────────────── SYNC (0xAA)
```

**Play/Pause:**
```
AA 03 00 CD 00 00 00 66
│  │  │  │  │  │  │  └─ Checksum (0x66)
│  │  │  │  │  │  └──── P4 (reserved)
│  │  │  │  │  └─────── P3 (reserved)
│  │  │  │  └────────── P2 (usage high: 0x00)
│  │  │  └───────────── P1 (usage low: 0xCD = PLAY_PAUSE)
│  │  └──────────────── ACTION (tap = 0x00)
│  └─────────────────── TYPE (media = 0x03)
└────────────────────── SYNC (0xAA)
```

## Communication Parameters

### Serial Settings

- **Baud Rate:** 115200 (UNO Q MCU) or 460800 (direct Linux)
- **Data Bits:** 8
- **Parity:** None
- **Stop Bits:** 1
- **Flow Control:** None
- **Mode:** Raw binary (no line endings)

### Physical Layer

**UNO Q Architecture:**
```
Linux App (shidp.c)
    ↓ writes raw 8-byte frames
/dev/ttyHS1 (internal UART to MCU)
    ↓ 115200 baud
MCU Serial1 (internal bridge UART)
    ↓ passthrough in loop()
MCU Serial (Pin 1 TX)
    ↓ 115200 baud
RP2040 RX (D7)
    ↓ parse & validate
USB HID → PC
```

## Error Detection

### Checksum Validation

Every frame must have a valid XOR checksum. Receivers should:
1. Calculate expected checksum from bytes 0-6
2. Compare with received checksum (byte 7)
3. Discard frame if checksum mismatch

### Frame Synchronization

- Sync byte (`0xAA`) must be at position 0
- If sync byte is not found, receiver should discard bytes until sync is found
- Frame boundaries are determined by the fixed 8-byte length

## Safety Features

### Watchdog Timer

Receivers should implement an 80ms watchdog timer:
- If no valid frame is received within 80ms, all HID inputs are automatically released
- Prevents "stuck key" situations if the sender crashes or connection is interrupted

### Frame Validation

Receivers should validate:
- ✅ Sync byte is `0xAA`
- ✅ Frame type is valid (`0x01-0x04`)
- ✅ Action type is valid (`0x00-0x02`)
- ✅ Checksum matches calculated value
- ✅ Reserved bytes are `0x00` (where applicable)

## Implementation Reference

### Linux Side (Sender)

**File:** `lv_port_linux/src/starkpad/shidp.c`

**Key Functions:**
- `shidp_init(port)` - Initialize serial connection
- `shidp_send_key_tap(mods, keycode)` - Send keyboard tap
- `shidp_send_mouse(dx, dy, wheel, buttons)` - Send mouse movement
- `shidp_send_media_tap(usage_code)` - Send media key
- `shidp_release_all()` - Release all HID inputs

### RP2040 Side (Receiver)

**File:** `shidp_receiver/shidp_receiver.ino`

**Key Features:**
- Receives frames on Serial1 (D7/RX) at 115200 baud
- Validates checksums
- Converts to USB HID reports via Adafruit TinyUSB
- Implements 80ms watchdog for auto-release

### MCU Bridge (Passthrough)

**File:** `uno-q-echo/echobridgetoserial.ino`

**Function:**
- Simple passthrough: `Serial1` (from Linux) → `Serial` (to RP2040)
- No frame parsing or modification
- Both sides at 115200 baud

## Testing

### Manual Testing with Python

**File:** `send_shidp.py`

```bash
# Send 'a' key
python3 send_shidp.py

# Send Ctrl+A
python3 send_shidp.py AA010001040000AE

# Send left click
python3 send_shidp.py AA020000000001A9
```

### Testing Script

**File:** `scripts/test-shidp-bridge.sh`

Comprehensive test script that validates the entire communication chain.

## Protocol Version

**Current Version:** v1.1

**Changes from v1.0:**
- Added MACRO frame type (`0x04`)
- Standardized baud rate to 115200 for MCU bridge
- Added watchdog timer specification

## References

- **Firmware Documentation:** `docs/protocol/SHIDP_RECEIVER_README.md`
- **Architecture:** `docs/architecture/FIXES_APPLIED.md`
- **Code Reference:** `lv_port_linux/src/starkpad/shidp.h`
- **Quick Reference:** `docs/reference/QUICK_REFERENCE.md`
