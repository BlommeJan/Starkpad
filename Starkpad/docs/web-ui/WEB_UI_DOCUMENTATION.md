# StarkPad Web Configuration UI - Complete Documentation

Modern, Stream Deck-style web interface for configuring StarkPad keyboard layouts, macro keys, and appearance settings.

---

## Table of Contents

1. [Features](#features)
2. [Installation](#installation)
3. [Authentication](#authentication)
4. [Usage](#usage)
5. [API Endpoints](#api-endpoints)
6. [File Structure](#file-structure)
7. [Configuration Files](#configuration-files)
8. [Service Management](#service-management)
9. [Development](#development)
10. [Troubleshooting](#troubleshooting)
11. [Architecture](#architecture)
12. [Security](#security)
13. [Tech Stack](#tech-stack)

---

## Features

- **🎨 Stream Deck Style UI**: Visual grid interface matching the on-device layout
- **🔐 Password Protected**: HTTP Basic Auth for network safety (.env configured)
- **🎙️ Key Recording**: Press actual keys to configure - no keycode lookup needed!
- **📱 Fully Responsive**: Fixed 5×12 grid on desktop, 6×10 on mobile
- **➕ Create Anything**: Add categories, apps, and keys with intuitive "+" buttons
- **🗑️ Delete Keys**: Remove keys with confirmation dialog
- **🖼️ Icon Management**: Browse and select from 2,500+ icons with search
- **🎯 Simple Macros**: Create multi-action sequences for any key
- **🎨 Theme Customization**: Live preview with color pickers
- **📊 Live Status**: Real-time "Applied" vs "Needs reboot" indication
- **💾 Atomic Saves**: Safe updates with automatic timestamped backups
- **📱 Mobile Optimized**: Touch-friendly with bottom sheet editor

---

## Installation

### Prerequisites

- Arduino UNO Q with Linux (Yocto)
- Python 3.13
- Internet connection (for initial setup)
- SSH access to device

### Installation Steps

#### 1. Configure Authentication (IMPORTANT!)

Set a secure password before installing:

```bash
cd /home/arduino/Starkpad/web-server
nano .env
```

Change the password from default:
```
WEB_UI_USERNAME=admin
WEB_UI_PASSWORD=your-secure-password-here
```

**Security:** The default password is `starkpad123` - **CHANGE THIS!**

#### 2. Install Python Dependencies

```bash
cd /home/arduino/Starkpad/web-server
pip3 install --break-system-packages -r requirements.txt
```

Expected output:
```
Successfully installed fastapi-0.109.0 uvicorn-0.27.0 pydantic-2.5.3 python-multipart-0.0.6
```

#### 3. Setup mDNS (Recommended)

This makes your device accessible at `http://starkpad-uno-q.local`

```bash
sudo ./setup-mdns.sh
```

The script will:
- Install Avahi daemon
- Set hostname to `starkpad-uno-q`
- Configure mDNS service
- Restart Avahi

**Verify**: 
```bash
hostname  # Should show: starkpad-uno-q
avahi-browse -a -t | grep starkpad  # Should show HTTP service
```

#### 4. Install Systemd Service

```bash
sudo ./install-service.sh
```

The script will:
- Install Python dependencies (if not already done)
- Copy service file to `/etc/systemd/system/`
- Enable service for auto-start on boot
- Start the service
- Show status

**Verify**:
```bash
sudo systemctl status starkpad-webui
# Should show: Active: active (running)
```

The service will:
- Run uvicorn on port 80 without requiring root (uses Linux capabilities)
- Auto-start on boot
- Auto-restart on failure
- Log to systemd journal

#### 5. Access the Web UI

Open a browser and navigate to:
- **With mDNS**: http://starkpad-uno-q.local
- **By IP**: http://[device-ip-address]

**Login prompt will appear:**
- Username: `admin` (or what you set in .env)
- Password: (what you set in .env)

After login, you'll see the StarkPad Configuration interface.

### Quick Test

1. Open http://starkpad-uno-q.local in your browser
2. **Login** with username/password from `.env`
3. Click "Keys" tab (should be active by default)
4. Select "Keyboard Layouts" sub-tab
5. Click any key to open the editor
6. Click "🎙️ Record Key" button
7. Press `Ctrl+C` on your keyboard
8. See "CTRL+C" recorded automatically
9. Click "Save"
10. Verify the action was added

### Manual Start (for Testing)

Instead of using the systemd service, you can run manually:

```bash
cd /home/arduino/Starkpad/web-server
python3 -m uvicorn server:app --host 0.0.0.0 --port 8000 --reload
```

This runs on port 8000 with auto-reload on file changes.

### Uninstall

To remove the web UI service:

```bash
# Stop and disable service
sudo systemctl stop starkpad-webui
sudo systemctl disable starkpad-webui

# Remove service file
sudo rm /etc/systemd/system/starkpad-webui.service

# Reload systemd
sudo systemctl daemon-reload

# Optionally remove mDNS service
sudo rm /etc/avahi/services/starkpad-web.service
sudo systemctl restart avahi-daemon

# Optionally remove Python packages
pip3 uninstall -y fastapi uvicorn pydantic python-multipart
```

---

## Authentication

The StarkPad Web UI is protected with HTTP Basic Authentication for network safety.

### Default Credentials

**Username:** `admin`  
**Password:** `starkpad123`

⚠️ **IMPORTANT:** Change the default password before deploying!

### Changing Password

#### Method 1: Edit .env file

```bash
nano /home/arduino/Starkpad/web-server/.env
```

Change the values:
```
WEB_UI_USERNAME=admin
WEB_UI_PASSWORD=your-secure-password-here
```

Save and restart service:
```bash
sudo systemctl restart starkpad-webui
```

#### Method 2: During Setup

Copy `.env.example` to `.env` and edit before first run:

```bash
cd /home/arduino/Starkpad/web-server
cp .env.example .env
nano .env
```

### How Authentication Works

1. **HTTP Basic Auth**: Browser shows login dialog on first access
2. **Credentials cached**: Browser remembers login for the session
3. **All endpoints protected**: Every API call requires authentication
4. **Secure comparison**: Uses `secrets.compare_digest()` to prevent timing attacks

### Login Flow

1. User visits `http://starkpad-uno-q.local`
2. Browser shows login prompt:
   ```
   Enter your username and password for:
   http://starkpad-uno-q.local
   
   Username: [____]
   Password: [____]
   ```
3. Enter credentials from `.env` file
4. Browser caches credentials for the session
5. All API calls include credentials automatically

### Security Features

✓ **No plaintext storage**: Password in `.env` file with restricted permissions  
✓ **Constant-time comparison**: Prevents timing attacks  
✓ **All endpoints protected**: No unauthenticated access  
✓ **Browser-managed**: No custom session/token code  
✓ **Simple**: No database, no JWT, no cookies  

### Logout

To logout, close all browser tabs/windows or clear browser cache.

For forced logout: Browser → Settings → Clear browsing data → Passwords

### Multiple Users

To add multiple users, you would need to:
1. Extend the authentication logic in `server.py`
2. Add user database or list
3. Implement per-user permissions (if needed)

Current implementation is single-user for simplicity.

### Security Recommendations

1. **Change default password immediately**
2. **Use strong password** (12+ characters, mixed case, numbers, symbols)
3. **Keep .env file secure** (it's already in .gitignore)
4. **Use HTTPS** if exposing outside local network
5. **Restrict network access** to trusted devices only

### File Permissions

Set secure permissions on .env file:

```bash
chmod 600 /home/arduino/Starkpad/web-server/.env
```

This ensures only the owner (arduino user) can read it.

### Example: Secure Password

Good password examples:
- `Sp@rkP4d!2026#Secure`
- `MyD3vice$trongP@ss`
- `K3yb0ard!Config#2026`

Bad password examples:
- `password`
- `123456`
- `starkpad` (too common)
- `admin` (too common)

### Network Safety

This authentication provides:
- ✓ Protection from unauthorized local network access
- ✓ Prevents casual browsing/scanning attacks
- ✓ Simple but effective for local deployment

This does NOT provide:
- ✗ Protection against determined attackers (use HTTPS + VPN)
- ✗ Multi-user management
- ✗ Rate limiting or brute force protection
- ✗ Audit logging

For local network use, this is sufficient. For internet exposure, additional security measures are needed.

---

## Usage

### Accessing the Web UI

- **With mDNS**: http://starkpad-uno-q.local
- **By IP**: http://[device-ip-address]

**Login credentials:**
- Username: `admin` (default)
- Password: (from your `.env` file)

### Keys Mode

#### Keyboard Layouts Tab

1. Select page (page1 or page2) from dropdown
2. Click any key to edit (or click empty "+" slot to create new)
3. Configure:
   - Key label (displayed under icon)
   - Icon (choose from 2,500+ icons)
   - Actions (key press, text, layer switch, mouse click)
   - **🎙️ Record Key** - Press actual keys to configure automatically!
   - Macros (add multiple actions in sequence)
4. Click "Save" to persist changes
5. Click "Delete Key" to remove (with confirmation)

#### Categories / Apps Tab

1. Navigate through categories (Design, Development, etc.)
2. Click **"+ New Category"** to create categories
3. Select an app (Figma, VS Code, etc.)
4. Click **"+ New App"** to create apps in category
5. Edit keys same as keyboard layouts (5×12 grid, 60 keys)
6. Click breadcrumbs to navigate back

### Appearance & Settings Mode

#### Theme Colors

- Adjust 5 color values with color pickers or hex inputs
- Live preview shows how changes will look
- Preset themes available (Dark, Light, Nord, Dracula)

#### Keyboard Settings

- Select keyboard language/layout
- Toggle touchpad side (left/right)

#### Saving

- Click "Save Changes" to write to config files
- Click "Apply Now" to reload configuration on device (if supported)

---

## API Endpoints

The web UI is powered by a FastAPI backend with the following endpoints:

- `GET /api/capabilities` - Get supported action types, keycodes, modifiers
- `GET /api/config` - Get current configuration
- `POST /api/config` - Update configuration (with validation)
- `POST /api/config/layout` - Update keyboard layout
- `GET /api/icons` - List all available icons
- `GET /api/icons/<filename>` - Get specific icon
- `POST /api/apply` - Apply configuration
- `GET /api/status` - Get apply status
- `GET /docs` - Interactive API documentation (Swagger UI)

### API Documentation

Visit http://starkpad-uno-q.local/docs for interactive API documentation.

---

## File Structure

```
web-server/
├── server.py                    # FastAPI main application
├── api_capabilities.py          # Capabilities schema generator
├── config_validator.py          # Pydantic models & validation
├── icon_manager.py              # Icon listing
├── requirements.txt             # Python dependencies
├── setup-mdns.sh               # mDNS setup script
├── install-service.sh          # Service installation script
├── starkpad-webui.service      # Systemd service file
└── static/
    ├── index.html              # Main HTML
    ├── css/
    │   └── styles.css          # Modern dark theme styles
    └── js/
        ├── app.js              # Main application logic
        ├── key-editor.js       # Key editing panel
        ├── icon-picker.js      # Icon selection modal
        └── appearance-editor.js # Theme editor
```

---

## Configuration Files

The web UI edits configuration files in:

- **Main config**: `/home/arduino/Starkpad/lv_port_linux/ui-config/config.json`
- **Keyboard layouts**: `/home/arduino/Starkpad/lv_port_linux/ui-config/kb-layouts/*.json`
- **Icons**: `/home/arduino/Starkpad/lv_port_linux/assets/icons/*.png`

### Backups

Every save creates a timestamped backup:
- `config.json.backup-YYYY-MM-DD-HH-MM-SS`

---

## Service Management

```bash
# Check status
sudo systemctl status starkpad-webui

# Restart service
sudo systemctl restart starkpad-webui

# Stop service
sudo systemctl stop starkpad-webui

# Start service
sudo systemctl start starkpad-webui

# Disable auto-start
sudo systemctl disable starkpad-webui

# Enable auto-start
sudo systemctl enable starkpad-webui

# View logs (live)
sudo journalctl -u starkpad-webui -f

# View recent logs
sudo journalctl -u starkpad-webui -n 50
```

---

## Development

### Running Manually (for testing)

```bash
cd /home/arduino/Starkpad/web-server
python3 -m uvicorn server:app --host 0.0.0.0 --port 8000 --reload
```

Access at http://localhost:8000

---

## Troubleshooting

### Can't Access Web UI

**Check service is running:**
```bash
sudo systemctl status starkpad-webui
```

If not running:
```bash
sudo systemctl start starkpad-webui
sudo journalctl -u starkpad-webui -n 50  # Check logs
```

**Check port 80:**
```bash
sudo netstat -tlnp | grep :80
# Should show: python3
```

### Port 80 Permission Denied

The systemd service uses `CAP_NET_BIND_SERVICE` capability to bind port 80 without root. If you see permission errors:

1. Verify service file has capability settings:
   ```
   AmbientCapabilities=CAP_NET_BIND_SERVICE
   CapabilityBoundingSet=CAP_NET_BIND_SERVICE
   ```

2. Run with a different port for testing:
   ```bash
   python3 -m uvicorn server:app --host 0.0.0.0 --port 8000
   ```

### mDNS Not Resolving / Not Working

1. Check Avahi is running: `sudo systemctl status avahi-daemon`
2. Verify hostname: `hostname` should show `starkpad-uno-q`
3. Check service file exists: `ls /etc/avahi/services/starkpad-web.service`
4. Browse for service: `avahi-browse -a -t`

**From another device on same network:**
```bash
ping starkpad-uno-q.local
```

If not resolving:
```bash
# On StarkPad device:
sudo systemctl restart avahi-daemon
sudo systemctl status avahi-daemon
```

**Alternative**: Use IP address directly
```bash
# Find device IP:
ip addr show | grep inet
# Access: http://192.168.x.x
```

### Permission Errors

If you see port 80 permission denied:

**Check service file has capabilities:**
```bash
sudo cat /etc/systemd/system/starkpad-webui.service | grep Capabilities
# Should show: AmbientCapabilities=CAP_NET_BIND_SERVICE
```

**Test with different port:**
```bash
cd /home/arduino/Starkpad/web-server
python3 -m uvicorn server:app --host 0.0.0.0 --port 8000
# Access: http://starkpad-uno-q.local:8000
```

### Config Not Saving

1. Check file permissions on `/home/arduino/Starkpad/lv_port_linux/ui-config/`
2. Check service logs: `sudo journalctl -u starkpad-webui -n 50`
3. Verify validation errors in browser console (F12)

### Icons Not Loading

1. Verify icons directory exists: `ls /home/arduino/Starkpad/lv_port_linux/assets/icons/`
2. Check icon count: `ls /home/arduino/Starkpad/lv_port_linux/assets/icons/ | wc -l`
3. Verify path in server.py `ICONS_DIR` constant

### Authentication Issues

#### "Incorrect username or password"

1. Check `.env` file exists:
   ```bash
   ls -la /home/arduino/Starkpad/web-server/.env
   ```

2. Verify credentials:
   ```bash
   cat /home/arduino/Starkpad/web-server/.env
   ```

3. Check for typos (no spaces before/after =)

4. Restart service after changing:
   ```bash
   sudo systemctl restart starkpad-webui
   ```

#### Authentication loop (keeps asking)

- Clear browser cache/cookies
- Try incognito/private window
- Check server logs: `sudo journalctl -u starkpad-webui -n 50`

#### Want to disable authentication?

**Not recommended**, but if needed:

1. Edit `server.py`
2. Remove `username: str = Depends(verify_credentials)` from all endpoint functions
3. Restart service

---

## Architecture

### Backend: FastAPI + Python

- **FastAPI**: Modern, fast web framework with automatic API docs
- **Pydantic**: Data validation using Python type hints
- **Uvicorn**: ASGI server for high performance
- **Atomic writes**: Uses `os.replace()` + `fsync()` for safe config saves

### Frontend: Vanilla JavaScript

- **No frameworks**: Pure HTML/CSS/JS for minimal footprint
- **Responsive**: Mobile-first design with desktop optimization
- **Modern**: ES6+, CSS Grid, CSS Variables
- **Accessible**: Keyboard navigation, ARIA labels

### Why No Nginx?

We run uvicorn directly on port 80 using systemd capabilities instead of nginx because:
- **Simpler**: One service instead of two
- **Fewer moving parts**: Less configuration, easier debugging
- **Sufficient**: FastAPI handles static files efficiently for this use case
- **Secure**: Linux capabilities provide safe port 80 binding without root

---

## Security

- Service runs as non-root user (`arduino`)
- Port 80 access via Linux capabilities, not sudo
- Read-only access to most of system
- Write access limited to config directory only
- No new privileges allowed (`NoNewPrivileges=true`)
- Private `/tmp` directory

---

## Tech Stack

- **Backend**: Python 3.13, FastAPI 0.109, Uvicorn 0.27, Pydantic 2.5
- **Frontend**: HTML5, CSS3, Vanilla JavaScript (ES6+)
- **Server**: Uvicorn (ASGI)
- **mDNS**: Avahi daemon
- **Init**: systemd with Linux capabilities

---

## Next Steps

After installation:

1. **Configure Keys**: Edit keyboard layouts and macro keys
2. **Customize Theme**: Adjust colors in Appearance & Settings
3. **Test Macros**: Create multi-action sequences
4. **Backup Config**: Automatic backups are created on each save
5. **Check Logs**: Monitor systemd journal for any issues

## Success Indicators

✅ Service shows "Active: active (running)"  
✅ Can access http://starkpad-uno-q.local  
✅ Can see and click keys in the grid  
✅ Can open icon picker and search icons  
✅ Can save config changes  
✅ Status indicator shows "Ready"  

If all above work, installation is successful!

---

## Support

- Full documentation: `/home/arduino/Starkpad/docs/web-ui/WEB_UI_DOCUMENTATION.md`
- Changelog: `/home/arduino/Starkpad/docs/web-ui/CHANGELOG_WEB_UI.md`
- API docs: http://starkpad-uno-q.local/docs

---

## License

Part of the StarkPad project.
