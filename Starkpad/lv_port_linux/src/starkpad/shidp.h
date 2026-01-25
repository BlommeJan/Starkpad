#ifndef SHIDP_H
#define SHIDP_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * SHIDP v1.1 - Serial Human Interface Device Protocol
 * 
 * Fixed 8-byte frame format:
 * [SYNC=0xAA] [TYPE] [ACTION] [P1] [P2] [P3] [P4] [CHECKSUM]
 * 
 * Checksum = XOR of bytes 0-6
 */

/* Sync byte - always 0xAA */
#define SHIDP_SYNC_BYTE     0xAA

/* Frame size - always 8 bytes */
#define SHIDP_FRAME_SIZE    8

/* Default baud rate */
#define SHIDP_BAUD_RATE     460800

/**
 * @brief SHIDP frame types (byte 1)
 */
typedef enum {
    SHIDP_TYPE_KEY      = 0x01,   /* Keyboard */
    SHIDP_TYPE_MOUSE    = 0x02,   /* Mouse */
    SHIDP_TYPE_MEDIA    = 0x03,   /* Consumer control (volume/playback) */
    SHIDP_TYPE_MACRO    = 0x04,   /* Marker frames, no HID output */
} shidp_type_t;

/**
 * @brief SHIDP action types (byte 2)
 */
typedef enum {
    SHIDP_ACTION_TAP    = 0x00,   /* Press then release */
    SHIDP_ACTION_DOWN   = 0x01,   /* Press and hold */
    SHIDP_ACTION_UP     = 0x02,   /* Release */
} shidp_action_t;

/**
 * @brief Keyboard modifier bitmask (P1 for KEY type)
 */
typedef enum {
    SHIDP_MOD_LCTRL     = 0x01,
    SHIDP_MOD_LSHIFT    = 0x02,
    SHIDP_MOD_LALT      = 0x04,
    SHIDP_MOD_LGUI      = 0x08,
    SHIDP_MOD_RCTRL     = 0x10,
    SHIDP_MOD_RSHIFT    = 0x20,
    SHIDP_MOD_RALT      = 0x40,
    SHIDP_MOD_RGUI      = 0x80,
} shidp_modifier_t;

/**
 * @brief Mouse button bitmask (P4 for MOUSE type)
 */
typedef enum {
    SHIDP_BTN_LEFT      = 0x01,
    SHIDP_BTN_RIGHT     = 0x02,
    SHIDP_BTN_MIDDLE    = 0x04,
    SHIDP_BTN_BACK      = 0x08,
    SHIDP_BTN_FORWARD   = 0x10,
} shidp_button_t;

/**
 * @brief Common media key usage codes (16-bit, little endian in P1:P2)
 */
#define SHIDP_MEDIA_PLAY_PAUSE  0x00CD
#define SHIDP_MEDIA_STOP        0x00B7
#define SHIDP_MEDIA_NEXT        0x00B5
#define SHIDP_MEDIA_PREV        0x00B6
#define SHIDP_MEDIA_VOL_UP      0x00E9
#define SHIDP_MEDIA_VOL_DOWN    0x00EA
#define SHIDP_MEDIA_MUTE        0x00E2

/**
 * @brief SHIDP 8-byte frame structure
 */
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

/**
 * @brief Initialize SHIDP communication
 * @param serial_port Path to serial port (e.g., "/dev/ttyUSB0")
 * @return 0 on success, -1 on failure
 */
int shidp_init(const char * serial_port);

/**
 * @brief Deinitialize SHIDP communication
 */
void shidp_deinit(void);

/**
 * @brief Calculate XOR checksum for frame bytes 0-6
 * @param frame Pointer to frame
 * @return Calculated checksum
 */
uint8_t shidp_calculate_checksum(const shidp_frame_t * frame);

/**
 * @brief Send a raw SHIDP frame
 * @param frame Frame to send (checksum will be calculated)
 * @return 0 on success, -1 on failure
 */
int shidp_send_frame(shidp_frame_t * frame);

/**
 * @brief Send a keyboard action
 * @param modifiers Modifier bitmask (SHIDP_MOD_*)
 * @param keycode USB HID keycode
 * @param action SHIDP_ACTION_TAP, DOWN, or UP
 * @return 0 on success, -1 on failure
 */
int shidp_send_key(uint8_t modifiers, uint8_t keycode, shidp_action_t action);

/**
 * @brief Send a keyboard tap (press then release)
 * @param modifiers Modifier bitmask
 * @param keycode USB HID keycode
 * @return 0 on success, -1 on failure
 */
int shidp_send_key_tap(uint8_t modifiers, uint8_t keycode);

/**
 * @brief Send a mouse movement/button state
 * @param dx X delta (-127 to +127)
 * @param dy Y delta (-127 to +127)
 * @param wheel Scroll wheel delta (-127 to +127)
 * @param buttons Button bitmask (SHIDP_BTN_*)
 * @return 0 on success, -1 on failure
 */
int shidp_send_mouse(int8_t dx, int8_t dy, int8_t wheel, uint8_t buttons);

/**
 * @brief Send a mouse click (press then release)
 * @param button Button to click (SHIDP_BTN_*)
 * @return 0 on success, -1 on failure
 */
int shidp_send_mouse_click(uint8_t button);

/**
 * @brief Send a media key action
 * @param usage_code 16-bit HID Consumer usage code
 * @param action SHIDP_ACTION_TAP, DOWN, or UP
 * @return 0 on success, -1 on failure
 */
int shidp_send_media(uint16_t usage_code, shidp_action_t action);

/**
 * @brief Send a media key tap
 * @param usage_code 16-bit HID Consumer usage code
 * @return 0 on success, -1 on failure
 */
int shidp_send_media_tap(uint16_t usage_code);

/**
 * @brief Release all HID inputs (keyboard, mouse buttons, media)
 * Sends release frames for all subsystems
 * @return 0 on success, -1 on failure
 */
int shidp_release_all(void);

#endif /* SHIDP_H */
