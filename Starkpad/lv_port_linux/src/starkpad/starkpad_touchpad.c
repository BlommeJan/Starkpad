#include "starkpad_touchpad.h"
#include "shidp.h"

#include <stdio.h>

/* ============================================================================
 * TOUCHPAD INTERACTION STATE MACHINE
 * ============================================================================
 * 
 * States:
 *   COLLAPSED         - Touchpad is closed, waiting for user interaction
 *   PRESSED_PENDING   - Finger down, waiting for hold threshold
 *   EXPANDED_HELD     - Touchpad expanded, finger still pressed
 *   EXPANDED_IDLE     - Touchpad expanded, finger released, waiting for inactivity
 * 
 * Transitions:
 *   COLLAPSED → PRESSED_PENDING      : Touch down
 *   PRESSED_PENDING → EXPANDED_HELD  : Hold threshold reached (if still pressed)
 *   PRESSED_PENDING → EXPANDED_HELD  : Tap-to-expand mode (on release before threshold)
 *   EXPANDED_HELD → EXPANDED_IDLE    : Finger released
 *   EXPANDED_IDLE → COLLAPSED        : Inactivity timeout (3s after last interaction)
 *   Any EXPANDED_* → EXPANDED_IDLE   : Any interaction resets inactivity timer
 * 
 * ============================================================================ */

/* Configuration constants */
#define HOLD_THRESHOLD_MS       350     /* Press-and-hold time to expand (ms) */
#define INACTIVITY_COLLAPSE_MS  3000    /* Inactivity time before collapse (ms) */
#define ANIM_MS                 200     /* Animation duration (ms) */
#define LONG_PRESS_MS           500     /* Long press for right-click (ms) */

/* State machine states */
typedef enum {
    TP_STATE_COLLAPSED,        /* Touchpad closed */
    TP_STATE_PRESSED_PENDING,  /* Finger down, waiting for hold threshold */
    TP_STATE_EXPANDED_HELD,    /* Expanded and finger still down */
    TP_STATE_EXPANDED_IDLE     /* Expanded, finger up, waiting for inactivity */
} touchpad_state_t;

/* Touchpad context */
typedef struct {
    starkpad_ui_t *ui;
    touchpad_state_t state;
    lv_point_t last_point;
    uint32_t press_start_time;
    uint32_t last_interaction_time;
    lv_timer_t *inactivity_timer;
    lv_timer_t *hold_timer;
    bool finger_moved;  /* Track if finger moved during press */
} touchpad_ctx_t;

static touchpad_ctx_t g_touchpad;

/* Forward declarations */
static void reset_inactivity_timer(void);
static void cancel_all_timers(void);
static void expand_touchpad(void);
static void collapse_touchpad(void);

/* ============================================================================
 * State machine helpers
 * ============================================================================ */

static const char* state_name(touchpad_state_t state)
{
    switch (state) {
        case TP_STATE_COLLAPSED: return "COLLAPSED";
        case TP_STATE_PRESSED_PENDING: return "PRESSED_PENDING";
        case TP_STATE_EXPANDED_HELD: return "EXPANDED_HELD";
        case TP_STATE_EXPANDED_IDLE: return "EXPANDED_IDLE";
        default: return "UNKNOWN";
    }
}

static void set_state(touchpad_state_t new_state)
{
    if (g_touchpad.state == new_state) return;
    
    printf("Touchpad state: %s → %s\n", 
           state_name(g_touchpad.state), state_name(new_state));
    
    g_touchpad.state = new_state;
}

/* ============================================================================
 * Timer callbacks
 * ============================================================================ */

static void hold_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    
    /* Hold threshold reached - expand if still in pending state */
    if (g_touchpad.state == TP_STATE_PRESSED_PENDING) {
        printf("Hold threshold reached - expanding\n");
        expand_touchpad();
        set_state(TP_STATE_EXPANDED_HELD);
        reset_inactivity_timer();
    }
    
    /* One-shot timer, will be deleted automatically */
    g_touchpad.hold_timer = NULL;
}

static void inactivity_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    
    uint32_t elapsed = lv_tick_elaps(g_touchpad.last_interaction_time);
    
    if (elapsed >= INACTIVITY_COLLAPSE_MS) {
        /* Inactivity timeout - collapse */
        if (g_touchpad.state == TP_STATE_EXPANDED_IDLE) {
            printf("Inactivity timeout - collapsing\n");
            collapse_touchpad();
            set_state(TP_STATE_COLLAPSED);
        }
        
        /* Stop timer */
        if (g_touchpad.inactivity_timer) {
            lv_timer_delete(g_touchpad.inactivity_timer);
            g_touchpad.inactivity_timer = NULL;
        }
    }
}

/* ============================================================================
 * Timer management
 * ============================================================================ */

static void start_hold_timer(void)
{
    /* Cancel existing hold timer if any */
    if (g_touchpad.hold_timer) {
        lv_timer_delete(g_touchpad.hold_timer);
    }
    
    /* Create one-shot timer for hold threshold */
    g_touchpad.hold_timer = lv_timer_create(hold_timer_cb, HOLD_THRESHOLD_MS, NULL);
    lv_timer_set_repeat_count(g_touchpad.hold_timer, 1);
}

static void reset_inactivity_timer(void)
{
    g_touchpad.last_interaction_time = lv_tick_get();
    
    /* Cancel existing timer */
    if (g_touchpad.inactivity_timer) {
        lv_timer_delete(g_touchpad.inactivity_timer);
        g_touchpad.inactivity_timer = NULL;
    }
    
    /* Start new timer (runs every 100ms to check inactivity) */
    g_touchpad.inactivity_timer = lv_timer_create(inactivity_timer_cb, 100, NULL);
}

static void cancel_all_timers(void)
{
    if (g_touchpad.hold_timer) {
        lv_timer_delete(g_touchpad.hold_timer);
        g_touchpad.hold_timer = NULL;
    }
    
    if (g_touchpad.inactivity_timer) {
        lv_timer_delete(g_touchpad.inactivity_timer);
        g_touchpad.inactivity_timer = NULL;
    }
}

/* ============================================================================
 * Expand/Collapse operations
 * ============================================================================ */

static void expand_touchpad(void)
{
    if (!g_touchpad.ui) return;
    
    starkpad_ui_set_touchpad_open(g_touchpad.ui, true);
    printf("Touchpad expanded\n");
}

static void collapse_touchpad(void)
{
    if (!g_touchpad.ui) return;
    
    starkpad_ui_set_touchpad_open(g_touchpad.ui, false);
    printf("Touchpad collapsed\n");
}

/* ============================================================================
 * Pointer event handlers
 * ============================================================================ */

static void handle_pressed(lv_indev_t *indev)
{
    g_touchpad.press_start_time = lv_tick_get();
    g_touchpad.last_interaction_time = g_touchpad.press_start_time;
    g_touchpad.finger_moved = false;
    lv_indev_get_point(indev, &g_touchpad.last_point);
    
    switch (g_touchpad.state) {
        case TP_STATE_COLLAPSED:
            /* Start waiting for hold threshold */
            set_state(TP_STATE_PRESSED_PENDING);
            start_hold_timer();
            break;
            
        case TP_STATE_EXPANDED_IDLE:
            /* Already expanded - transition to held and reset timer */
            set_state(TP_STATE_EXPANDED_HELD);
            reset_inactivity_timer();
            break;
            
        case TP_STATE_EXPANDED_HELD:
            /* Another press while already held - reset timer */
            reset_inactivity_timer();
            break;
            
        default:
            break;
    }
}

static void handle_pressing(lv_indev_t *indev)
{
    lv_point_t current;
    lv_indev_get_point(indev, &current);
    
    int dx = current.x - g_touchpad.last_point.x;
    int dy = current.y - g_touchpad.last_point.y;
    
    /* Track if finger moved significantly */
    if (dx != 0 || dy != 0) {
        g_touchpad.finger_moved = true;
        g_touchpad.last_interaction_time = lv_tick_get();
    }
    
    /* Send mouse movement only when expanded */
    if (g_touchpad.state == TP_STATE_EXPANDED_HELD || 
        g_touchpad.state == TP_STATE_EXPANDED_IDLE) {
        
        if (dx != 0 || dy != 0) {
            /* Send mouse movement via SHIDP (clamp to int8 range) */
            int8_t dx8 = (dx > 127) ? 127 : ((dx < -127) ? -127 : (int8_t)dx);
            int8_t dy8 = (dy > 127) ? 127 : ((dy < -127) ? -127 : (int8_t)dy);
            shidp_send_mouse(dx8, dy8, 0, 0);
            
            /* Reset inactivity timer on movement */
            reset_inactivity_timer();
        }
        
        g_touchpad.last_point = current;
    }
}

static void handle_released(void)
{
    uint32_t press_duration = lv_tick_elaps(g_touchpad.press_start_time);
    g_touchpad.last_interaction_time = lv_tick_get();
    
    switch (g_touchpad.state) {
        case TP_STATE_PRESSED_PENDING:
            /* Released before hold threshold - tap-to-expand (Option B) */
            cancel_all_timers();
            
            /* Expand immediately on tap */
            expand_touchpad();
            set_state(TP_STATE_EXPANDED_IDLE);
            reset_inactivity_timer();
            
            /* Also handle click if it was a simple tap */
            if (!g_touchpad.finger_moved && press_duration < LONG_PRESS_MS) {
                /* Left click on simple tap */
                shidp_send_mouse_click(SHIDP_BTN_LEFT);
                printf("Touchpad: left click (tap)\n");
            }
            break;
            
        case TP_STATE_EXPANDED_HELD:
            /* Was expanded and held - transition to idle, start inactivity timer */
            set_state(TP_STATE_EXPANDED_IDLE);
            reset_inactivity_timer();
            
            /* Check for right-click (long press) */
            if (!g_touchpad.finger_moved && press_duration >= LONG_PRESS_MS) {
                shidp_send_mouse_click(SHIDP_BTN_RIGHT);
                printf("Touchpad: right click (long press)\n");
            }
            break;
            
        case TP_STATE_EXPANDED_IDLE:
            /* Released while already in idle - reset timer */
            reset_inactivity_timer();
            break;
            
        default:
            break;
    }
}

static void handle_short_clicked(void)
{
    g_touchpad.last_interaction_time = lv_tick_get();
    
    /* Short click in expanded mode */
    if (g_touchpad.state == TP_STATE_EXPANDED_HELD || 
        g_touchpad.state == TP_STATE_EXPANDED_IDLE) {
        
        shidp_send_mouse_click(SHIDP_BTN_LEFT);
        printf("Touchpad: left click (short)\n");
        
        /* Reset inactivity timer */
        reset_inactivity_timer();
    }
}

/* ============================================================================
 * Main event callback
 * ============================================================================ */

static void touchpad_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *indev = lv_event_get_indev(e);
    
    if (!indev) return;
    
    switch (code) {
        case LV_EVENT_PRESSED:
            handle_pressed(indev);
            break;
            
        case LV_EVENT_PRESSING:
            handle_pressing(indev);
            break;
            
        case LV_EVENT_RELEASED:
            handle_released();
            break;
            
        case LV_EVENT_SHORT_CLICKED:
            handle_short_clicked();
            break;
            
        default:
            break;
    }
}

/* ============================================================================
 * Initialize touchpad handling
 * ============================================================================ */

void starkpad_touchpad_init(starkpad_ui_t *ui)
{
    if (!ui) {
        return;
    }

    /* Initialize context */
    g_touchpad.ui = ui;
    g_touchpad.state = TP_STATE_COLLAPSED;
    g_touchpad.last_point.x = 0;
    g_touchpad.last_point.y = 0;
    g_touchpad.press_start_time = 0;
    g_touchpad.last_interaction_time = 0;
    g_touchpad.inactivity_timer = NULL;
    g_touchpad.hold_timer = NULL;
    g_touchpad.finger_moved = false;

    /* Register event handlers */
    if (ui->touchpad_area) {
        lv_obj_add_flag(ui->touchpad_area, LV_OBJ_FLAG_CLICKABLE);
        
        /* Single event callback handles all events */
        lv_obj_add_event_cb(ui->touchpad_area, touchpad_event_cb, LV_EVENT_PRESSED, NULL);
        lv_obj_add_event_cb(ui->touchpad_area, touchpad_event_cb, LV_EVENT_PRESSING, NULL);
        lv_obj_add_event_cb(ui->touchpad_area, touchpad_event_cb, LV_EVENT_RELEASED, NULL);
        lv_obj_add_event_cb(ui->touchpad_area, touchpad_event_cb, LV_EVENT_SHORT_CLICKED, NULL);
    }

    printf("Touchpad initialized: state=%s\n", state_name(g_touchpad.state));
}

/* ============================================================================
 * Public API (legacy compatibility)
 * ============================================================================ */

bool starkpad_touchpad_get_enabled(void)
{
    return (g_touchpad.state == TP_STATE_EXPANDED_HELD || 
            g_touchpad.state == TP_STATE_EXPANDED_IDLE);
}

void starkpad_touchpad_set_enabled(bool enabled)
{
    /* Manual enable/disable */
    if (enabled && g_touchpad.state == TP_STATE_COLLAPSED) {
        expand_touchpad();
        set_state(TP_STATE_EXPANDED_IDLE);
        reset_inactivity_timer();
    } else if (!enabled && (g_touchpad.state == TP_STATE_EXPANDED_HELD || 
                            g_touchpad.state == TP_STATE_EXPANDED_IDLE)) {
        collapse_touchpad();
        set_state(TP_STATE_COLLAPSED);
        cancel_all_timers();
    }
}

/* ============================================================================
 * Cleanup (optional - call on app exit)
 * ============================================================================ */

void starkpad_touchpad_cleanup(void)
{
    cancel_all_timers();
    g_touchpad.state = TP_STATE_COLLAPSED;
    printf("Touchpad cleaned up\n");
}
