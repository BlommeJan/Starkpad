# System Files & Config Index

You asked to look into "the config files, the autostart, the system ctl" - here's everything relevant:

---

## 🔧 SYSTEMD SERVICES (System Control)

### 1. arduino-router.service ⚠️ **THE PROBLEM**
**Location**: `/etc/systemd/system/arduino-router.service`
**Status**: `enabled` (auto-starts on boot), `active (running)` since 13:49:14
**PID**: 3236
**Command**: `/usr/bin/arduino-router --serial-port /dev/ttyHS1 --serial-baudrate 115200`

**Why it's a problem**: Locks `/dev/ttyHS1`, preventing Starkpad from sending keystrokes

**How to manage it**:
```bash
# Check status
systemctl status arduino-router

# Stop it (temporary)
sudo systemctl stop arduino-router

# Disable auto-start (permanent)
sudo systemctl disable arduino-router

# Start it again (if needed)
sudo systemctl start arduino-router

# Check if enabled
systemctl is-enabled arduino-router
```

---

### 2. starkpad-webui.service ✅ OK
**Location**: `/home/arduino/Starkpad/web-server/starkpad-webui.service`
**Status**: Installed in user space
**Port**: 80 (HTTP web config interface)
**PID**: 620
**Command**: `/usr/bin/python3 -m uvicorn server:app --host 0.0.0.0 --port 80`

**What it does**: Provides the web UI for configuring Starkpad (http://starkpad-uno-q.local)

**File contents**:
```ini
[Unit]
Description=StarkPad Web Configuration UI
After=network.target avahi-daemon.service

[Service]
Type=simple
User=arduino
WorkingDirectory=/home/arduino/Starkpad/web-server
ExecStart=/usr/bin/python3 -m uvicorn server:app --host 0.0.0.0 --port 80

# Capabilities for port 80 binding
AmbientCapabilities=CAP_NET_BIND_SERVICE
CapabilityBoundingSet=CAP_NET_BIND_SERVICE

# Permissions
ReadWritePaths=/home/arduino/Starkpad/lv_port_linux/ui-config

[Install]
WantedBy=multi-user.target
```

**How to manage it**:
```bash
# Check status
systemctl status starkpad-webui

# Stop/start
sudo systemctl stop starkpad-webui
sudo systemctl start starkpad-webui

# Enable/disable
sudo systemctl enable starkpad-webui
sudo systemctl disable starkpad-webui
```

---

### 3. starkpad.service (DOESN'T EXIST YET)
**Recommended location**: `/etc/systemd/system/starkpad.service`
**Status**: Not created yet

**Suggested content** (if you want to auto-start Starkpad):
```ini
[Unit]
Description=Starkpad LVGL Application
After=network.target
Conflicts=arduino-router.service

[Service]
Type=simple
User=arduino
WorkingDirectory=/home/arduino/Starkpad/lv_port_linux
ExecStartPre=/bin/systemctl stop arduino-router
ExecStart=/home/arduino/Starkpad/lv_port_linux/build-sdl/bin/lvglsim
Restart=on-failure
RestartSec=5

Environment=DISPLAY=:0
Environment=SDL_VIDEODRIVER=x11

[Install]
WantedBy=graphical.target
```

**To create and enable**:
```bash
sudo nano /etc/systemd/system/starkpad.service
# Paste the content above

sudo systemctl daemon-reload
sudo systemctl enable starkpad.service
sudo systemctl start starkpad.service
```

---

## 📝 CONFIGURATION FILES

### 1. Starkpad UI Config ✅
**Location**: `/home/arduino/Starkpad/lv_port_linux/ui-config/config.json`
**Size**: ~6.5 KB
**Last modified**: (check with `ls -l`)

**What it contains**:
- Theme settings (colors)
- Keyboard settings (language, touchpad side)
- Categories (Design, Development)
- Apps (Figma, Blender, VS Code)
- Button definitions (shortcuts, icons)

**Structure**:
```json
{
  "settings": {
    "theme": { "bg": "#ced1e3", "text_color": "#303450", ... },
    "keyboard": { "language": "en-US", "touchpad_side_left": false }
  },
  "categories": [
    {
      "id": "design",
      "label": "Design",
      "apps": [
        {
          "id": "figma",
          "keys": [ 
            { "name": "Move", "shortcut": { "t": "key", "k": "V" } },
            ...
          ]
        }
      ]
    }
  ]
}
```

**Backup files**:
- `config.json.backup-2026-01-20-11-39-45`
- `config.json.backup-2026-01-20-11-39-48`
- `config.json.backup-2026-01-20-11-39-54`
- `config.json.tmp` (temporary file for atomic writes)

**How it's loaded**: `starkpad_app.c:154`
```c
starkpad_config_load(&g_app.config, "/home/arduino/Starkpad/lv_port_linux/ui-config/config.json");
```

**How to edit**:
1. Via web UI: http://starkpad-uno-q.local
2. Manually: `nano ui-config/config.json`
3. Via web server API: POST `/api/config`

---

### 2. Keyboard Layouts
**Location**: `/home/arduino/Starkpad/lv_port_linux/ui-config/kb-layouts/`

**Files**:
- `en-US.json` - US English layout
- `colemak.json` - Colemak layout
- `nl-BE.json` - Belgian Dutch layout

**Selected via**: `config.json` → `settings.keyboard.language`

**How it's loaded**: `starkpad_app.c:160`
```c
starkpad_keyboard_load(&g_app.keyboard_layout, g_app.config.keyboard.language);
```

---

### 3. Suggestion Dictionary
**Location**: `/home/arduino/Starkpad/lv_port_linux/ui-config/suggestions/base_dict.txt`
**Size**: 47,526 lines (word list for autocomplete)
**Currently open in your editor**: Line 36,150

**How it's loaded**: `starkpad_keyboard_suggest.c`
```c
starkpad_keyboard_suggest_init("jan"); // Loads base_dict.txt
```

---

## 🔌 SERIAL PORT CONFIGURATION

### Device: /dev/ttyHS1
**Type**: Internal UART to MCU
**Permissions**: `crw-rw-rw-` (666) - World writable
**Owner**: `root:dialout`
**Major/Minor**: 239, 1
**Last access**: Jan 23 13:49

**Used by**:
- ❌ `arduino-router` (when running) - **BLOCKS Starkpad**
- ✅ `lvglsim` (when arduino-router is stopped)

**SHIDP Configuration**: `lv_port_linux/src/starkpad/shidp.c`
```c
#define SERIAL_PORT "/dev/ttyHS1"
#define SERIAL_BAUD B115200  // 115200 baud
// Settings: 8N1, raw mode, no flow control
```

---

## 🚀 AUTOSTART CONFIGURATION

### Current Autostart Services:
```bash
# List all enabled services
systemctl list-unit-files --state=enabled

# Relevant ones:
arduino-router.service    enabled   # ⚠️ Auto-starts (PROBLEM)
starkpad-webui.service    enabled   # ✅ Auto-starts (OK)
```

### Where Autostart is Configured:
1. **System level**: `/etc/systemd/system/*.service`
   - `arduino-router.service` → `enabled`
   
2. **User level**: `~/.config/systemd/user/*.service`
   - (none for Starkpad currently)

3. **Desktop autostart**: `~/.config/autostart/*.desktop`
   - (none for Starkpad currently)

### To Change Autostart Behavior:

**Stop arduino-router from auto-starting**:
```bash
sudo systemctl disable arduino-router
```

**Make Starkpad auto-start**:
```bash
# Create service file (see starkpad.service above)
sudo systemctl enable starkpad.service
```

**Auto-start via desktop** (alternative):
```bash
mkdir -p ~/.config/autostart
cat > ~/.config/autostart/starkpad.desktop << 'EOF'
[Desktop Entry]
Type=Application
Name=Starkpad
Exec=/home/arduino/Starkpad/lv_port_linux/build-sdl/bin/lvglsim
Terminal=false
StartupNotify=false
EOF
```

---

## 🛠 SYSTEM CONTROL COMMANDS REFERENCE

### Service Management
```bash
# Check status
systemctl status <service>

# Start/Stop
sudo systemctl start <service>
sudo systemctl stop <service>
sudo systemctl restart <service>

# Enable/Disable (autostart)
sudo systemctl enable <service>
sudo systemctl disable <service>

# Check if enabled
systemctl is-enabled <service>

# Check if running
systemctl is-active <service>

# View logs
journalctl -u <service>
journalctl -u <service> -f  # Follow logs
```

### Process Management
```bash
# List processes
ps aux | grep <name>

# Kill process
kill <PID>
sudo killall <name>

# Check what's using a device
lsof /dev/ttyHS1
fuser /dev/ttyHS1
```

### Permission Management
```bash
# Check permissions
ls -l /dev/ttyHS1

# Change permissions (temporary)
sudo chmod 666 /dev/ttyHS1

# Add user to group (permanent)
sudo usermod -aG dialout arduino
```

---

## 📊 CURRENT SYSTEM STATE

### Services Status:
| Service | Status | PID | Port/Device | Impact |
|---------|--------|-----|-------------|--------|
| arduino-router | ✗ running | 3236 | /dev/ttyHS1 | **BLOCKING** |
| starkpad-webui | ✓ running | 620 | :80 | OK |
| lvglsim | ✓ running | 13530 | (display) | **BLOCKED** |

### Configuration Files:
| File | Status | Last Modified |
|------|--------|---------------|
| ui-config/config.json | ✓ exists | (backup: 2026-01-20) |
| kb-layouts/en-US.json | ✓ exists | - |
| suggestions/base_dict.txt | ✓ exists | (open in editor) |

### Systemd Services:
| Service File | Location | Enabled | Running |
|--------------|----------|---------|---------|
| arduino-router.service | /etc/systemd/system/ | ✓ yes | ✓ yes |
| starkpad-webui.service | user space | ✓ yes | ✓ yes |
| starkpad.service | - | ✗ doesn't exist | ✗ no |

---

## 🎯 WHAT YOU LIKELY CHANGED

Based on your comment "fucking around in configs and autostart", you probably:

### 1. Enabled arduino-router Auto-Start
```bash
# You might have run:
sudo systemctl enable arduino-router

# Or modified:
/etc/systemd/system/arduino-router.service
```

### 2. Modified Starkpad Config
- Edited `ui-config/config.json` (3 backups created on Jan 20)
- Changed theme colors or keyboard settings
- Added/removed buttons

### 3. Possibly Adjusted Permissions
```bash
# You might have run:
sudo chmod 666 /dev/ttyHS1
# or
sudo usermod -aG dialout arduino
```

---

## ✅ TO FIX EVERYTHING

### Quick Fix (Run This):
```bash
cd /home/arduino/Starkpad
./scripts/fix-keyboard-strokes.sh
```

### Manual Fix:
```bash
# 1. Stop arduino-router
sudo systemctl stop arduino-router

# 2. Prevent auto-start (optional but recommended)
sudo systemctl disable arduino-router

# 3. Verify
systemctl status arduino-router  # Should show "inactive (dead)"

# 4. Test keyboard
# Click buttons in lvglsim → should work now!
```

---

## 📚 RELATED DOCUMENTATION

- `docs/troubleshooting/KEYBOARD_FIX_README.md` - Detailed diagnosis and solutions
- `docs/troubleshooting/QUICK_DIAGNOSIS.md` - Quick reference and architecture overview
- `docs/architecture/FIXES_APPLIED.md` - SHIDP communication architecture
- `docs/architecture/CODEBASE_INDEX.md` - Full system index

---

**Generated**: 2026-01-23 14:03  
**System analyzed**: Arduino UNO Q + Starkpad  
**Status**: Ready to fix with `./scripts/fix-keyboard-strokes.sh`
