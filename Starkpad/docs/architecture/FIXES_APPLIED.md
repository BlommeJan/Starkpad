# SHIDP Communication: Direct Serial Solution ✅ WORKING

## The Problem
The original RouterBridge approach failed because:
1. `arduino-bridge` CLI doesn't exist on UNO Q Linux
2. RouterBridge protocol requires msgpack (not installed)
3. Complex socket/RPC communication was unreliable

## The Solution: Raw Serial Passthrough

**Completely bypass RouterBridge** - use raw serial communication:

```
Linux LVGL App (shidp.c)
    │ writes raw 8-byte SHIDP frames via termios
    ▼
/dev/ttyHS1 (internal UART to MCU)
    │
    ▼
MCU Serial1 (internal bridge UART)
    │ simple passthrough in loop()
    ▼
MCU Serial (Pin 1 TX) @ 115200 baud
    │
    ▼
RP2040 RX (D7) @ 115200 baud
    │
    ▼
USB HID → PC (keyboard/mouse/media)
```

## Files Changed

### 1. Linux SHIDP Driver
**`lv_port_linux/src/starkpad/shidp.c`**
- Now uses direct serial via termios (not RouterBridge)
- Opens `/dev/ttyHS1` at 115200 baud, 8N1, raw mode
- Writes raw 8-byte SHIDP frames directly

### 2. MCU Firmware
**`uno-q-echo/echobridgetoserial.ino`**
- Simple passthrough: `Serial1` → `Serial`
- `Serial1` = internal UART from Linux (/dev/ttyHS1)
- `Serial` = physical Pin 0/1 to RP2040
- Both at 115200 baud

### 3. RP2040 Firmware  
**`shidp_receiver/shidp_receiver.ino`**
- Receives SHIDP frames on Serial1 (D7/RX)
- 115200 baud
- Converts to USB HID reports

## Required Setup

### Before running the LVGL app:

```bash
# Stop arduino-router (it locks /dev/ttyHS1)
sudo systemctl stop arduino-router

# Ensure MCU has passthrough firmware uploaded
# Ensure RP2040 has shidp_receiver firmware uploaded
```

### Wiring (MCU to RP2040):
- MCU Pin 1 (TX) → RP2040 D7 (RX)
- MCU GND → RP2040 GND

## Testing

### Manual test with Python script:
```bash
sudo python3 send_shidp.py              # Sends 'a' key
sudo python3 send_shidp.py AA010001040000AE  # Sends Ctrl+A
```

### Test via LVGL app:
1. Stop arduino-router: `sudo systemctl stop arduino-router`
2. Run the LVGL app
3. Click any key on the virtual keyboard
4. Key appears on connected PC!

## Status: ✅ VERIFIED WORKING

Tested and confirmed:
- Serial communication: Linux → MCU → RP2040 ✅
- SHIDP frame parsing on RP2040 ✅
- USB HID output to PC ✅
