# StarkPad Web Config - Quick Start Guide

## 🚀 Access the UI

**Open in your browser:**
```
http://starkpad-uno-q.local/
```

**Login:**
- Username: `admin`
- Password: `starkpad123`

---

## ✅ Verify Everything Works

### 1. Run Backend Tests
```bash
cd /home/arduino/Starkpad/web-server
python3 test-api.py
```

Expected output:
```
============================================================
StarkPad Web Config API Test
============================================================
Testing capabilities...
  ✓ Action types: 4
  ✓ Keycodes: 240
  ✓ Keyboard languages: ['colemak', 'nl-BE', 'en-US']

Testing icon listing...
  ✓ Total icons: 2529
  ✓ First icon: 0

Testing config validation...
  ✓ Config validation passed

============================================================
Results: 3/3 tests passed
============================================================
```

### 2. Test API Endpoints
```bash
# Check server is running
systemctl status starkpad-webui.service

# Test capabilities endpoint
curl -s -u admin:starkpad123 http://localhost/api/capabilities | jq '.actionTypes[].type'

# Test icons endpoint
curl -s -u admin:starkpad123 http://localhost/api/icons | jq '.total'

# Test config endpoint
curl -s -u admin:starkpad123 http://localhost/api/config | jq '.config.settings.theme'
```

### 3. Open UI in Browser

1. Navigate to `http://starkpad-uno-q.local/`
2. Enter credentials (admin / starkpad123)
3. You should see the main UI with:
   - Header with "StarkPad Configuration" title
   - Status indicator (green dot = ready)
   - Two tabs: "Keys" and "Appearance & Settings"
   - A grid of keys

---

## 🎹 Using the UI

### Edit Keyboard Layout

1. Click **"Keys"** tab
2. Make sure **"Keyboard Layouts"** sub-tab is selected
3. Select page (page1 or page2) from dropdown
4. Click any key in the 5×12 grid
5. Editor opens on the right (or bottom sheet on mobile)
6. Edit:
   - **Name:** Change the key label
   - **Icon:** Click to open icon picker (2,529 icons available!)
   - **Actions:** Add actions with "+" or "🎙️ Record Key"
7. Click **"Save"**

### Edit App-Specific Keys

1. Click **"Categories / Apps"** sub-tab
2. Click a category (e.g., "Design")
3. Click an app (e.g., "Figma")
4. Edit keys the same way as keyboard layouts
5. Use breadcrumb to navigate back

### Change Theme Colors

1. Click **"Appearance & Settings"** tab
2. Adjust colors:
   - Background
   - Text Color
   - Icon Color
   - Environment Color
   - Accent Color
3. Watch the preview update in real-time
4. Click **"Save Changes"**
5. Click **"Apply Now"** to reload the config

### Icon Picker

1. Click the icon preview area when editing a key
2. Modal opens with all 2,529 icons
3. Use search box to filter (e.g., type "copy")
4. Click any icon to select it
5. Icon updates immediately in editor

### Record Key

1. Edit any key
2. Click **"🎙️ Record Key"** button
3. Modal opens showing "Press any key combination..."
4. Press any key (with modifiers if needed)
   - Example: `Ctrl+C`, `Alt+F4`, `Shift+Delete`
5. Key is captured and added as an action
6. Press ESC to cancel

---

## 📱 Mobile/Tablet Use

The UI is fully responsive:

- **Desktop (>1024px):** Side panel editor
- **Tablet (768-1024px):** Side panel with adjusted grid
- **Mobile (<768px):** Bottom sheet editor, compact grid

All functionality works the same on mobile.

---

## 🔧 Troubleshooting

### UI Not Loading?

Check if server is running:
```bash
systemctl status starkpad-webui.service
```

If not running:
```bash
sudo systemctl start starkpad-webui.service
```

### JavaScript Errors?

Open browser console (F12 → Console) and check for errors.

Common issues:
- `state is not defined` → app.js not loaded (fixed in this rebuild)
- `Failed to fetch` → Server not running or authentication failed

### Changes Not Saving?

Check server logs:
```bash
journalctl -u starkpad-webui.service -f
```

Look for errors in validation or file writes.

### Authentication Not Working?

Check `.env` file exists:
```bash
cat /home/arduino/Starkpad/web-server/.env
```

Should contain:
```
WEB_UI_USERNAME=admin
WEB_UI_PASSWORD=starkpad123
```

---

## 📊 Service Management

### Check Status
```bash
systemctl status starkpad-webui.service
```

### Restart Service
```bash
sudo systemctl restart starkpad-webui.service
```

### View Logs
```bash
# Follow live logs
journalctl -u starkpad-webui.service -f

# View recent logs
journalctl -u starkpad-webui.service -n 50
```

### Enable on Boot
```bash
sudo systemctl enable starkpad-webui.service
```

---

## 🎯 What Was Fixed

The main issue was that `static/js/app.js` was completely empty (0 bytes), causing the entire UI to be non-functional. This rebuild restored:

- ✅ Application initialization
- ✅ Config/icons/capabilities loading
- ✅ Grid rendering (keyboard layouts)
- ✅ Categories and apps navigation
- ✅ Key editor functionality
- ✅ Icon picker with search
- ✅ Settings management
- ✅ Theme preview
- ✅ All event listeners

**Result:** Fully functional web configuration UI.

---

## 📚 More Information

For detailed technical documentation, see:
```
/home/arduino/Starkpad/web-server/REBUILD_SUMMARY.md
```

For the original implementation plan, see:
```
/home/arduino/.cursor/plans/starkpad_web_config_ui_8e3ad873.plan.md
```

---

**Enjoy your StarkPad configuration UI! 🎨⌨️**
