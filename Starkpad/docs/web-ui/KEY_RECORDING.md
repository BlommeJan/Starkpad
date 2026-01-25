# Key Recording Feature

Record actual keyboard presses to configure keys - no need to look up keycode names!

## How to Use

### 1. Open Key Editor

- Navigate to any keyboard layout or app
- Click a key to edit (or click an empty slot to create new)
- Key editor panel opens

### 2. Start Recording

Click the **"🎙️ Record Key"** button in the Actions section

### 3. Press Keys

- A modal will appear: "Press any key combination..."
- Press the key or key combo you want to record
- Modifiers (Ctrl, Shift, Alt, GUI/Win) are detected automatically

### 4. Key is Captured

- The modal shows what was recorded (e.g., "Ctrl+C", "F5", "Alt+Tab")
- Action is automatically added to the key's action list
- Press ESC to cancel at any time

### 5. Save

Click **"Save"** to persist the key configuration

## Examples

### Simple Key Press

1. Click "Record Key"
2. Press `A`
3. Records: `A`

### Key with Modifiers

1. Click "Record Key"
2. Press `Ctrl+C`
3. Records: `CTRL+C`

### Function Keys

1. Click "Record Key"
2. Press `F5`
3. Records: `F5`

### Complex Combinations

1. Click "Record Key"
2. Press `Ctrl+Shift+P`
3. Records: `CTRL+SHIFT+P`

## Supported Keys

### Letters & Numbers
- A-Z (both uppercase and lowercase)
- 0-9

### Modifiers
- Ctrl (Left/Right)
- Shift (Left/Right)
- Alt (Left/Right)
- GUI/Win/Cmd/Meta (Left/Right)

### Function Keys
- F1-F12

### Special Keys
- Enter, Escape, Backspace, Tab
- Space, CapsLock
- Arrow keys (Up, Down, Left, Right)
- Delete, Home, End
- Page Up, Page Down
- Insert

### What's NOT Recorded

The recorder ignores:
- Modifier keys pressed alone (must combine with another key)
- Mouse clicks
- Media keys (use manual entry for these)

## Technical Details

### How It Works

1. **JavaScript KeyboardEvent listener** captures keypress
2. **Extracts modifiers** from event properties (ctrlKey, shiftKey, etc.)
3. **Maps key names** to StarkPad keycode format
4. **Creates action object**: `{ t: "key", k: "C", m: ["CTRL"] }`
5. **Adds to action list** automatically

### Key Mapping

Browser keys are mapped to StarkPad keycodes:

| Browser Key | StarkPad Keycode |
|-------------|------------------|
| Control | CTRL |
| Shift | SHIFT |
| Alt | ALT |
| Meta | GUI |
| Enter | ENTER |
| Escape | ESC |
| " " (space) | SPACE |
| ArrowUp | UP |
| ArrowDown | DOWN |
| ArrowLeft | LEFT |
| ArrowRight | RIGHT |

### Code Location

Implementation: `static/js/key-editor.js` → `recordKey()` function

## Tips

### Recording Macros

To record a multi-key macro:
1. Click "Record Key" for first action
2. Press first key combo (e.g., Ctrl+C)
3. Click "Record Key" again for second action
4. Press second key combo (e.g., Ctrl+V)
5. Actions execute in order

### Function Keys

Function keys (F1-F12) work great:
- Press `F5` → Records: `F5`
- Press `Shift+F5` → Records: `SHIFT+F5`

### Special Characters

For special characters like `@`, `#`, `$`:
- Use "Type Text" action type instead
- Or record the base key with Shift

Example:
- Want `@`? Record `Shift+2` OR use Type Text: "@"

### Media Keys

Media keys (Play, Pause, Volume) may not be captured by browser.

Use manual entry instead:
- Action Type: Key Press
- Key: `MEDIA_PLAY_PAUSE`, `AUDIO_VOL_UP`, etc.

## Why This Feature?

### Before
❌ Had to know keycode names  
❌ Had to remember which keys have which codes  
❌ Trial and error to get combinations right  
❌ Consulting documentation for special keys  

### After
✅ Just press the keys you want  
✅ Modifiers detected automatically  
✅ See exactly what was recorded  
✅ Instant feedback  

## Comparison to Other Methods

### Manual Entry
```
1. Click "Add Action"
2. Select "Key Press"
3. Type key name (e.g., "C")
4. Check modifier boxes
```

### Key Recording
```
1. Click "Record Key"
2. Press Ctrl+C
3. Done!
```

**Recording is faster and more intuitive!**

## Browser Compatibility

Works in all modern browsers:
- ✓ Chrome/Edge
- ✓ Firefox
- ✓ Safari
- ✓ Mobile browsers

## Limitations

- Cannot capture keys already bound by browser (e.g., Ctrl+W to close tab)
- Cannot capture keys bound by OS (e.g., Alt+Tab on some systems)
- Media keys may not be detectable in browser
- Some laptop function keys (brightness, volume) may not work

For these cases, use manual entry with the keycode names.

## Example Workflow

### Configure "Copy" Key

1. Click empty key slot
2. Editor opens
3. Enter name: "Copy"
4. Click icon picker, select "copy" icon
5. Click "🎙️ Record Key"
6. Press `Ctrl+C` on keyboard
7. Modal shows: "CTRL+C"
8. Click "Save"
9. Done!

**Total time: 10 seconds vs 30+ seconds with manual entry**

## Security Note

Key recording happens entirely in the browser - no keypresses are sent to the server. Only the final action configuration is saved when you click "Save".

Your actual typing is never transmitted or logged.
