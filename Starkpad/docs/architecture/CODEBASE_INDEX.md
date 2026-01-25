# Starkpad Codebase Index

**Generated:** 2026-01-18  
**Total Size:** ~420 MB (primarily build artifacts and dependencies)  
**Primary Language:** C (LVGL), Python (utilities), C++ (Arduino)

---

## Project Overview

**Starkpad** is a Linux-based virtual keyboard/touchpad application built with LVGL (Light and Versatile Graphics Library). It runs on Arduino UNO Q hardware and communicates with a Seeed XIAO RP2040 to provide USB HID functionality (keyboard, mouse, media controls).

### Architecture

```
┌─────────────────────────────────────────┐
│  Linux (Arduino UNO Q)                  │
│  ┌───────────────────────────────────┐  │
│  │ Starkpad LVGL Application         │  │
│  │ - Virtual Keyboard UI             │  │
│  │ - Touchpad UI                     │  │
│  │ - Grid UI for macros              │  │
│  └─────────────┬─────────────────────┘  │
│                │ SHIDP Protocol          │
│                ▼                         │
│         /dev/ttyHS1 (UART)              │
└─────────────────┬───────────────────────┘
                  │ Raw Serial @ 115200
┌─────────────────▼───────────────────────┐
│  Arduino UNO Q MCU                      │
│  - Serial Passthrough                   │
│  - Serial1 (UART) → Serial (Pin 0/1)    │
└─────────────────┬───────────────────────┘
                  │ TX Pin 1
┌─────────────────▼───────────────────────┐
│  Seeed XIAO RP2040                      │
│  - SHIDP Frame Parser                   │
│  - USB HID Device (Keyboard/Mouse)      │
│  - RX on D7 (GPIO1)                     │
└─────────────────┬───────────────────────┘
                  │ USB Cable
┌─────────────────▼───────────────────────┐
│  Host PC                                │
│  - Receives keyboard/mouse input        │
└─────────────────────────────────────────┘
```

---

## Directory Structure

```
/home/arduino/Starkpad/
├── lv_port_linux/              # Main LVGL Linux port (420 MB)
│   ├── src/                    # Application source code
│   │   ├── main.c              # Entry point
│   │   ├── starkpad/           # Starkpad application modules (~4,283 LOC)
│   │   └── lib/                # Display/input backends
│   ├── ui-config/              # UI configuration files
│   │   ├── config.json         # Main UI configuration
│   │   └── kb-layouts/         # Keyboard layout definitions
│   ├── assets/                 # Images and resources
│   ├── lvgl/                   # LVGL library (submodule)
│   ├── build/                  # CMake build directory
│   ├── build-check/            # Build artifacts
│   ├── build-sdl/              # SDL build artifacts
│   ├── configs/                # Driver configuration presets
│   ├── boards/                 # Board-specific configs
│   └── CMakeLists.txt          # Build configuration
│
├── shidp_receiver/             # RP2040 USB HID receiver firmware
│   ├── shidp_receiver.ino      # Arduino sketch
│   └── README.md               # Documentation
│
├── uno-q-echo/                 # UNO Q MCU passthrough firmware
│   ├── echobridgetoserial.ino  # Serial bridge sketch
│   └── README.md               # Documentation
│
├── send_shidp.py               # Python testing utility (105 lines)
├── test-shidp-bridge.sh        # Shell testing script
├── build.sh                    # Build script
└── docs/architecture/FIXES_APPLIED.md  # Architecture documentation
```

---

## Core Components

### 1. Starkpad LVGL Application (`lv_port_linux/src/starkpad/`)

**Total Lines:** 4,283 LOC (C source + headers)

#### Module Breakdown

| Module | Files | Purpose |
|--------|-------|---------|
| **Main UI** | `starkpad_ui.c/h` | Root UI container, screen management |
| **Keyboard** | `starkpad_keyboard.c/h` | Virtual keyboard widget |
| **Touchpad** | `starkpad_touchpad.c/h` | Mouse/touchpad widget |
| **Grid** | `starkpad_grid.c/h` | Customizable button grid (macros) |
| **Topbar** | `starkpad_topbar.c/h` | Status bar with tabs |
| **Sidebar** | `starkpad_sidebar.c/h` | Navigation menu |
| **Actions** | `starkpad_action.c/h` | Action handlers (key press, macros) |
| **Config** | `starkpad_config.c/h` | JSON config loader |
| **Theme** | `starkpad_theme.c/h` | Custom dark theme |
| **App Management** | `starkpad_app.c/h` | Application lifecycle |
| **SHIDP Driver** | `shidp.c/h` | Serial HID protocol implementation |
| **HID Keycodes** | `hid_keycodes.c/h` | USB HID keycode mappings |
| **Utilities** | `util.c/h` | Helper functions |

#### Key Features

- **Multiple Layouts:** Switch between keyboard, touchpad, and custom grids
- **Configurable:** JSON-based configuration for layouts and actions
- **Themeable:** Custom dark theme with consistent styling
- **Direct Serial:** Uses raw termios for `/dev/ttyHS1` communication
- **Modifier Keys:** Supports Ctrl, Shift, Alt, GUI modifiers
- **Macro Support:** Grid buttons can trigger key combinations

### 2. SHIDP Protocol (`shidp.c/h`)

**Serial Human Interface Device Protocol v1.1**

#### Frame Format (8 bytes)

| Byte | Name | Description |
|------|------|-------------|
| 0 | SYNC | Always `0xAA` |
| 1 | TYPE | `0x01`=Key, `0x02`=Mouse, `0x03`=Media |
| 2 | ACTION | `0x00`=Tap, `0x01`=Down, `0x02`=Up |
| 3 | P1 | Payload byte 1 |
| 4 | P2 | Payload byte 2 |
| 5 | P3 | Payload byte 3 |
| 6 | P4 | Payload byte 4 |
| 7 | CHECKSUM | XOR of bytes 0-6 |

#### Implementation

- **Linux Side:** `lv_port_linux/src/starkpad/shidp.c`
  - Opens `/dev/ttyHS1` at 115200 baud
  - 8N1, raw mode, no echo
  - Direct `write()` calls for frame transmission

- **RP2040 Side:** `shidp_receiver/shidp_receiver.ino`
  - Listens on Serial1 (D7/RX) at 115200 baud
  - Validates checksums
  - Converts to USB HID reports
  - 80ms watchdog for auto-key-release

### 3. Arduino Firmware

#### UNO Q MCU Passthrough (`uno-q-echo/`)

```cpp
// Simple Serial Bridge
void loop() {
  // Linux → RP2040
  if (Serial1.available()) {
    Serial.write(Serial1.read());
  }
}
```

- **Serial1:** Internal UART from Linux (`/dev/ttyHS1`)
- **Serial:** Physical pins 0/1 to RP2040
- **Baud:** 115200

#### RP2040 HID Receiver (`shidp_receiver/`)

- **Platform:** Seeed XIAO RP2040
- **USB Stack:** Adafruit TinyUSB
- **Features:**
  - Keyboard HID (full 6-key rollover)
  - Mouse HID (relative movement, 3 buttons, wheel)
  - Consumer Control (media keys)
  - Watchdog timer for safety

### 4. Configuration System (`ui-config/`)

#### Main Config (`config.json`)

230 lines of JSON defining:
- Grid button layouts
- Action mappings
- Key combinations
- Keyboard layouts

#### Keyboard Layouts (`kb-layouts/`)

- `en-US.json` - US English QWERTY
- `colemak.json` - Colemak layout
- `nl-BE.json` - Belgian Dutch

### 5. LVGL Library (`lv_port_linux/lvgl/`)

**Submodule:** Official LVGL repository

Features used:
- Widget system (buttons, labels, containers)
- Event handling
- Style system
- Grid layout
- Display drivers (DRM, fbdev, SDL)
- Input drivers (evdev)

---

## Build System

### CMake Configuration

**Primary File:** `lv_port_linux/CMakeLists.txt`

**Build Variants:**
- `build/` - Production build
- `build-check/` - Debug/testing build
- `build-sdl/` - SDL backend build

### Build Commands

```bash
# Configure
cmake -B build -DCONFIG=drm

# Build
cmake --build build -j$(nproc)

# Run
./build/bin/lvglsim
```

### Dependencies

- LVGL (submodule)
- libdrm (DRM backend)
- libevdev (input)
- SDL2 (simulator backend)
- cJSON (embedded in `src/lib/`)

---

## Testing Utilities

### Python Test Script (`send_shidp.py`)

**Purpose:** Send raw SHIDP frames directly to `/dev/ttyHS1` for testing

**Usage:**
```bash
# Send test 'A' key
python3 send_shidp.py

# Send custom hex frame
python3 send_shidp.py AA010000040000AF
```

**Features:**
- Checks if `arduino-router` service is stopped
- Validates serial port permissions
- Calculates checksums automatically
- Includes example frames in comments

### Shell Test Script (`test-shidp-bridge.sh`)

**Purpose:** Test serial communication chain

---

## Hardware Requirements

### Arduino UNO Q
- **OS:** Linux (custom Yocto image)
- **Serial Port:** `/dev/ttyHS1` (internal UART to MCU)
- **Permissions:** Must stop `arduino-router` service first

### MCU (ATmega4809)
- **Firmware:** `uno-q-echo/echobridgetoserial.ino`
- **Function:** Serial passthrough (Serial1 ↔ Serial)
- **Baud:** 115200

### Seeed XIAO RP2040
- **Firmware:** `shidp_receiver/shidp_receiver.ino`
- **USB:** TinyUSB stack for HID
- **Serial:** Serial1 on D7 (GPIO1)
- **Baud:** 115200

### Wiring
```
UNO Q MCU Pin 1 (TX)  →  RP2040 D7 (RX)
UNO Q GND             →  RP2040 GND
```

---

## Key Workflows

### 1. Building and Running Starkpad

```bash
cd /home/arduino/Starkpad/lv_port_linux

# Stop the router service (releases /dev/ttyHS1)
sudo systemctl stop arduino-router

# Build
./build.sh
# or
cmake --build build -j$(nproc)

# Run
sudo ./build/bin/lvglsim
```

### 2. Uploading RP2040 Firmware

```bash
# Open in Arduino IDE
# File: shidp_receiver/shidp_receiver.ino

# Settings:
# - Board: Seeed XIAO RP2040
# - USB Stack: Adafruit TinyUSB
# - Port: (auto-detected)

# Upload (hold BOOT button if needed)
```

### 3. Uploading MCU Firmware

```bash
# Open in Arduino IDE
# File: uno-q-echo/echobridgetoserial.ino

# Settings:
# - Board: Arduino UNO WiFi Rev2
# - Port: (auto-detected via arduino-cli)

# Upload
```

### 4. Modifying UI Configuration

```bash
# Edit config
nano lv_port_linux/ui-config/config.json

# Rebuild and run (config is loaded at runtime)
./build/bin/lvglsim
```

---

## Documentation Files

| File | Description |
|------|-------------|
| `docs/architecture/FIXES_APPLIED.md` | Architecture and communication solution |
| `lv_port_linux/README.md` | LVGL port documentation |
| `docs/protocol/SHIDP_RECEIVER_README.md` | RP2040 firmware documentation |
| `docs/protocol/UNO_Q_ECHO_README.md` | MCU passthrough documentation |
| `docs/protocol/SHIDP_SPECIFICATION.md` | Complete SHIDP protocol specification |

---

## Development Notes

### Important Considerations

1. **Serial Port Access:** Always stop `arduino-router` before running Starkpad
   ```bash
   sudo systemctl stop arduino-router
   ```

2. **Permissions:** `/dev/ttyHS1` requires write access
   ```bash
   sudo chmod 666 /dev/ttyHS1
   ```

3. **Baud Rate:** Fixed at 115200 across all serial links

4. **No RouterBridge:** Previous attempts to use RouterBridge/msgpack failed. Current solution uses direct serial communication.

5. **Safety:** RP2040 watchdog auto-releases keys after 80ms of no frames

### Common Issues

**"Permission denied" on /dev/ttyHS1**
- Stop `arduino-router` service
- Check permissions: `ls -l /dev/ttyHS1`

**Keys not appearing on PC**
- Check wiring (TX→RX, GND→GND)
- Verify RP2040 firmware is uploaded
- Open Serial Monitor on RP2040 to see frame count
- Verify baud rate matches (115200)

**Build errors**
- Ensure LVGL submodule is initialized
- Install dependencies (see `lv_port_linux/README.md`)
- Check `lv_conf.defaults` for driver settings

---

## File Statistics

### Source Code Distribution

| Category | Files | Lines (approx) |
|----------|-------|----------------|
| Starkpad C | 26 files | 4,283 |
| Python | 1 file | 105 |
| Arduino | 2 files | ~300 |
| JSON Config | 4 files | ~350 |
| Documentation | 5 MD files | ~500 |

### Asset Files

| Type | Count | Location |
|------|-------|----------|
| PNG Images | 1,042+ | `lv_port_linux/assets/` |
| JSON Configs | 32 | Various |
| Build Artifacts | 1000+ | `build*/` directories |

---

## Version Control

**Git Status:** Not initialized as a git repository

**Dependencies:**
- LVGL: Submodule at `lv_port_linux/lvgl/`

**Suggested .gitignore:**
```gitignore
build/
build-*/
*.o
*.d
*.a
*.so
.venv/
__pycache__/
compile_commands.json
```

---

## Future Enhancements

Based on the codebase structure:

1. **Additional Keyboard Layouts** - More JSON layouts in `ui-config/kb-layouts/`
2. **Macro Library** - Pre-defined macro sets in `config.json`
3. **Gesture Support** - Touchpad gesture recognition
4. **Wireless** - Bluetooth HID instead of wired serial
5. **Multi-device** - Support multiple HID devices simultaneously

---

## Contact and License

**Project:** Starkpad  
**Platform:** Arduino UNO Q + Seeed XIAO RP2040  
**License:** See `lv_port_linux/LICENSE`

---

*This index was automatically generated. For the most up-to-date information, refer to individual README files and source code documentation.*
