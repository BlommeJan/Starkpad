# 🔴 KEYBOARD STROKES NOT WORKING - QUICK DIAGNOSIS

## THE PROBLEM (TL;DR)

**`arduino-router` is running and blocking `/dev/ttyHS1` - STOP IT!**

```bash
sudo systemctl stop arduino-router
```

Then your keyboard will work! ✅

---

## WHAT I FOUND

### 1. System Status
```
✗ arduino-router (PID 3236) → BLOCKING /dev/ttyHS1
✓ lvglsim (PID 13530) → RUNNING but can't send keys
✓ starkpad-webui (Port 80) → Web config interface working
✗ Keyboard strokes → FAILING (serial port locked)
```

### 2. The Root Cause

```
arduino-router ──┐
                 ├──► /dev/ttyHS1 (LOCKED!)
lvglsim ─────────┘    ✗ Permission denied
                      ✗ Can't send SHIDP frames
                      ✗ No keystrokes reach RP2040
```

### 3. Why This Happened

You mentioned you were "fucking around in configs and autostart":
- `arduino-router.service` is **enabled** (auto-starts on boot)  
- Started at: `13:49:14` (before you ran lvglsim)
- Status: `/etc/systemd/system/arduino-router.service` → `enabled`

**The issue**: Starkpad needs EXCLUSIVE access to `/dev/ttyHS1`

---

## THE FIX (3 Options)

### Option 1: Run the Fix Script (EASIEST)
```bash
cd /home/arduino/Starkpad
./scripts/fix-keyboard-strokes.sh
```

### Option 2: Manual Quick Fix
```bash
sudo systemctl stop arduino-router
# Done! Test your keyboard now.
```

### Option 3: Permanent Fix (Disable Auto-Start)
```bash
sudo systemctl stop arduino-router
sudo systemctl disable arduino-router
```

---

## VERIFY THE FIX

```bash
# Check arduino-router is stopped
systemctl status arduino-router
# Should show: "Active: inactive (dead)"

# Test keyboard
cd /home/arduino/Starkpad
sudo python3 send_shidp.py
# Should type 'a' on your PC

# Or just use the Starkpad UI
# Click any key button → should appear on PC
```

---

## ARCHITECTURE (How It Works)

### Current Flow:
```
lvglsim (Linux App)
    │
    ├─► Reads: /home/arduino/Starkpad/lv_port_linux/ui-config/config.json
    │          └─ Button configs (Figma, VS Code, etc.)
    │
    ├─► On Button Click:
    │       starkpad_keyboard.c → execute_action()
    │       starkpad_action.c → execute_key_action()
    │       shidp.c → shidp_send_key_tap()
    │       ↓
    │   /dev/ttyHS1 ←─ MUST BE FREE! (no arduino-router)
    │       ↓
    │   MCU Serial1 (uno-q-echo firmware: passthrough)
    │       ↓
    │   MCU Pin 1 TX → RP2040 D7 RX (wired)
    │       ↓
    │   RP2040 (shidp_receiver firmware)
    │       ↓
    │   USB HID → Your PC ⌨️
```

### What Was Blocking:
```
arduino-router (PID 3236)
    │
    └─► /dev/ttyHS1 (EXCLUSIVE LOCK)
            ↓
        lvglsim → ✗ EBUSY (Device or resource busy)
```

---

## KEY FILES & CODE REFERENCES

### 1. Serial Communication
**File**: `lv_port_linux/src/starkpad/shidp.c`
- Opens `/dev/ttyHS1` at line 102
- Error message at line 105-106:
  ```c
  fprintf(stderr, "SHIDP: Failed to open %s\n", port);
  fprintf(stderr, "  Make sure arduino-router service is STOPPED:\n");
  ```

### 2. App Initialization  
**File**: `lv_port_linux/src/starkpad/starkpad_app.c:147-150`
```c
/* Initialize SHIDP direct serial (MCU passthrough to RP2040) */
if (shidp_init(NULL) != 0) {
    fprintf(stderr, "Warning: SHIDP init failed (HID disabled)\n");
    fprintf(stderr, "  Make sure arduino-router is STOPPED:\n");
}
```

### 3. Button Action Execution
**File**: `lv_port_linux/src/starkpad/starkpad_action.c:301-357`
- `execute_key_action()` → parses key from JSON
- Calls `shidp_send_key_tap(mods, keycode)`

### 4. Config File
**File**: `lv_port_linux/ui-config/config.json`
- Button definitions for Figma, Blender, VS Code, etc.
- Example button:
  ```json
  {
    "name": "Move",
    "icon": "arrow-pointer",
    "shortcut": { "t": "key", "k": "V" }
  }
  ```

### 5. Systemd Services
**arduino-router**: `/etc/systemd/system/arduino-router.service`
- **Problem**: Enabled by default
- **Fix**: Disable or stop before running Starkpad

**starkpad-webui**: `/home/arduino/Starkpad/web-server/starkpad-webui.service`
- Port 80 web config interface
- Status: Running ✓ (not blocking anything)

---

## DOCUMENTATION INDEX

I've analyzed the codebase and created these docs for you:

### New Files Created:
1. **`docs/troubleshooting/KEYBOARD_FIX_README.md`** - Full detailed diagnosis & solutions
2. **`scripts/fix-keyboard-strokes.sh`** - Automated fix script
3. **`docs/troubleshooting/QUICK_DIAGNOSIS.md`** - This file (quick reference)

### Existing Docs (Relevant):
1. **`docs/architecture/FIXES_APPLIED.md`** - SHIDP communication architecture
2. **`docs/architecture/CODEBASE_INDEX.md`** - Full system overview
3. **`docs/architecture/FILE_TREE.md`** - Directory structure
4. **`lv_port_linux/README.md`** - LVGL port documentation
5. **`docs/protocol/UNO_Q_ECHO_README.md`** - MCU firmware docs
6. **`docs/protocol/SHIDP_RECEIVER_README.md`** - RP2040 firmware docs

### System Architecture:
```
/home/arduino/Starkpad/
├── lv_port_linux/              # Main LVGL app
│   ├── src/starkpad/
│   │   ├── shidp.c             # Serial communication (/dev/ttyHS1)
│   │   ├── starkpad_app.c      # App init, config loading
│   │   ├── starkpad_action.c   # Button action execution
│   │   ├── starkpad_keyboard.c # Keyboard event handling
│   │   └── ...
│   ├── ui-config/
│   │   ├── config.json         # UI button configurations
│   │   └── kb-layouts/         # Keyboard layouts (en-US, etc.)
│   └── build-sdl/bin/lvglsim   # The actual binary
│
├── uno-q-echo/
│   └── echobridgetoserial.ino  # MCU passthrough firmware
│
├── shidp_receiver/
│   └── shidp_receiver.ino      # RP2040 HID receiver firmware
│
├── web-server/
│   ├── server.py               # FastAPI web config UI (port 80)
│   └── starkpad-webui.service  # Systemd service for web UI
│
└── docs/                       # Architecture documentation
```

---

## CONTROL FLOW (Button Press to PC Keystroke)

```
1. USER CLICKS BUTTON in lvglsim UI
   ↓
2. starkpad_keyboard.c: starkpad_keyboard_event_cb()
   ↓ Parses button's action JSON
   ↓
3. starkpad_action.c: execute_action()
   ↓ Determines action type (key/text/media)
   ↓
4. execute_key_action()
   ↓ Looks up modifiers (CTRL, ALT) and keycode
   ↓
5. shidp.c: shidp_send_key_tap(mods, keycode)
   ↓ Creates 8-byte SHIDP frame
   ↓ [AA][01][mods][keycode][00][00][00][checksum]
   ↓
6. write(serial_fd, frame, 8) → /dev/ttyHS1
   ↓ ✗ FAILS if arduino-router is using port!
   ↓ ✓ WORKS if arduino-router is stopped
   ↓
7. MCU receives on Serial1 (internal UART)
   ↓ echobridgetoserial.ino: loop()
   ↓ Serial.write(byte) → forwards to Pin 1 TX
   ↓
8. RP2040 receives on Serial1 (D7 RX)
   ↓ shidp_receiver.ino: loop()
   ↓ Validates checksum
   ↓ parse_shidp_frame()
   ↓
9. usb_hid.sendReport(...)
   ↓
10. PC RECEIVES KEYSTROKE ⌨️✨
```

**Point of Failure**: Step 6 - If arduino-router has `/dev/ttyHS1` open, the `write()` call fails with `EBUSY`.

---

## CONFIG FILES YOU MIGHT HAVE MESSED WITH

Based on your comment about "fucking around in configs and autostart":

### Systemd Services:
- `/etc/systemd/system/arduino-router.service` → **Likely culprit!**
- `/etc/systemd/system/starkpad-webui.service` → OK, not blocking
- Possibly created: `/etc/systemd/system/starkpad.service` → (doesn't exist yet)

### Starkpad Config:
- `lv_port_linux/ui-config/config.json` → UI config (doesn't affect serial)
- `lv_port_linux/ui-config/kb-layouts/*.json` → Keyboard layouts (doesn't affect serial)

### Permissions:
- `/dev/ttyHS1` → Currently: `crw-rw-rw-` (666) ✓ Writable by all
- Could have been changed with `chmod` or udev rules

---

## TESTING CHECKLIST

After running the fix:

```bash
# 1. Verify arduino-router is stopped
□ systemctl status arduino-router → "Active: inactive (dead)"

# 2. Verify serial port is accessible
□ ls -l /dev/ttyHS1 → shows crw-rw-rw-

# 3. Test with Python script
□ cd /home/arduino/Starkpad
□ sudo python3 send_shidp.py
□ See 'a' appear on connected PC

# 4. Test with Starkpad UI
□ lvglsim is running
□ Click a button (e.g. "Move" in Figma)
□ Key appears on connected PC

# 5. Check SHIDP initialization
□ Look for log: "SHIDP: Connected to /dev/ttyHS1 at 115200 baud"
□ NOT: "SHIDP: Failed to open /dev/ttyHS1"
```

---

## IF IT STILL DOESN'T WORK

After stopping arduino-router, if keys still don't work:

### 1. Check Firmware
```bash
# MCU (passthrough)
# File: uno-q-echo/echobridgetoserial.ino
# LED should blink when data flows

# RP2040 (HID receiver)
# File: shidp_receiver/shidp_receiver.ino
# Open Serial Monitor → should show frame count
```

### 2. Check Wiring
```
MCU Pin 1 (TX) ──► RP2040 D7 (RX)
MCU GND ──────────► RP2040 GND
```

### 3. Check SHIDP Logs
```bash
# In running lvglsim terminal, look for:
grep -i "shidp" /path/to/log

# Should see:
# SHIDP: Connected to /dev/ttyHS1 at 115200 baud
# execute_action: key=V mods=0x00 keycode=0x19
```

---

## SUMMARY

**Problem**: `arduino-router` running → blocking `/dev/ttyHS1`  
**Solution**: Stop arduino-router → `sudo systemctl stop arduino-router`  
**Result**: Keyboard strokes work again! ⌨️✨

**Quick Fix Command**:
```bash
cd /home/arduino/Starkpad && ./scripts/fix-keyboard-strokes.sh
```

---

**Generated**: 2026-01-23 14:03  
**Status**: Ready to fix!  
**Next Step**: Run `./scripts/fix-keyboard-strokes.sh`
