# Touchpad Interaction Behavior - Technical Specification

**Version:** 2.0  
**Last Updated:** 2026-01-18

---

## Overview

The Starkpad central touchpad has been completely overhauled with a sophisticated state machine that provides intuitive, predictable expand/collapse behavior with smooth animations.

## Key Features

### ✅ Press-and-Hold to Expand
- Hold finger on touchpad for **350ms** to expand
- Touchpad stays expanded while finger is down
- Immediate visual feedback

### ✅ Smart Collapse with Inactivity Timer
- Release doesn't instantly collapse
- **3-second inactivity timer** before automatic collapse
- Any interaction resets the timer

### ✅ Tap-to-Expand Mode
- Simple tap expands immediately (Option B implementation)
- Tap also performs left-click action
- Provides quick access without waiting for hold

### ✅ Smooth Animations
- **200ms** transition animations for expand/collapse
- Animates width and position (for right-side layout)
- Uses LVGL animation API for performance

### ✅ Predictable Behavior
- No random collapses
- Clear state transitions
- Consistent timing

---

## State Machine Architecture

### States

```
┌─────────────┐
│  COLLAPSED  │  Initial state, touchpad closed
└─────────────┘
      │
      │ Touch Down
      ▼
┌─────────────────┐
│ PRESSED_PENDING │  Waiting for 350ms hold threshold
└─────────────────┘
      │
      │ Hold Threshold Reached OR Release (tap-to-expand)
      ▼
┌─────────────────┐
│ EXPANDED_HELD   │  Expanded, finger still pressed
└─────────────────┘
      │
      │ Finger Released
      ▼
┌─────────────────┐
│ EXPANDED_IDLE   │  Expanded, waiting for inactivity
└─────────────────┘
      │
      │ 3s Inactivity Timeout
      ▼
┌─────────────┐
│  COLLAPSED  │
└─────────────┘
```

### State Descriptions

#### 1. COLLAPSED
- **Description:** Touchpad is in closed/minimal state
- **Width:** 227px (TOUCHPAD_CLOSED_W)
- **Waiting for:** User touch

#### 2. PRESSED_PENDING
- **Description:** Finger is down, waiting to see if it's a tap or hold
- **Duration:** Up to 350ms
- **Transitions:**
  - **Hold 350ms** → EXPANDED_HELD (expand via hold)
  - **Release before 350ms** → EXPANDED_HELD (expand via tap)

#### 3. EXPANDED_HELD
- **Description:** Touchpad is expanded and user's finger is still pressed
- **Width:** 467px (TOUCHPAD_OPEN_W)
- **Actions:**
  - Mouse movement tracking active
  - Drag gestures work
  - All interactions reset inactivity timer
- **Transitions:**
  - **Release** → EXPANDED_IDLE

#### 4. EXPANDED_IDLE
- **Description:** Touchpad is expanded but no finger contact
- **Width:** 467px (maintained)
- **Actions:**
  - Any new touch resets 3s timer
  - Clicks work normally
  - Mouse movement on re-touch
- **Transitions:**
  - **3s inactivity** → COLLAPSED
  - **New touch** → EXPANDED_HELD (timer resets)

---

## Timing Constants

All timing constants are configurable in `starkpad_touchpad.c`:

| Constant | Value | Description |
|----------|-------|-------------|
| `HOLD_THRESHOLD_MS` | 350ms | Time to hold for press-and-hold expand |
| `INACTIVITY_COLLAPSE_MS` | 3000ms | Inactivity time before auto-collapse |
| `ANIM_MS` | 200ms | Animation duration for expand/collapse |
| `LONG_PRESS_MS` | 500ms | Long press duration for right-click |

### Timing Diagram

```
User Action Timeline:
├── Touch Down (t=0ms)
│   └─> State: PRESSED_PENDING
│
├── Hold Threshold (t=350ms)
│   └─> State: EXPANDED_HELD
│   └─> Touchpad expands (200ms animation)
│
├── Finger Released (t=1000ms)
│   └─> State: EXPANDED_IDLE
│   └─> Start 3s inactivity timer
│
├── User taps again (t=2000ms)
│   └─> Timer resets
│   └─> State: EXPANDED_HELD
│   └─> Left-click sent
│
├── Finger Released (t=2100ms)
│   └─> State: EXPANDED_IDLE
│   └─> Start new 3s timer
│
└── No activity for 3s (t=5100ms)
    └─> State: COLLAPSED
    └─> Touchpad collapses (200ms animation)
```

---

## Interaction Scenarios

### Scenario 1: Press-and-Hold Expand

```
User Action:        Press down → Hold 350ms → Move → Release
State Flow:         COLLAPSED → PRESSED_PENDING → EXPANDED_HELD → EXPANDED_IDLE
Touchpad:           Closed → Closed → Expanded → Expanded
Mouse Movement:     No → No → Yes → No
Result:             Touchpad stays expanded for 3s after release
```

### Scenario 2: Tap-to-Expand

```
User Action:        Tap (press < 350ms + release)
State Flow:         COLLAPSED → PRESSED_PENDING → EXPANDED_HELD → EXPANDED_IDLE
Touchpad:           Closed → Closed → Expanded → Expanded
Click Sent:         Left-click
Result:             Touchpad expands immediately AND sends click
```

### Scenario 3: Continuous Use (No Collapse)

```
User Action:        Tap → Wait 2s → Tap again → Wait 2s → Tap again
State Flow:         Each tap resets the 3s timer
Touchpad:           Expanded throughout (never collapses)
Result:             Touchpad stays open as long as user interacts within 3s
```

### Scenario 4: Right-Click via Long Press

```
User Action:        Press down → Hold 500ms+ → Release
State Flow:         COLLAPSED → PRESSED_PENDING → EXPANDED_HELD → EXPANDED_IDLE
Click Sent:         Right-click (on release)
Result:             Touchpad expanded, right-click menu appears
```

### Scenario 5: Inactivity Collapse

```
User Action:        Expand → Use → Release → No activity for 3s
State Flow:         EXPANDED_HELD → EXPANDED_IDLE → (wait) → COLLAPSED
Touchpad:           Expanded → Expanded → Expanded → Collapsed
Result:             Automatic cleanup after user is done
```

---

## Mouse Interaction Details

### Movement Tracking

Mouse movement is sent via SHIDP protocol only when in expanded states:

```c
States that send movement: EXPANDED_HELD, EXPANDED_IDLE (on re-touch)
Protocol: shidp_send_mouse(dx, dy, 0, 0)
Delta Range: -127 to +127 (int8_t)
Update Rate: Continuous during PRESSING event
```

### Click Types

| User Action | Gesture | Click Type | Protocol |
|-------------|---------|------------|----------|
| Tap (< 350ms) | Quick press/release | Left-click | `shidp_send_mouse_click(SHIDP_BTN_LEFT)` |
| Long press (500ms+) | Hold then release | Right-click | `shidp_send_mouse_click(SHIDP_BTN_RIGHT)` |
| Tap in expanded | Quick press in EXPANDED_IDLE | Left-click | `shidp_send_mouse_click(SHIDP_BTN_LEFT)` |

### Movement with Click Prevention

- If finger moves during press (tracked via `finger_moved` flag), clicks are suppressed
- Prevents accidental clicks when dragging
- Movement threshold: any non-zero delta

---

## Timer Management

### Hold Timer
- **Type:** One-shot timer
- **Duration:** 350ms
- **Purpose:** Detect press-and-hold gesture
- **Lifecycle:**
  - Created on touch down
  - Fires if still pressed at 350ms
  - Deleted on release before threshold
  - Deleted automatically after firing

### Inactivity Timer
- **Type:** Periodic timer (checks every 100ms)
- **Duration:** 3000ms total inactivity
- **Purpose:** Auto-collapse after user is done
- **Lifecycle:**
  - Created on transition to EXPANDED_IDLE
  - Deleted and recreated on any interaction
  - Fires when `elapsed ≥ 3000ms`
  - Deleted on manual collapse

### Timer Cleanup
```c
void cancel_all_timers(void)
{
    // Ensures no dangling timers
    // Called on:
    //   - State transitions requiring cleanup
    //   - Manual collapse
    //   - App exit (via starkpad_touchpad_cleanup())
}
```

---

## Animation Details

### Expand Animation

```c
Properties animated:
  - Width: 227px → 467px
  - X position (right layout): SCREEN_W - 227 → SCREEN_W - 467
  
Duration: 200ms
Easing: Linear (lv_anim_path_linear)
Callback: touchpad_anim_cb (custom width setter)
```

### Collapse Animation

```c
Properties animated:
  - Width: 467px → 227px
  - X position (right layout): SCREEN_W - 467 → SCREEN_W - 227
  
Duration: 200ms
Easing: Linear
Callback: touchpad_anim_cb
```

### Visual Effects

During animation, the UI also:
- Fades category/subcategory columns (opacity 40% when expanded)
- Shows/hides touchpad label
- Smooth, non-blocking transitions

---

## Configuration & Tuning

### Adjusting Thresholds

To modify behavior, edit constants at the top of `starkpad_touchpad.c`:

```c
/* Make hold gesture faster (more sensitive) */
#define HOLD_THRESHOLD_MS  250  // Default: 350

/* Increase idle time before collapse */
#define INACTIVITY_COLLAPSE_MS  5000  // Default: 3000

/* Slower, smoother animation */
#define ANIM_MS  300  // Default: 200
```

### Disabling Tap-to-Expand

To implement Option A (no tap-expand, only hold-to-expand):

In `handle_released()` function, replace the `TP_STATE_PRESSED_PENDING` case:

```c
case TP_STATE_PRESSED_PENDING:
    /* Option A: Don't expand on tap, just collapse */
    cancel_all_timers();
    set_state(TP_STATE_COLLAPSED);
    
    /* Still handle click */
    if (!g_touchpad.finger_moved && press_duration < LONG_PRESS_MS) {
        shidp_send_mouse_click(SHIDP_BTN_LEFT);
    }
    break;
```

---

## Debugging

### Console Output

The implementation prints detailed state transitions:

```
Touchpad initialized: state=COLLAPSED
Touchpad state: COLLAPSED → PRESSED_PENDING
Hold threshold reached - expanding
Touchpad expanded
Touchpad state: PRESSED_PENDING → EXPANDED_HELD
Touchpad state: EXPANDED_HELD → EXPANDED_IDLE
Inactivity timeout - collapsing
Touchpad collapsed
Touchpad state: EXPANDED_IDLE → COLLAPSED
```

### State Inspection

Add this function for runtime inspection:

```c
void starkpad_touchpad_debug_print(void)
{
    printf("Touchpad Debug:\n");
    printf("  State: %s\n", state_name(g_touchpad.state));
    printf("  Last interaction: %lums ago\n", 
           lv_tick_elaps(g_touchpad.last_interaction_time));
    printf("  Hold timer: %s\n", g_touchpad.hold_timer ? "active" : "none");
    printf("  Inactivity timer: %s\n", 
           g_touchpad.inactivity_timer ? "active" : "none");
}
```

---

## API Reference

### Public Functions

```c
void starkpad_touchpad_init(starkpad_ui_t *ui);
```
Initialize touchpad with state machine. Call once during app startup.

```c
bool starkpad_touchpad_get_enabled(void);
```
Returns `true` if touchpad is expanded (EXPANDED_HELD or EXPANDED_IDLE state).

```c
void starkpad_touchpad_set_enabled(bool enabled);
```
Manually expand (`true`) or collapse (`false`) the touchpad. Handles state transitions and timer management automatically.

```c
void starkpad_touchpad_cleanup(void);
```
Clean up timers and reset state. Call on app exit (optional but recommended).

---

## Migration from Old Behavior

### Old Behavior Issues (Fixed)
- ❌ Instant collapse on release (unpredictable)
- ❌ Required explicit click to toggle
- ❌ No hold-to-expand gesture
- ❌ Random collapses during use
- ❌ Click-first felt clunky

### New Behavior Improvements
- ✅ Smooth press-and-hold gesture
- ✅ 3-second grace period before collapse
- ✅ Works while keeping finger down
- ✅ Tap-to-expand for quick access
- ✅ Predictable, never random

### Code Changes Summary
- Complete rewrite of `starkpad_touchpad.c`
- Added 4-state state machine
- Implemented dual-timer system (hold + inactivity)
- Enhanced event handlers for all touch events
- Maintained backward compatibility with existing UI code

---

## Performance Notes

- **Timer overhead:** Negligible (2 timers max, periodic checks every 100ms)
- **Animation performance:** Hardware-accelerated via LVGL
- **Memory footprint:** < 200 bytes for state + timers
- **CPU usage:** Minimal, event-driven architecture

---

## Future Enhancements (Optional)

### Potential Additions

1. **Manual close button**
   - Add X button in expanded state
   - Immediately collapse on click
   - Override inactivity timer

2. **Configurable gestures**
   - Swipe to collapse
   - Double-tap to toggle
   - Pinch gesture support

3. **Haptic feedback**
   - Vibration on expand
   - Subtle pulse on threshold

4. **Visual timer indicator**
   - Progress bar showing 3s countdown
   - Fade effect during last second

5. **Multi-touch support**
   - Track multiple fingers
   - Advanced gestures

---

## Testing Checklist

- [ ] Press-and-hold (350ms) expands touchpad
- [ ] Touchpad stays open while finger is down
- [ ] Mouse movement works in expanded state
- [ ] Release transitions to EXPANDED_IDLE
- [ ] No interaction for 3s collapses automatically
- [ ] Tap during idle resets timer
- [ ] Tap-to-expand works (< 350ms press)
- [ ] Left-click sent on tap
- [ ] Long press (500ms+) sends right-click
- [ ] Animations are smooth (200ms)
- [ ] No random collapses during use
- [ ] State transitions logged correctly
- [ ] Timers cleaned up on collapse
- [ ] Manual enable/disable API works
- [ ] Layout works for left and right positions

---

## Troubleshooting

### Issue: Touchpad doesn't expand on hold
- **Check:** `HOLD_THRESHOLD_MS` not too high
- **Check:** Console output for state transitions
- **Check:** Touch events are being received

### Issue: Touchpad collapses too quickly
- **Increase:** `INACTIVITY_COLLAPSE_MS` to 5000 or higher
- **Check:** Interactions are actually resetting timer
- **Verify:** Timer creation in console logs

### Issue: Animation is janky
- **Reduce:** `ANIM_MS` to 150 for faster transitions
- **Check:** System CPU load
- **Verify:** LVGL is using hardware acceleration

### Issue: Mouse movement not working
- **Check:** SHIDP connection to RP2040
- **Verify:** State is EXPANDED_HELD or EXPANDED_IDLE
- **Check:** Delta values are non-zero

---

**For support or questions, see:** `docs/reference/QUICK_REFERENCE.md` and `docs/architecture/CODEBASE_INDEX.md`
