/**
 * SHIDP Receiver Firmware for Seeed XIAO RP2040
 * 
 * Serial Human Interface Device Protocol v1.1
 * 
 * This firmware receives 8-byte SHIDP frames over UART and converts them
 * to USB HID reports (keyboard, mouse, consumer control).
 * 
 * Wiring:
 *   - Arduino UNO Q TX -> RP2040 D7 (RX)
 *   - Arduino UNO Q GND -> RP2040 GND
 *   - RP2040 USB -> PC
 * 
 * Board: Seeed XIAO RP2040
 * USB Stack: Adafruit TinyUSB (select in Tools menu)
 */

#include <Adafruit_TinyUSB.h>

/* ============================================================================
 * SHIDP Protocol Constants
 * ============================================================================ */

#define SHIDP_SYNC_BYTE     0xAA
#define SHIDP_FRAME_SIZE    8
#define SHIDP_BAUD_RATE     115200  /* Changed from 460800 for SoftwareSerial compatibility */

/* Debug options */
#define SHIDP_DEBUG         0
#define SHIDP_LED_INDICATOR 1

/* Frame types */
#define SHIDP_TYPE_KEY      0x01
#define SHIDP_TYPE_MOUSE    0x02
#define SHIDP_TYPE_MEDIA    0x03
#define SHIDP_TYPE_MACRO    0x04

/* Actions */
#define SHIDP_ACTION_TAP    0x00
#define SHIDP_ACTION_DOWN   0x01
#define SHIDP_ACTION_UP     0x02

/* Keyboard modifier masks */
#define SHIDP_MOD_LCTRL     0x01
#define SHIDP_MOD_LSHIFT    0x02
#define SHIDP_MOD_LALT      0x04
#define SHIDP_MOD_LGUI      0x08
#define SHIDP_MOD_RCTRL     0x10
#define SHIDP_MOD_RSHIFT    0x20
#define SHIDP_MOD_RALT      0x40
#define SHIDP_MOD_RGUI      0x80

/* Mouse button masks */
#define SHIDP_BTN_LEFT      0x01
#define SHIDP_BTN_RIGHT     0x02
#define SHIDP_BTN_MIDDLE    0x04
#define SHIDP_BTN_BACK      0x08
#define SHIDP_BTN_FORWARD   0x10

/* Safety watchdog timeout (ms) - release all if no valid frame received */
#define WATCHDOG_TIMEOUT_MS 80

/* TAP action key press duration (ms) */
#define TAP_PRESS_DURATION_MS 10

/* ============================================================================
 * USB HID Report Descriptors
 * ============================================================================ */

/* HID report descriptor for keyboard + mouse + consumer */
uint8_t const desc_hid_report[] = {
  TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(1)),
  TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(2)),
  TUD_HID_REPORT_DESC_CONSUMER(HID_REPORT_ID(3))
};

/* USB HID instance */
Adafruit_USBD_HID usb_hid(desc_hid_report, sizeof(desc_hid_report), HID_ITF_PROTOCOL_NONE, 2, false);

/* ============================================================================
 * SHIDP Frame Structure
 * ============================================================================ */

typedef struct __attribute__((packed)) {
    uint8_t sync;       /* Always 0xAA */
    uint8_t type;       /* Frame type */
    uint8_t action;     /* Action (tap/down/up) */
    uint8_t p1;         /* Payload byte 1 */
    uint8_t p2;         /* Payload byte 2 */
    uint8_t p3;         /* Payload byte 3 */
    uint8_t p4;         /* Payload byte 4 */
    uint8_t checksum;   /* XOR of bytes 0-6 */
} shidp_frame_t;

/* ============================================================================
 * State Variables
 * ============================================================================ */

/* Frame parsing state machine */
enum ParseState {
    STATE_SEARCH_SYNC,
    STATE_COLLECT_REST
};

static ParseState g_parse_state = STATE_SEARCH_SYNC;
static uint8_t g_frame_buffer[SHIDP_FRAME_SIZE];
static uint8_t g_frame_index = 0;

/* Timing */
static unsigned long g_last_valid_frame_time = 0;

/* Current HID state (for tracking held keys) */
static uint8_t g_kbd_modifiers = 0;
static uint8_t g_kbd_keycodes[6] = {0};
static uint8_t g_mouse_buttons = 0;

/* Statistics */
static unsigned long g_frames_received = 0;
static unsigned long g_frames_invalid = 0;

/* ============================================================================
 * Checksum Calculation
 * ============================================================================ */

uint8_t calculate_checksum(const uint8_t* data, size_t len) {
    uint8_t cs = 0;
    for (size_t i = 0; i < len; i++) {
        cs ^= data[i];
    }
    return cs;
}

bool validate_frame(const shidp_frame_t* frame) {
    /* Check sync byte */
    if (frame->sync != SHIDP_SYNC_BYTE) {
        return false;
    }
    
    /* Calculate checksum of bytes 0-6 */
    uint8_t expected_cs = calculate_checksum((const uint8_t*)frame, 7);
    
    return (frame->checksum == expected_cs);
}

/* ============================================================================
 * USB HID Report Functions
 * ============================================================================ */

void send_keyboard_report(uint8_t modifiers, uint8_t* keycodes) {
    if (!usb_hid.ready()) {
        return;
    }
    /* Standard 6KRO keyboard report: modifier + reserved + 6 keycodes */
    uint8_t report[8] = {0};
    report[0] = modifiers;
    report[1] = 0; /* Reserved */
    for (int i = 0; i < 6; i++) {
        report[2 + i] = keycodes[i];
    }
    
    usb_hid.sendReport(1, report, sizeof(report));
}

void send_mouse_report(int8_t dx, int8_t dy, int8_t wheel, uint8_t buttons) {
    if (!usb_hid.ready()) {
        return;
    }
    /* Mouse report: buttons, dx, dy, wheel */
    hid_mouse_report_t report = {0};
    report.buttons = buttons;
    report.x = dx;
    report.y = dy;
    report.wheel = wheel;
    
    usb_hid.sendReport(2, &report, sizeof(report));
}

void send_consumer_report(uint16_t usage_code) {
    if (!usb_hid.ready()) {
        return;
    }
    usb_hid.sendReport(3, &usage_code, sizeof(usage_code));
}

void release_all(void) {
    /* Release all keyboard keys */
    memset(g_kbd_keycodes, 0, sizeof(g_kbd_keycodes));
    g_kbd_modifiers = 0;
    send_keyboard_report(0, g_kbd_keycodes);
    
    /* Release all mouse buttons */
    g_mouse_buttons = 0;
    send_mouse_report(0, 0, 0, 0);
    
    /* Release consumer control */
    send_consumer_report(0);
}

/* ============================================================================
 * SHIDP Frame Handlers
 * ============================================================================ */

void handle_keyboard_frame(const shidp_frame_t* frame) {
    uint8_t modifiers = frame->p1;
    uint8_t keycode = frame->p2;
    
    switch (frame->action) {
        case SHIDP_ACTION_TAP:
            /* Press with modifier and key */
            g_kbd_modifiers = modifiers;
            g_kbd_keycodes[0] = keycode;
            send_keyboard_report(g_kbd_modifiers, g_kbd_keycodes);
            
            /* Brief delay */
            delay(TAP_PRESS_DURATION_MS);
            
            /* Release */
            g_kbd_modifiers = 0;
            g_kbd_keycodes[0] = 0;
            send_keyboard_report(0, g_kbd_keycodes);
            break;
            
        case SHIDP_ACTION_DOWN:
            /* Press and hold */
            g_kbd_modifiers = modifiers;
            if (keycode != 0) {
                /* Add keycode to held keys (find first empty slot) */
                for (int i = 0; i < 6; i++) {
                    if (g_kbd_keycodes[i] == 0 || g_kbd_keycodes[i] == keycode) {
                        g_kbd_keycodes[i] = keycode;
                        break;
                    }
                }
            }
            send_keyboard_report(g_kbd_modifiers, g_kbd_keycodes);
            break;
            
        case SHIDP_ACTION_UP:
            /* Release - if keycode is 0, release all */
            if (keycode == 0 && modifiers == 0) {
                /* Release all keyboard state */
                g_kbd_modifiers = 0;
                memset(g_kbd_keycodes, 0, sizeof(g_kbd_keycodes));
            } else {
                /* Release specific key */
                g_kbd_modifiers &= ~modifiers;
                for (int i = 0; i < 6; i++) {
                    if (g_kbd_keycodes[i] == keycode) {
                        g_kbd_keycodes[i] = 0;
                        break;
                    }
                }
            }
            send_keyboard_report(g_kbd_modifiers, g_kbd_keycodes);
            break;
    }
}

void handle_mouse_frame(const shidp_frame_t* frame) {
    /* Mouse frames are state-based */
    int8_t dx = (int8_t)frame->p1;
    int8_t dy = (int8_t)frame->p2;
    int8_t wheel = (int8_t)frame->p3;
    uint8_t buttons = frame->p4;
    
    /* Update button state */
    g_mouse_buttons = buttons;
    
    /* Send report */
    send_mouse_report(dx, dy, wheel, buttons);
}

void handle_media_frame(const shidp_frame_t* frame) {
    uint16_t usage_code = frame->p1 | (frame->p2 << 8);
    
    switch (frame->action) {
        case SHIDP_ACTION_TAP:
            /* Press */
            send_consumer_report(usage_code);
            delay(TAP_PRESS_DURATION_MS);
            /* Release */
            send_consumer_report(0);
            break;
            
        case SHIDP_ACTION_DOWN:
            send_consumer_report(usage_code);
            break;
            
        case SHIDP_ACTION_UP:
            send_consumer_report(0);
            break;
    }
}

void process_frame(const shidp_frame_t* frame) {
    /* Validate checksum */
    if (!validate_frame(frame)) {
        g_frames_invalid++;
        return;
    }
    
    /* Update watchdog timer */
    g_last_valid_frame_time = millis();
    g_frames_received++;

#if SHIDP_DEBUG
    Serial.print("Frame: type=");
    Serial.print(frame->type, HEX);
    Serial.print(" action=");
    Serial.print(frame->action, HEX);
    Serial.print(" p1=");
    Serial.print(frame->p1, HEX);
    Serial.print(" p2=");
    Serial.print(frame->p2, HEX);
    Serial.print(" p3=");
    Serial.print(frame->p3, HEX);
    Serial.print(" p4=");
    Serial.println(frame->p4, HEX);
#endif
    
    /* Dispatch by type */
    switch (frame->type) {
        case SHIDP_TYPE_KEY:
            handle_keyboard_frame(frame);
            break;
            
        case SHIDP_TYPE_MOUSE:
            handle_mouse_frame(frame);
            break;
            
        case SHIDP_TYPE_MEDIA:
            handle_media_frame(frame);
            break;
            
        case SHIDP_TYPE_MACRO:
            /* MACRO frames are informational only, no HID output */
            break;
            
        default:
            /* Unknown type, ignore */
            break;
    }
}

/* ============================================================================
 * Frame Parser (State Machine)
 * ============================================================================ */

void parse_serial_byte(uint8_t byte) {
    switch (g_parse_state) {
        case STATE_SEARCH_SYNC:
            if (byte == SHIDP_SYNC_BYTE) {
                /* Found sync, start collecting frame */
                g_frame_buffer[0] = byte;
                g_frame_index = 1;
                g_parse_state = STATE_COLLECT_REST;
            }
            break;
            
        case STATE_COLLECT_REST:
            g_frame_buffer[g_frame_index++] = byte;
            
            if (g_frame_index >= SHIDP_FRAME_SIZE) {
                /* Frame complete, process it */
                process_frame((const shidp_frame_t*)g_frame_buffer);
                
                /* Reset state machine */
                g_parse_state = STATE_SEARCH_SYNC;
                g_frame_index = 0;
            }
            break;
    }
}

/* ============================================================================
 * Watchdog Safety Check
 * ============================================================================ */

void check_watchdog(void) {
    unsigned long now = millis();
    unsigned long elapsed = now - g_last_valid_frame_time;
    
    /* If no valid frame received within timeout, release everything */
    if (elapsed >= WATCHDOG_TIMEOUT_MS) {
        /* Only release if something is held */
        if (g_kbd_modifiers != 0 || 
            g_kbd_keycodes[0] != 0 || 
            g_mouse_buttons != 0) {
            release_all();
        }
        
        /* Reset timer to avoid repeated releases */
        g_last_valid_frame_time = now;
    }
}

/* ============================================================================
 * Arduino Setup and Loop
 * ============================================================================ */

void setup() {
    /* Initialize USB HID */
    usb_hid.begin();
    
    /* Wait for USB to be ready */
    while (!TinyUSBDevice.mounted()) {
        delay(1);
    }
    
    /* Send initial release to clear any potential stuck state */
    release_all();

#if SHIDP_LED_INDICATOR
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
#endif
    
    /* Initialize Serial1 for SHIDP communication */
    /* On XIAO RP2040: TX = D6 (GPIO0), RX = D7 (GPIO1) */
    Serial1.begin(SHIDP_BAUD_RATE);
    
    /* Initialize watchdog timer */
    g_last_valid_frame_time = millis();
    
    /* Debug output on USB Serial (optional) */
    Serial.begin(115200);
    Serial.println("SHIDP Receiver v1.1 Ready");
    Serial.print("Baud rate: ");
    Serial.println(SHIDP_BAUD_RATE);
}

void loop() {
    /* Process all available serial bytes */
    while (Serial1.available()) {
        uint8_t byte = Serial1.read();
        parse_serial_byte(byte);
    }
    
    /* Check watchdog timeout */
    check_watchdog();

#if SHIDP_LED_INDICATOR
    /* LED on when frames are arriving */
    if (millis() - g_last_valid_frame_time < 200) {
        digitalWrite(LED_BUILTIN, HIGH);
    } else {
        digitalWrite(LED_BUILTIN, LOW);
    }
#endif
    
    /* Optional: periodic stats output (every 5 seconds) */
    static unsigned long last_stats_time = 0;
    if (millis() - last_stats_time >= 5000) {
        last_stats_time = millis();
        Serial.print("Frames: ");
        Serial.print(g_frames_received);
        Serial.print(" Invalid: ");
        Serial.println(g_frames_invalid);
    }
}
