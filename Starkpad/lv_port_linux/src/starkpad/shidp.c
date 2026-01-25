/**
 * SHIDP v1.1 - Serial Human Interface Device Protocol
 * 
 * This implementation sends raw serial frames directly to /dev/ttyHS1
 * which connects to the UNO Q MCU, which forwards them to the RP2040.
 * 
 * Flow: Linux → /dev/ttyHS1 → MCU Serial1 → MCU Pin 1 TX → RP2040 → USB HID
 */

#include "shidp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <time.h>

/* Serial port configuration */
#define SERIAL_PORT "/dev/ttyHS1"
#define SERIAL_BAUD B115200

/* Static state */
static int serial_fd = -1;
static bool warned_no_serial = false;

/* ============================================================================
 * Serial port initialization
 * ============================================================================ */

/**
 * @brief Open and configure serial port for raw binary communication
 */
static int serial_open(const char *port) {
    int fd = open(port, O_WRONLY | O_NOCTTY | O_NDELAY);
    if (fd < 0) {
        perror("SHIDP: Failed to open serial port");
        return -1;
    }
    
    /* Configure serial port */
    struct termios options;
    if (tcgetattr(fd, &options) != 0) {
        perror("SHIDP: tcgetattr failed");
        close(fd);
        return -1;
    }
    
    /* Set baud rate */
    cfsetispeed(&options, SERIAL_BAUD);
    cfsetospeed(&options, SERIAL_BAUD);
    
    /* 8N1: 8 data bits, no parity, 1 stop bit */
    options.c_cflag &= ~PARENB;  /* No parity */
    options.c_cflag &= ~CSTOPB;  /* 1 stop bit */
    options.c_cflag &= ~CSIZE;   /* Clear size bits */
    options.c_cflag |= CS8;      /* 8 data bits */
    
    /* Raw mode - no processing */
    options.c_cflag |= (CLOCAL | CREAD);
    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL | INLCR);
    options.c_oflag &= ~OPOST;
    
    /* Disable hardware flow control */
    options.c_cflag &= ~CRTSCTS;
    
    /* Apply settings */
    if (tcsetattr(fd, TCSANOW, &options) != 0) {
        perror("SHIDP: tcsetattr failed");
        close(fd);
        return -1;
    }
    
    /* Flush any pending data */
    tcflush(fd, TCIOFLUSH);
    
    return fd;
}

/* ============================================================================
 * Public API
 * ============================================================================ */

/**
 * @brief Initialize SHIDP serial communication
 */
int shidp_init(const char *serial_port) {
    const char *port = (serial_port != NULL && serial_port[0] != '\0') 
                       ? serial_port 
                       : SERIAL_PORT;
    
    // #region agent log H1: SHIDP init entry
    FILE *log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:88\",\"message\":\"shidp_init entry\",\"data\":{\"port\":\"%s\",\"serial_fd_before\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H1\"}\n", (long)(time(NULL)*1000), port, serial_fd);
        fclose(log);
    }
    // #endregion
    
    warned_no_serial = false;
    
    /* Close existing connection if any */
    if (serial_fd >= 0) {
        close(serial_fd);
        serial_fd = -1;
    }
    
    // #region agent log H1: Check arduino-router status
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        FILE *router_check = popen("systemctl is-active arduino-router 2>&1", "r");
        char router_status[64] = {0};
        if (router_check) {
            fgets(router_status, sizeof(router_status), router_check);
            pclose(router_check);
        }
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:110\",\"message\":\"arduino-router check\",\"data\":{\"status\":\"%s\"},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H1\"}\n", (long)(time(NULL)*1000), router_status[0] ? router_status : "unknown");
        fclose(log);
    }
    // #endregion
    
    /* Open serial port */
    serial_fd = serial_open(port);
    if (serial_fd < 0) {
        // #region agent log H1: SHIDP init failed
        log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
        if (log) {
            fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:103\",\"message\":\"SHIDP init FAILED\",\"data\":{\"port\":\"%s\",\"errno\":%d,\"error\":\"%s\"},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H1\"}\n", (long)(time(NULL)*1000), port, errno, strerror(errno));
            fclose(log);
        }
        // #endregion
        fprintf(stderr, "SHIDP: Failed to open %s\n", port);
        fprintf(stderr, "  Make sure arduino-router service is STOPPED:\n");
        fprintf(stderr, "    sudo systemctl stop arduino-router\n");
        return -1;
    }
    
    // #region agent log H1: SHIDP init success
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:110\",\"message\":\"SHIDP init SUCCESS\",\"data\":{\"port\":\"%s\",\"serial_fd\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H1\"}\n", (long)(time(NULL)*1000), port, serial_fd);
        fclose(log);
    }
    // #endregion
    
    printf("SHIDP: Connected to %s at 115200 baud\n", port);
    
    /* Send initial release to clear any stuck keys */
    shidp_release_all();
    
    return 0;
}

/**
 * @brief Deinitialize SHIDP communication
 */
void shidp_deinit(void) {
    if (serial_fd >= 0) {
        /* Release everything before closing */
        shidp_release_all();
        
        close(serial_fd);
        serial_fd = -1;
        printf("SHIDP: Serial port closed\n");
    }
}

/**
 * @brief Calculate XOR checksum for frame bytes 0-6
 */
uint8_t shidp_calculate_checksum(const shidp_frame_t *frame) {
    const uint8_t *bytes = (const uint8_t *)frame;
    uint8_t cs = 0;
    
    for (int i = 0; i < 7; i++) {
        cs ^= bytes[i];
    }
    
    return cs;
}

/**
 * @brief Send a raw SHIDP frame via serial
 */
int shidp_send_frame(shidp_frame_t *frame) {
    if (frame == NULL) {
        return -1;
    }
    
    // #region agent log H6: serial_fd check
    FILE *log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:149\",\"message\":\"send_frame entry\",\"data\":{\"serial_fd\":%d,\"frame_type\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000), serial_fd, frame ? frame->type : -1);
        fclose(log);
    }
    // #endregion
    
    if (serial_fd < 0) {
        if (!warned_no_serial) {
            fprintf(stderr, "SHIDP: Serial not connected (frame dropped)\n");
            warned_no_serial = true;
        }
        // #region agent log H6: serial not connected
        log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
        if (log) {
            fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:159\",\"message\":\"SERIAL NOT CONNECTED\",\"data\":{\"serial_fd\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000), serial_fd);
            fclose(log);
        }
        // #endregion
        return -1;
    }
    
    /* Set sync byte and calculate checksum */
    frame->sync = SHIDP_SYNC_BYTE;
    frame->checksum = shidp_calculate_checksum(frame);
    
    /* Write raw bytes directly to serial */
    // #region agent log H6: before write
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:167\",\"message\":\"before write\",\"data\":{\"serial_fd\":%d,\"expected_size\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000), serial_fd, SHIDP_FRAME_SIZE);
        fclose(log);
    }
    // #endregion
    
    ssize_t written = write(serial_fd, frame, SHIDP_FRAME_SIZE);
    int write_errno = errno;
    
    // #region agent log H6: after write
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:168\",\"message\":\"after write\",\"data\":{\"written\":%d,\"expected\":%d,\"errno\":%d,\"error\":\"%s\"},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000), (int)written, SHIDP_FRAME_SIZE, write_errno, strerror(write_errno));
        fclose(log);
    }
    // #endregion
    
    if (written != SHIDP_FRAME_SIZE) {
        fprintf(stderr, "SHIDP: Write failed (wrote %zd of %d bytes)\n", 
                written, SHIDP_FRAME_SIZE);
        // #region agent log H6: write failed
        log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
        if (log) {
            fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:170\",\"message\":\"WRITE FAILED\",\"data\":{\"written\":%d,\"expected\":%d,\"errno\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000), (int)written, SHIDP_FRAME_SIZE, write_errno);
            fclose(log);
        }
        // #endregion
        return -1;
    }
    
    /* Ensure data is transmitted */
    tcdrain(serial_fd);
    
    // #region agent log H6: tcdrain complete
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:178\",\"message\":\"tcdrain complete\",\"data\":{\"success\":true},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H6\"}\n", (long)(time(NULL)*1000));
        fclose(log);
    }
    // #endregion
    
    return 0;
}

/**
 * @brief Send a keyboard action
 */
int shidp_send_key(uint8_t modifiers, uint8_t keycode, shidp_action_t action) {
    shidp_frame_t frame = {0};
    
    frame.type = SHIDP_TYPE_KEY;
    frame.action = action;
    frame.p1 = modifiers;
    frame.p2 = keycode;
    frame.p3 = 0;
    frame.p4 = 0;
    
    return shidp_send_frame(&frame);
}

/**
 * @brief Send a keyboard tap (press then release)
 */
int shidp_send_key_tap(uint8_t modifiers, uint8_t keycode) {
    // #region agent log H5: SHIDP send key tap
    FILE *log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:199\",\"message\":\"shidp_send_key_tap\",\"data\":{\"modifiers\":%d,\"keycode\":%d,\"serial_fd\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H5\"}\n", (long)(time(NULL)*1000), modifiers, keycode, serial_fd);
        fclose(log);
    }
    // #endregion
    int result = shidp_send_key(modifiers, keycode, SHIDP_ACTION_TAP);
    // #region agent log H5: SHIDP send result
    log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"shidp.c:200\",\"message\":\"shidp_send_key_tap result\",\"data\":{\"result\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H5\"}\n", (long)(time(NULL)*1000), result);
        fclose(log);
    }
    // #endregion
    return result;
}

/**
 * @brief Send a mouse movement/button state
 */
int shidp_send_mouse(int8_t dx, int8_t dy, int8_t wheel, uint8_t buttons) {
    shidp_frame_t frame = {0};
    
    frame.type = SHIDP_TYPE_MOUSE;
    frame.action = 0; /* Mouse frames use state-based reporting */
    frame.p1 = (uint8_t)dx;
    frame.p2 = (uint8_t)dy;
    frame.p3 = (uint8_t)wheel;
    frame.p4 = buttons;
    
    return shidp_send_frame(&frame);
}

/**
 * @brief Send a mouse click (press then release)
 */
int shidp_send_mouse_click(uint8_t button) {
    int ret;
    
    /* Press */
    ret = shidp_send_mouse(0, 0, 0, button);
    if (ret != 0) return ret;
    
    /* Small delay for host to register */
    usleep(10000); /* 10ms */
    
    /* Release */
    ret = shidp_send_mouse(0, 0, 0, 0);
    
    return ret;
}

/**
 * @brief Send a media key action
 */
int shidp_send_media(uint16_t usage_code, shidp_action_t action) {
    shidp_frame_t frame = {0};
    
    frame.type = SHIDP_TYPE_MEDIA;
    frame.action = action;
    frame.p1 = (uint8_t)(usage_code & 0xFF);        /* Low byte */
    frame.p2 = (uint8_t)((usage_code >> 8) & 0xFF); /* High byte */
    frame.p3 = 0;
    frame.p4 = 0;
    
    return shidp_send_frame(&frame);
}

/**
 * @brief Send a media key tap
 */
int shidp_send_media_tap(uint16_t usage_code) {
    return shidp_send_media(usage_code, SHIDP_ACTION_TAP);
}

/**
 * @brief Release all HID inputs
 */
int shidp_release_all(void) {
    int ret = 0;
    
    /* Release all keyboard keys */
    shidp_frame_t kbd_release = {0};
    kbd_release.type = SHIDP_TYPE_KEY;
    kbd_release.action = SHIDP_ACTION_UP;
    /* All zeros = release all */
    if (shidp_send_frame(&kbd_release) != 0) ret = -1;
    
    /* Release all mouse buttons */
    if (shidp_send_mouse(0, 0, 0, 0) != 0) ret = -1;
    
    /* Release media */
    shidp_frame_t media_release = {0};
    media_release.type = SHIDP_TYPE_MEDIA;
    media_release.action = SHIDP_ACTION_UP;
    if (shidp_send_frame(&media_release) != 0) ret = -1;
    
    return ret;
}
