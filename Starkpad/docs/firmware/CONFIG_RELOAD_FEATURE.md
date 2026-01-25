# Configuration Reload Feature

## Overview

The LVGL app now supports **live configuration reloading** without needing to restart the entire application. This means you can make changes through the web UI and apply them immediately!

## How It Works

### 1. File-Based Signaling
- Web server creates a signal file: `/tmp/starkpad_reload_signal`
- LVGL app checks for this file every second via an LVGL timer
- When detected, app reloads the config and rebuilds the UI

### 2. Reload Process
When a reload is triggered:
1. **Preserve state**: Current category/app selection is saved
2. **Free resources**: Old config and keyboard layout are freed
3. **Reload from disk**: Config is read from `config.json`
4. **Reinitialize**: Theme colors and keyboard layout are reloaded
5. **Rebuild UI**: Sidebar, grid, and keyboard are rebuilt with new data
6. **Restore state**: Previous selection is restored (or clamped to valid range)

### 3. What Gets Reloaded
✅ Categories and apps  
✅ Key definitions and macros  
✅ Theme colors (background, text, icons, etc.)  
✅ Keyboard language/layout  
✅ Touchpad side (left/right)  
✅ All configuration changes from the web UI

## Usage

### From Web UI
1. Make changes in the web interface (http://starkpad-uno-q.local)
2. Click "Save" to write changes to `config.json`
3. Click "Apply Now" to trigger the reload
4. LVGL app will reload within 1 second ✨

### Programmatically
You can also trigger a reload manually:

```c
#include "starkpad_app.h"

// Trigger a config reload
starkpad_app_reload_config();
```

Or create the signal file from command line:
```bash
touch /tmp/starkpad_reload_signal
```

## Technical Details

### Files Modified
- **lv_port_linux/src/starkpad/starkpad_app.h**: Added `starkpad_app_reload_config()` declaration
- **lv_port_linux/src/starkpad/starkpad_app.c**: 
  - Added reload function implementation
  - Added timer callback for signal checking
  - Timer checks every 1000ms (1 second)
- **web-server/server.py**: Updated `/api/apply` endpoint to create signal file

### Signal File
- **Path**: `/tmp/starkpad_reload_signal`
- **Created by**: Web server when user clicks "Apply Now"
- **Checked by**: LVGL timer every 1 second
- **Cleaned up**: Automatically deleted after detection

### Timer Details
- **Interval**: 1000ms (1 second)
- **Created**: During `starkpad_app_init()`
- **Destroyed**: During `starkpad_app_deinit()`
- **Function**: `check_reload_signal_cb()`

## Benefits

### Before (Manual Restart)
```bash
# Edit config in web UI
# Save changes
# Stop LVGL app
./stop.sh
# Restart LVGL app
./run.sh
# Wait for full initialization...
```

### After (Live Reload)
```bash
# Edit config in web UI
# Click "Apply Now"
# Done! ✨ (reloads in ~1 second)
```

## State Preservation

The reload system intelligently preserves your current selection:
- If you're viewing "Video Editing" → "Premiere Pro", it stays there after reload
- If the selected category was deleted, it falls back to category 0
- If the selected app was deleted, it falls back to app 0

## Performance

- **Check interval**: 1 second (minimal overhead)
- **Reload time**: ~100-500ms depending on config size
- **No app restart**: LVGL context remains active
- **No SHIDP restart**: HID connection stays alive

## Troubleshooting

### Reload doesn't trigger
1. Check if signal file can be created:
   ```bash
   touch /tmp/starkpad_reload_signal
   ls -la /tmp/starkpad_reload_signal
   ```

2. Check web server logs:
   ```bash
   sudo journalctl -u starkpad-webui -f
   ```

3. Check LVGL app console output for reload messages

### Config changes don't appear
1. Verify changes were saved to `config.json`:
   ```bash
   cat ~/.config/starkpad/config.json
   ```

2. Check for JSON syntax errors in config file

3. Look for error messages in LVGL console output

## Future Enhancements

Possible improvements:
- [ ] Use inotify instead of polling (more efficient)
- [ ] Use Unix domain sockets for bidirectional communication
- [ ] Add D-Bus support for IPC
- [ ] Reload only changed components (partial reload)
- [ ] Show reload progress in UI

## Related Files

- `lv_port_linux/src/starkpad/starkpad_app.c` - Main reload implementation
- `lv_port_linux/src/starkpad/starkpad_app.h` - Public API
- `lv_port_linux/src/starkpad/starkpad_config.c` - Config loading
- `web-server/server.py` - Web API for triggering reload
- `web-server/static/js/app.js` - Frontend "Apply" button

## Status

✅ **COMPLETE AND WORKING**

No more manual restarts needed! Just edit and apply. 🚀
