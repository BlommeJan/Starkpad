# Starkpad Quick Reference Guide

**Last Updated:** 2026-01-18

---

## Table of Contents

1. [Quick Start](#quick-start)
2. [Common Commands](#common-commands)
3. [File Locations](#file-locations)
4. [Troubleshooting](#troubleshooting)
5. [Development Workflow](#development-workflow)
6. [SHIDP Protocol Reference](#shidp-protocol-reference)
7. [Configuration Editing](#configuration-editing)

---

## Quick Start

### Running Starkpad

```bash
# 1. Stop the router service (frees /dev/ttyHS1)
sudo systemctl stop arduino-router

# 2. Navigate to project
cd /home/arduino/Starkpad/lv_port_linux

# 3. Build (if needed)
cmake --build build -j$(nproc)

# 4. Run
sudo ./build/bin/lvglsim
```

### First-Time Build

```bash
cd /home/arduino/Starkpad/lv_port_linux

# Initialize LVGL submodule
git submodule update --init --recursive

# Configure build
cmake -B build -DCONFIG=drm

# Build
cmake --build build -j$(nproc)
```

---

## Common Commands

### Build System

```bash
# Full rebuild
cd /home/arduino/Starkpad/lv_port_linux
rm -rf build
cmake -B build
cmake --build build -j$(nproc)

# Incremental build
cmake --build build -j$(nproc)

# Build with different backend
cmake -B build-sdl -DCONFIG=sdl
cmake --build build-sdl -j$(nproc)
./build-sdl/bin/lvglsim -b sdl
```

### Service Management

```bash
# Stop arduino-router (required before running Starkpad)
sudo systemctl stop arduino-router

# Start arduino-router (after using Starkpad)
sudo systemctl start arduino-router

# Check status
systemctl status arduino-router

# Disable autostart
sudo systemctl disable arduino-router

# Enable autostart
sudo systemctl enable arduino-router
```

### Serial Port

```bash
# Check serial port permissions
ls -l /dev/ttyHS1

# Grant write access (temporary)
sudo chmod 666 /dev/ttyHS1

# Monitor serial output (from another terminal)
sudo cat /dev/ttyHS1 | xxd

# Send test frame
cd /home/arduino/Starkpad
python3 send_shidp.py
```

### Testing

```bash
# Test with Python script (send 'A' key)
python3 send_shidp.py

# Send custom hex frame
python3 send_shidp.py AA010000040000AF

# Run shell test script
./scripts/test-shidp-bridge.sh
```

### Arduino Firmware

```bash
# Upload to RP2040 (via Arduino IDE)
# 1. Open: shidp_receiver/shidp_receiver.ino
# 2. Board: Seeed XIAO RP2040
# 3. USB Stack: Adafruit TinyUSB
# 4. Upload

# Upload to UNO Q MCU (via Arduino IDE or CLI)
# 1. Open: uno-q-echo/echobridgetoserial.ino
# 2. Board: Arduino UNO WiFi Rev2
# 3. Upload
```

---

## File Locations

### Source Code

| Purpose | Location |
|---------|----------|
| Main entry point | `lv_port_linux/src/main.c` |
| Starkpad modules | `lv_port_linux/src/starkpad/` |
| SHIDP driver | `lv_port_linux/src/starkpad/shidp.c` |
| UI configuration | `lv_port_linux/ui-config/config.json` |
| Keyboard layouts | `lv_port_linux/ui-config/kb-layouts/` |

### Firmware

| Device | Location |
|--------|----------|
| RP2040 (USB HID) | `shidp_receiver/shidp_receiver.ino` |
| UNO Q MCU (passthrough) | `uno-q-echo/echobridgetoserial.ino` |

### Build Outputs

| Purpose | Location |
|---------|----------|
| Executable | `lv_port_linux/build/bin/lvglsim` |
| Compilation DB | `lv_port_linux/build/compile_commands.json` |
| Generated config | `lv_port_linux/build/lv_conf.h` |

### Documentation

| Topic | Location |
|-------|----------|
| Codebase index | `docs/architecture/CODEBASE_INDEX.md` |
| File tree | `docs/architecture/FILE_TREE.md` |
| This guide | `docs/reference/QUICK_REFERENCE.md` |
| Architecture | `docs/architecture/FIXES_APPLIED.md` |
| LVGL port info | `lv_port_linux/README.md` |
| RP2040 firmware | `docs/protocol/SHIDP_RECEIVER_README.md` |

---

## Troubleshooting

### "Permission denied" on /dev/ttyHS1

**Cause:** arduino-router service is running or insufficient permissions

**Solution:**
```bash
# Stop the service
sudo systemctl stop arduino-router

# Check permissions
ls -l /dev/ttyHS1

# Grant access if needed
sudo chmod 666 /dev/ttyHS1

# Run with sudo
sudo ./build/bin/lvglsim
```

---

### Keys Not Working on PC

**Symptoms:** Starkpad UI works but no input on PC

**Checklist:**
1. ✅ RP2040 firmware uploaded?
   ```bash
   # Check Arduino IDE: Tools > Board > Seeed XIAO RP2040
   # USB Stack MUST be "Adafruit TinyUSB"
   ```

2. ✅ Wiring correct?
   ```
   UNO Q MCU Pin 1 (TX)  →  RP2040 D7 (RX)
   UNO Q GND             →  RP2040 GND
   ```

3. ✅ RP2040 receiving frames?
   ```bash
   # Open Serial Monitor on RP2040 (115200 baud)
   # Should see: "Frames: X" increasing when you press keys
   ```

4. ✅ MCU passthrough running?
   ```bash
   # Verify uno-q-echo firmware is uploaded to MCU
   ```

---

### Build Errors

#### "lvgl submodule not initialized"

```bash
cd /home/arduino/Starkpad/lv_port_linux
git submodule update --init --recursive
```

#### "Missing libdrm.h" or similar

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install libdrm-dev libevdev-dev

# For SDL backend
sudo apt-get install libsdl2-dev
```

#### "lv_conf.h not found"

```bash
# Reconfigure CMake
cd /home/arduino/Starkpad/lv_port_linux
rm -rf build
cmake -B build
```

---

### RP2040 Not Recognized

**Symptoms:** Can't upload to RP2040

**Solution:**
1. Disconnect USB
2. Hold BOOT button on RP2040
3. While holding, connect USB
4. Release BOOT button
5. RP2040 appears as USB drive
6. Upload via Arduino IDE

---

### Stuck Keys

**Should not happen** due to 80ms watchdog in RP2040 firmware

**If it does:**
1. Unplug RP2040 USB
2. Check Linux app isn't crashed
3. Verify watchdog is enabled in firmware

---

## Touchpad Interaction (New in v2.0)

### How to Use the Touchpad

**Press-and-Hold to Expand (350ms)**
- Press and hold on the touchpad area
- After 350ms, touchpad expands to full size
- Keep your finger down to use it

**OR Tap-to-Expand (Quick)**
- Quick tap (release before 350ms)
- Touchpad expands immediately
- Also performs left-click

**Using the Expanded Touchpad**
- Move finger to control mouse cursor
- Any interaction resets the 3-second timer
- Left-click: Quick tap
- Right-click: Long press (500ms+)

**Auto-Collapse**
- Touchpad stays open for 3 seconds after last interaction
- Each touch, move, or click resets the timer
- No more random collapses!

### Touchpad Constants

Located in `lv_port_linux/src/starkpad/starkpad_touchpad.c`:

```c
#define HOLD_THRESHOLD_MS       350   // Hold time to expand
#define INACTIVITY_COLLAPSE_MS  3000  // Time before auto-collapse
#define ANIM_MS                 200   // Animation duration
#define LONG_PRESS_MS           500   // Long press for right-click
```

**To adjust behavior:**
- Faster expand: Decrease `HOLD_THRESHOLD_MS` (e.g., 250)
- Longer idle time: Increase `INACTIVITY_COLLAPSE_MS` (e.g., 5000)
- Smoother animation: Increase `ANIM_MS` (e.g., 300)

### Touchpad State Machine

```
COLLAPSED → PRESSED_PENDING → EXPANDED_HELD → EXPANDED_IDLE → COLLAPSED
```

See `docs/firmware/TOUCHPAD_BEHAVIOR.md` for complete details.

---

## Development Workflow

### Modifying the UI

```bash
# 1. Edit source files
nano lv_port_linux/src/starkpad/starkpad_keyboard.c

# 2. Rebuild
cd lv_port_linux
cmake --build build -j$(nproc)

# 3. Test (don't forget to stop arduino-router)
sudo systemctl stop arduino-router
sudo ./build/bin/lvglsim
```

### Adding a New Grid Button

```bash
# 1. Edit config
nano lv_port_linux/ui-config/config.json

# 2. Add button definition in "grids" array
{
  "label": "My Button",
  "action": "key",
  "key": "a",
  "modifiers": ["ctrl"]
}

# 3. Run (no rebuild needed, config loaded at runtime)
sudo ./build/bin/lvglsim
```

### Adding a New Keyboard Layout

```bash
# 1. Create new layout file
nano lv_port_linux/ui-config/kb-layouts/my-layout.json

# 2. Copy structure from en-US.json
# 3. Modify key mappings
# 4. Update config.json to reference new layout
# 5. Run and test
```

### Debugging SHIDP Communication

```bash
# Terminal 1: Monitor serial port
sudo cat /dev/ttyHS1 | xxd

# Terminal 2: Send test frame
python3 send_shidp.py AA010000040000AF

# Terminal 3: Monitor RP2040 Serial Monitor
# (Open in Arduino IDE at 115200 baud)
```

### Using GDB for Debugging

```bash
# Build with debug symbols
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)

# Run with GDB
sudo gdb ./build/bin/lvglsim
(gdb) run
```

---

## SHIDP Protocol Reference

### Frame Format (8 bytes)

```
[SYNC] [TYPE] [ACT] [P1] [P2] [P3] [P4] [CS]
  0      1      2    3    4    5    6    7
```

### Frame Types

| Value | Type | Description |
|-------|------|-------------|
| `0x01` | Keyboard | Key press/release |
| `0x02` | Mouse | Mouse movement/buttons |
| `0x03` | Media | Media control keys |

### Actions

| Value | Action | Description |
|-------|--------|-------------|
| `0x00` | Tap | Press and release |
| `0x01` | Down | Press and hold |
| `0x02` | Up | Release |

### Keyboard Frame (TYPE=0x01)

- **P1:** Modifiers (Ctrl=0x01, Shift=0x02, Alt=0x04, GUI=0x08)
- **P2:** HID keycode
- **P3:** Reserved (0)
- **P4:** Reserved (0)

**Examples:**
```bash
# Key 'A'
AA 01 00 00 04 00 00 AF

# Ctrl+A
AA 01 00 01 04 00 00 AE

# Shift+B
AA 01 00 02 05 00 00 AC

# Ctrl+Shift+C
AA 01 00 03 06 00 00 AB
```

### Mouse Frame (TYPE=0x02)

- **P1:** dx (signed int8, -127 to +127)
- **P2:** dy (signed int8)
- **P3:** wheel (signed int8)
- **P4:** buttons (Left=0x01, Right=0x02, Middle=0x04)

**Examples:**
```bash
# Move right 10px
AA 02 00 0A 00 00 00 A8

# Left click
AA 02 00 00 00 00 01 A9

# Scroll up
AA 02 00 00 00 01 00 A9
```

### Media Frame (TYPE=0x03)

- **P1:** Usage code low byte
- **P2:** Usage code high byte
- **P3:** Reserved (0)
- **P4:** Reserved (0)

**Examples:**
```bash
# Volume Up (usage 0x00E9)
AA 03 00 E9 00 00 00 42

# Play/Pause (usage 0x00CD)
AA 03 00 CD 00 00 00 66
```

### Calculating Checksum

```python
# XOR of bytes 0-6
frame = [0xAA, 0x01, 0x00, 0x00, 0x04, 0x00, 0x00]
checksum = 0
for byte in frame:
    checksum ^= byte
# checksum = 0xAF
```

---

## Configuration Editing

### config.json Structure

```json
{
  "grids": [
    {
      "label": "Button Text",
      "action": "key|sequence|media",
      "key": "a",
      "modifiers": ["ctrl", "shift", "alt", "gui"],
      "sequence": [...],
      "media": "volume_up"
    }
  ],
  "keyboard": {
    "layout": "en-US"
  }
}
```

### Action Types

#### Key Action
```json
{
  "label": "Copy",
  "action": "key",
  "key": "c",
  "modifiers": ["ctrl"]
}
```

#### Sequence Action
```json
{
  "label": "Hello",
  "action": "sequence",
  "sequence": [
    {"key": "h"},
    {"key": "e"},
    {"key": "l"},
    {"key": "l"},
    {"key": "o"}
  ]
}
```

#### Media Action
```json
{
  "label": "Vol+",
  "action": "media",
  "media": "volume_up"
}
```

### Available Modifier Keys

- `"ctrl"` - Control key
- `"shift"` - Shift key
- `"alt"` - Alt/Option key
- `"gui"` - Windows/Command key

### Media Control Codes

- `"volume_up"`
- `"volume_down"`
- `"mute"`
- `"play_pause"`
- `"next_track"`
- `"prev_track"`
- `"stop"`

---

## Environment Variables

### LVGL Display

```bash
# Window size (SDL backend)
export LV_SIM_WINDOW_WIDTH=1024
export LV_SIM_WINDOW_HEIGHT=600

# DRM card
export LV_LINUX_DRM_CARD=/dev/dri/card0

# Framebuffer device
export LV_LINUX_FBDEV_DEVICE=/dev/fb0
```

### Input Devices

```bash
# Override input device
export LV_LINUX_EVDEV_POINTER_DEVICE=/dev/input/event0
```

---

## Useful One-Liners

```bash
# Count lines of Starkpad code
wc -l lv_port_linux/src/starkpad/*.{c,h}

# Find all SHIDP protocol calls
grep -r "shidp_send" lv_port_linux/src/

# Monitor serial with timestamps
sudo stdbuf -oL cat /dev/ttyHS1 | xxd | ts

# Check what's using the serial port
sudo lsof /dev/ttyHS1

# Kill stuck process on serial port
sudo fuser -k /dev/ttyHS1

# Live log compilation
cmake --build build -j$(nproc) 2>&1 | tee build.log

# Generate compile_commands.json for IDE
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# Find large files in build directory
du -sh build/* | sort -h | tail -20
```

---

## IDE Integration

### VSCode

```bash
# Link compile_commands.json for C/C++ extension
ln -s build/compile_commands.json .

# Install extensions
code --install-extension ms-vscode.cpptools
code --install-extension twxs.cmake
```

### Vim/Neovim

```bash
# YCM configuration
# compile_commands.json is auto-detected

# coc-clangd configuration
ln -s build/compile_commands.json .
```

---

## Performance Tips

### Build Speed

```bash
# Use all CPU cores
cmake --build build -j$(nproc)

# Use ccache (if installed)
export CMAKE_C_COMPILER_LAUNCHER=ccache
export CMAKE_CXX_COMPILER_LAUNCHER=ccache
```

### Runtime Performance

```bash
# Run with DRM backend (most efficient)
./build/bin/lvglsim -b drm

# Disable debug output
export LV_LOG_LEVEL=WARN
```

---

## Backup and Restore

### Before Major Changes

```bash
# Backup source
tar -czf starkpad-backup-$(date +%Y%m%d).tar.gz \
  lv_port_linux/src/starkpad/ \
  lv_port_linux/ui-config/ \
  send_shidp.py

# Backup config only
cp lv_port_linux/ui-config/config.json \
   lv_port_linux/ui-config/config.json.backup
```

### Restore

```bash
# Restore from backup
tar -xzf starkpad-backup-20260118.tar.gz

# Restore config
cp lv_port_linux/ui-config/config.json.backup \
   lv_port_linux/ui-config/config.json
```

---

## Hardware Setup Checklist

### Initial Setup

- [ ] Arduino UNO Q with Linux installed
- [ ] Seeed XIAO RP2040 board
- [ ] USB cable for RP2040
- [ ] 2 jumper wires (TX→RX, GND→GND)
- [ ] Arduino IDE installed
- [ ] RP2040 board support installed
- [ ] TinyUSB stack selected

### Wiring Verification

```
✓ UNO Q MCU Pin 1 (TX)  →  RP2040 D7 (RX)
✓ UNO Q GND             →  RP2040 GND
✓ RP2040 USB            →  PC USB port
✓ Wires < 10cm length
```

### Firmware Verification

```bash
# RP2040: Open Serial Monitor @ 115200
# Should see: "SHIDP Receiver v1.1 Ready"

# Test frame:
python3 send_shidp.py
# Should see: "Frames: 1"
```

---

**For detailed information, see:**
- `docs/architecture/CODEBASE_INDEX.md` - Complete codebase overview
- `docs/architecture/FILE_TREE.md` - Detailed file structure
- `docs/architecture/FIXES_APPLIED.md` - Architecture and solutions
- `lv_port_linux/README.md` - LVGL port documentation
- `docs/protocol/SHIDP_RECEIVER_README.md` - RP2040 firmware documentation
- `docs/protocol/SHIDP_SPECIFICATION.md` - Complete SHIDP protocol specification
