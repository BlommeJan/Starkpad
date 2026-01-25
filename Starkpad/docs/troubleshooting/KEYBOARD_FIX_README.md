# Starkpad Keyboard Strokes Not Working - DIAGNOSIS & FIX

## 🔴 **PROBLEM FOUND**

The **`arduino-router` service** is running and blocking `/dev/ttyHS1`, which prevents Starkpad from sending keyboard strokes to the RP2040!

### What's Happening:

```
arduino-router (PID 3236) → LOCKS /dev/ttyHS1
                           ↓
lvglsim (PID 13530) ────→  ✗ CAN'T WRITE TO SERIAL
                           ↓
                        NO KEYSTROKES!
```

## ✅ **THE FIX** (Choose One Method)

### Method 1: Quick Fix (Run the Script)

```bash
cd /home/arduino/Starkpad
./scripts/fix-keyboard-strokes.sh
```

This script will:
- Stop `arduino-router` service
- Fix `/dev/ttyHS1` permissions
- Check system status
- Optionally disable auto-start

### Method 2: Manual Fix

```bash
# 1. Stop arduino-router
sudo systemctl stop arduino-router

# 2. (Optional) Prevent it from auto-starting
sudo systemctl disable arduino-router

# 3. Verify it's stopped
systemctl status arduino-router

# 4. Check serial port
ls -l /dev/ttyHS1
# Should show: crw-rw-rw- 1 root dialout 239, 1

# 5. If lvglsim is already running, just test it!
# If not, restart it:
cd /home/arduino/Starkpad/lv_port_linux
./build-sdl/bin/lvglsim
```

## 📋 **WHAT WE FOUND**

### Services Running:
- ✓ `lvglsim` (PID 13530) - Your Starkpad UI
- ✓ `starkpad-webui` (Port 80) - Web config interface  
- ✗ `arduino-router` (PID 3236) - **BLOCKING SERIAL PORT!**

### Serial Port Status:
- Device: `/dev/ttyHS1` exists ✓
- Permissions: `crw-rw-rw-` (writable) ✓
- **In Use By**: `arduino-router` ✗

### Architecture (How It Should Work):

```
Linux (lvglsim)
    ↓ writes SHIDP frames
/dev/ttyHS1 (MUST BE FREE!)
    ↓ 115200 baud
MCU Serial1 (passthrough firmware)
    ↓ Pin 1 TX
RP2040 D7 RX
    ↓ USB HID
Your PC Keyboard! ⌨️
```

## 🎯 **WHY THIS HAPPENED**

You mentioned you were "fucking around in configs and autostart." Here's what likely happened:

1. **arduino-router** is enabled in systemd:
   - File: `/etc/systemd/system/arduino-router.service`
   - Status: `enabled` (auto-starts on boot)
   - Started: Jan 23 13:49:14

2. **Starkpad requires exclusive access** to `/dev/ttyHS1`
   - `arduino-router` uses it for RPC communication
   - `lvglsim` uses it for SHIDP (HID) communication
   - **They can't both use it at the same time!**

3. **The fix**: Always stop `arduino-router` before running Starkpad

## 📚 **REFERENCE DOCUMENTATION**

Key files explaining the architecture:
- `docs/architecture/FIXES_APPLIED.md` - SHIDP communication architecture
- `docs/architecture/CODEBASE_INDEX.md` - System overview
- `lv_port_linux/src/starkpad/shidp.c` - Serial communication code
- `docs/protocol/UNO_Q_ECHO_README.md` - MCU passthrough firmware
- `docs/protocol/SHIDP_SPECIFICATION.md` - Complete SHIDP protocol specification

### Important Code References:

**SHIDP Initialization** (`lv_port_linux/src/starkpad/starkpad_app.c:147-150`):
```c
/* Initialize SHIDP direct serial (MCU passthrough to RP2040) */
if (shidp_init(NULL) != 0) {
    fprintf(stderr, "Warning: SHIDP init failed (HID disabled)\n");
    fprintf(stderr, "  Make sure arduino-router is STOPPED:\n");
    fprintf(stderr, "    sudo systemctl stop arduino-router\n");
}
```

**Serial Port Opening** (`lv_port_linux/src/starkpad/shidp.c:102-108`):
```c
/* Open serial port */
serial_fd = serial_open(port);
if (serial_fd < 0) {
    fprintf(stderr, "SHIDP: Failed to open %s\n", port);
    fprintf(stderr, "  Make sure arduino-router service is STOPPED:\n");
    fprintf(stderr, "    sudo systemctl stop arduino-router\n");
    return -1;
}
```

## 🔧 **TESTING THE FIX**

After stopping `arduino-router`:

### Test 1: Manual SHIDP Frame
```bash
cd /home/arduino/Starkpad
sudo python3 send_shidp.py
# Should type 'a' on connected PC
```

### Test 2: Starkpad UI
1. Open or refresh your Starkpad window
2. Click any key button
3. Check if it appears on your connected PC

### Test 3: Check Logs
```bash
# Check SHIDP initialization in running lvglsim
# Look for: "SHIDP: Connected to /dev/ttyHS1"
# NOT: "SHIDP init failed"
```

## 🚀 **PERMANENT SOLUTION OPTIONS**

### Option A: Always Manual (Recommended for Dev)
Every time you want to use Starkpad:
```bash
sudo systemctl stop arduino-router
cd /home/arduino/Starkpad/lv_port_linux
./build-sdl/bin/lvglsim
```

### Option B: Disable arduino-router (If You Don't Need It)
```bash
sudo systemctl disable arduino-router
sudo systemctl stop arduino-router
```

### Option C: Create Startup Script
Add to `/etc/systemd/system/starkpad.service`:
```ini
[Unit]
Description=Starkpad LVGL Application
After=network.target
Conflicts=arduino-router.service

[Service]
Type=simple
User=arduino
ExecStartPre=/bin/systemctl stop arduino-router
ExecStart=/home/arduino/Starkpad/lv_port_linux/build-sdl/bin/lvglsim
Restart=on-failure

[Install]
WantedBy=multi-user.target
```

## ❓ **FAQ**

**Q: Why does arduino-router block Starkpad?**  
A: Both services need exclusive access to `/dev/ttyHS1`. Only one can open it at a time.

**Q: What does arduino-router do?**  
A: It's the Arduino IoT Cloud communication service. Used for RouterBridge RPC protocol.

**Q: Do I need arduino-router?**  
A: Not for Starkpad! Starkpad uses **direct serial SHIDP** instead of RouterBridge.

**Q: Can I run both?**  
A: No. They're mutually exclusive. Choose one:
- `arduino-router` for Arduino Cloud/RPC
- `starkpad` for HID keyboard/mouse

**Q: I disabled arduino-router but keys still don't work!**  
A: Check the firmware:
1. MCU: `uno-q-echo/echobridgetoserial.ino` (passthrough)
2. RP2040: `shidp_receiver/shidp_receiver.ino` (HID receiver)
3. Wiring: MCU Pin 1 TX → RP2040 D7 RX + GND

## 📝 **SYSTEM STATE SUMMARY**

### Before Fix:
```
✗ arduino-router: RUNNING (blocking /dev/ttyHS1)
✓ lvglsim: RUNNING (can't access /dev/ttyHS1)
✗ Keyboard strokes: NOT WORKING
```

### After Fix:
```
✓ arduino-router: STOPPED
✓ lvglsim: RUNNING (exclusive access to /dev/ttyHS1)
✓ Keyboard strokes: WORKING ⌨️✨
```

---

## 🎉 **NEXT STEPS**

1. **Run the fix script**: `./scripts/fix-keyboard-strokes.sh`
2. **Test keyboard**: Click buttons in Starkpad UI
3. **Verify on PC**: Check if keys appear on connected computer
4. **Celebrate**: You should be typing now! 🎊

If it still doesn't work after the fix, check:
- MCU LED blinking when you press keys (data flowing)
- RP2040 Serial Monitor output (frame reception)
- Physical wiring TX→RX connection

---

**Generated**: 2026-01-23 14:02  
**Diagnosed by**: AI Assistant  
**Status**: Solution provided, awaiting user execution
