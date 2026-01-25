#include "starkpad_action.h"
#include "shidp.h"
#include "../lib/cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <time.h>

/* ============================================================================
 * USB HID Keyboard Keycodes (from HID Usage Tables 1.12)
 * ============================================================================ */

typedef struct {
    const char *name;
    uint8_t keycode;
} keycode_entry_t;

/* HID keyboard keycodes lookup table */
static const keycode_entry_t g_keycodes[] = {
    /* Letters A-Z (0x04-0x1D) */
    {"A", 0x04}, {"B", 0x05}, {"C", 0x06}, {"D", 0x07},
    {"E", 0x08}, {"F", 0x09}, {"G", 0x0A}, {"H", 0x0B},
    {"I", 0x0C}, {"J", 0x0D}, {"K", 0x0E}, {"L", 0x0F},
    {"M", 0x10}, {"N", 0x11}, {"O", 0x12}, {"P", 0x13},
    {"Q", 0x14}, {"R", 0x15}, {"S", 0x16}, {"T", 0x17},
    {"U", 0x18}, {"V", 0x19}, {"W", 0x1A}, {"X", 0x1B},
    {"Y", 0x1C}, {"Z", 0x1D},
    
    /* Lowercase aliases */
    {"a", 0x04}, {"b", 0x05}, {"c", 0x06}, {"d", 0x07},
    {"e", 0x08}, {"f", 0x09}, {"g", 0x0A}, {"h", 0x0B},
    {"i", 0x0C}, {"j", 0x0D}, {"k", 0x0E}, {"l", 0x0F},
    {"m", 0x10}, {"n", 0x11}, {"o", 0x12}, {"p", 0x13},
    {"q", 0x14}, {"r", 0x15}, {"s", 0x16}, {"t", 0x17},
    {"u", 0x18}, {"v", 0x19}, {"w", 0x1A}, {"x", 0x1B},
    {"y", 0x1C}, {"z", 0x1D},
    
    /* Numbers 1-0 (0x1E-0x27) */
    {"1", 0x1E}, {"2", 0x1F}, {"3", 0x20}, {"4", 0x21},
    {"5", 0x22}, {"6", 0x23}, {"7", 0x24}, {"8", 0x25},
    {"9", 0x26}, {"0", 0x27},
    
    /* Special keys */
    {"ENTER", 0x28}, {"RETURN", 0x28},
    {"ESC", 0x29}, {"ESCAPE", 0x29},
    {"BACKSPACE", 0x2A}, {"BKSP", 0x2A},
    {"TAB", 0x2B},
    {"SPACE", 0x2C}, {" ", 0x2C},
    {"MINUS", 0x2D}, {"-", 0x2D},
    {"EQUAL", 0x2E}, {"=", 0x2E}, {"EQUALS", 0x2E}, {"PLUS", 0x2E},
    {"LEFT_BRACKET", 0x2F}, {"[", 0x2F}, {"LBRACKET", 0x2F},
    {"RIGHT_BRACKET", 0x30}, {"]", 0x30}, {"RBRACKET", 0x30},
    {"BACKSLASH", 0x31}, {"\\", 0x31},
    {"SEMICOLON", 0x33}, {";", 0x33},
    {"APOSTROPHE", 0x34}, {"'", 0x34}, {"QUOTE", 0x34},
    {"GRAVE", 0x35}, {"`", 0x35}, {"BACKTICK", 0x35},
    {"COMMA", 0x36}, {",", 0x36},
    {"PERIOD", 0x37}, {".", 0x37}, {"DOT", 0x37},
    {"SLASH", 0x38}, {"/", 0x38},
    {"CAPS", 0x39}, {"CAPSLOCK", 0x39}, {"CAPS_LOCK", 0x39},
    
    /* Function keys F1-F12 (0x3A-0x45) */
    {"F1", 0x3A}, {"F2", 0x3B}, {"F3", 0x3C}, {"F4", 0x3D},
    {"F5", 0x3E}, {"F6", 0x3F}, {"F7", 0x40}, {"F8", 0x41},
    {"F9", 0x42}, {"F10", 0x43}, {"F11", 0x44}, {"F12", 0x45},
    
    /* Extended function keys */
    {"F13", 0x68}, {"F14", 0x69}, {"F15", 0x6A}, {"F16", 0x6B},
    {"F17", 0x6C}, {"F18", 0x6D}, {"F19", 0x6E}, {"F20", 0x6F},
    {"F21", 0x70}, {"F22", 0x71}, {"F23", 0x72}, {"F24", 0x73},
    
    /* Control keys */
    {"PRINTSCREEN", 0x46}, {"PRTSC", 0x46}, {"PRINT_SCREEN", 0x46},
    {"SCROLLLOCK", 0x47}, {"SCROLL_LOCK", 0x47},
    {"PAUSE", 0x48}, {"BREAK", 0x48},
    {"INSERT", 0x49}, {"INS", 0x49},
    {"HOME", 0x4A},
    {"PAGE_UP", 0x4B}, {"PAGEUP", 0x4B}, {"PGUP", 0x4B},
    {"DELETE", 0x4C}, {"DEL", 0x4C},
    {"END", 0x4D},
    {"PAGE_DOWN", 0x4E}, {"PAGEDOWN", 0x4E}, {"PGDN", 0x4E},
    {"RIGHT", 0x4F}, {"ARROW_RIGHT", 0x4F},
    {"LEFT", 0x50}, {"ARROW_LEFT", 0x50},
    {"DOWN", 0x51}, {"ARROW_DOWN", 0x51},
    {"UP", 0x52}, {"ARROW_UP", 0x52},
    
    /* Numpad */
    {"NUMLOCK", 0x53}, {"NUM_LOCK", 0x53},
    {"NUMPAD_DIVIDE", 0x54}, {"KP_DIVIDE", 0x54},
    {"NUMPAD_MULTIPLY", 0x55}, {"KP_MULTIPLY", 0x55},
    {"NUMPAD_MINUS", 0x56}, {"KP_MINUS", 0x56},
    {"NUMPAD_PLUS", 0x57}, {"KP_PLUS", 0x57},
    {"NUMPAD_ENTER", 0x58}, {"KP_ENTER", 0x58},
    {"NUMPAD_1", 0x59}, {"KP_1", 0x59},
    {"NUMPAD_2", 0x5A}, {"KP_2", 0x5A},
    {"NUMPAD_3", 0x5B}, {"KP_3", 0x5B},
    {"NUMPAD_4", 0x5C}, {"KP_4", 0x5C},
    {"NUMPAD_5", 0x5D}, {"KP_5", 0x5D},
    {"NUMPAD_6", 0x5E}, {"KP_6", 0x5E},
    {"NUMPAD_7", 0x5F}, {"KP_7", 0x5F},
    {"NUMPAD_8", 0x60}, {"KP_8", 0x60},
    {"NUMPAD_9", 0x61}, {"KP_9", 0x61},
    {"NUMPAD_0", 0x62}, {"KP_0", 0x62},
    {"NUMPAD_PERIOD", 0x63}, {"NUMPAD_DOT", 0x63}, {"KP_DOT", 0x63},
    
    /* Application key */
    {"APP", 0x65}, {"APPLICATION", 0x65}, {"MENU", 0x65},
    
    /* Power key (system control, but often mapped here) */
    {"POWER", 0x66},
    
    /* Additional symbols (with Shift) - these send the base key */
    {"!", 0x1E}, /* Shift+1 */
    {"@", 0x1F}, /* Shift+2 */
    {"#", 0x20}, /* Shift+3 */
    {"$", 0x21}, /* Shift+4 */
    {"%", 0x22}, /* Shift+5 */
    {"^", 0x23}, /* Shift+6 */
    {"&", 0x24}, /* Shift+7 */
    {"*", 0x25}, /* Shift+8 */
    {"(", 0x26}, /* Shift+9 */
    {")", 0x27}, /* Shift+0 */
    {"_", 0x2D}, /* Shift+- */
    {"+", 0x2E}, /* Shift+= */
    {"{", 0x2F}, /* Shift+[ */
    {"}", 0x30}, /* Shift+] */
    {"|", 0x31}, /* Shift+\ */
    {":", 0x33}, /* Shift+; */
    {"\"", 0x34}, /* Shift+' */
    {"~", 0x35}, /* Shift+` */
    {"<", 0x36}, /* Shift+, */
    {">", 0x37}, /* Shift+. */
    {"?", 0x38}, /* Shift+/ */
    
    /* Modifier keys (as standalone keys, not modifiers) */
    {"LCTRL", 0xE0}, {"LSHIFT", 0xE1}, {"LALT", 0xE2}, {"LGUI", 0xE3},
    {"RCTRL", 0xE4}, {"RSHIFT", 0xE5}, {"RALT", 0xE6}, {"RGUI", 0xE7},
    
    /* Terminator */
    {NULL, 0}
};

/* ============================================================================
 * Modifier name to bitmask mapping
 * ============================================================================ */

typedef struct {
    const char *name;
    uint8_t mask;
} modifier_entry_t;

static const modifier_entry_t g_modifiers[] = {
    {"CTRL", SHIDP_MOD_LCTRL},
    {"LCTRL", SHIDP_MOD_LCTRL},
    {"RCTRL", SHIDP_MOD_RCTRL},
    {"SHIFT", SHIDP_MOD_LSHIFT},
    {"LSHIFT", SHIDP_MOD_LSHIFT},
    {"RSHIFT", SHIDP_MOD_RSHIFT},
    {"ALT", SHIDP_MOD_LALT},
    {"LALT", SHIDP_MOD_LALT},
    {"RALT", SHIDP_MOD_RALT},
    {"ALTGR", SHIDP_MOD_RALT},
    {"GUI", SHIDP_MOD_LGUI},
    {"LGUI", SHIDP_MOD_LGUI},
    {"RGUI", SHIDP_MOD_RGUI},
    {"WIN", SHIDP_MOD_LGUI},
    {"LWIN", SHIDP_MOD_LGUI},
    {"RWIN", SHIDP_MOD_RGUI},
    {"CMD", SHIDP_MOD_LGUI},
    {"LCMD", SHIDP_MOD_LGUI},
    {"RCMD", SHIDP_MOD_RGUI},
    {"META", SHIDP_MOD_LGUI},
    {"SUPER", SHIDP_MOD_LGUI},
    {NULL, 0}
};

/* ============================================================================
 * Media key name to usage code mapping
 * ============================================================================ */

typedef struct {
    const char *name;
    uint16_t usage;
} media_entry_t;

static const media_entry_t g_media_keys[] = {
    {"MEDIA_PLAY_PAUSE", SHIDP_MEDIA_PLAY_PAUSE},
    {"MEDIA_STOP", SHIDP_MEDIA_STOP},
    {"MEDIA_NEXT_TRACK", SHIDP_MEDIA_NEXT},
    {"MEDIA_PREV_TRACK", SHIDP_MEDIA_PREV},
    {"AUDIO_VOL_UP", SHIDP_MEDIA_VOL_UP},
    {"AUDIO_VOL_DOWN", SHIDP_MEDIA_VOL_DOWN},
    {"AUDIO_MUTE", SHIDP_MEDIA_MUTE},
    {"VOL_UP", SHIDP_MEDIA_VOL_UP},
    {"VOL_DOWN", SHIDP_MEDIA_VOL_DOWN},
    {"MUTE", SHIDP_MEDIA_MUTE},
    {"PLAY", SHIDP_MEDIA_PLAY_PAUSE},
    {"PAUSE", SHIDP_MEDIA_PLAY_PAUSE},
    {"STOP", SHIDP_MEDIA_STOP},
    {"NEXT", SHIDP_MEDIA_NEXT},
    {"PREV", SHIDP_MEDIA_PREV},
    {"CALC", 0x0192},       /* Calculator */
    {"CALCULATOR", 0x0192},
    {"BROWSER", 0x0196},    /* Browser */
    {"MAIL", 0x018A},       /* Mail */
    {"EMAIL", 0x018A},
    {NULL, 0}
};

/* ============================================================================
 * Lookup Functions
 * ============================================================================ */

static uint8_t lookup_keycode(const char *name)
{
    if (!name) return 0;
    
    for (int i = 0; g_keycodes[i].name != NULL; i++) {
        if (strcasecmp(g_keycodes[i].name, name) == 0) {
            return g_keycodes[i].keycode;
        }
    }
    
    return 0;
}

static uint8_t lookup_modifier(const char *name)
{
    if (!name) return 0;
    
    for (int i = 0; g_modifiers[i].name != NULL; i++) {
        if (strcasecmp(g_modifiers[i].name, name) == 0) {
            return g_modifiers[i].mask;
        }
    }
    
    return 0;
}

static uint16_t lookup_media_key(const char *name)
{
    if (!name) return 0;
    
    for (int i = 0; g_media_keys[i].name != NULL; i++) {
        if (strcasecmp(g_media_keys[i].name, name) == 0) {
            return g_media_keys[i].usage;
        }
    }
    
    return 0;
}

/* ============================================================================
 * Parse combined key string like "LGUI+T" or "CTRL+SHIFT+A"
 * ============================================================================ */

static int parse_combined_key(const char *key_str, uint8_t *modifiers, uint8_t *keycode)
{
    if (!key_str || !modifiers || !keycode) return -1;
    
    *modifiers = 0;
    *keycode = 0;
    
    /* Copy string for tokenization */
    char buffer[128];
    strncpy(buffer, key_str, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    
    /* Split by '+' */
    char *token = strtok(buffer, "+");
    while (token != NULL) {
        /* Trim whitespace */
        while (*token == ' ') token++;
        char *end = token + strlen(token) - 1;
        while (end > token && *end == ' ') *end-- = '\0';
        
        /* Check if it's a modifier */
        uint8_t mod = lookup_modifier(token);
        if (mod != 0) {
            *modifiers |= mod;
        } else {
            /* Try as a keycode - last non-modifier is the key */
            uint8_t kc = lookup_keycode(token);
            if (kc != 0) {
                *keycode = kc;
            }
        }
        
        token = strtok(NULL, "+");
    }
    
    return (*keycode != 0) ? 0 : -1;
}

/* ============================================================================
 * Execute Actions
 * ============================================================================ */

static void execute_key_action(const char *key, cJSON *modifiers_array)
{
    // #region agent log H4: execute_key_action entry
    FILE *log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
    if (log) {
        fprintf(log, "{\"timestamp\":%ld,\"location\":\"starkpad_action.c:301\",\"message\":\"execute_key_action entry\",\"data\":{\"key\":\"%s\"},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H4\"}\n", (long)(time(NULL)*1000), key ? key : "NULL");
        fclose(log);
    }
    // #endregion
    
    uint8_t mods = 0;
    uint8_t keycode = 0;
    
    /* Check if key contains combined modifiers (e.g., "LGUI+T") */
    if (key && strchr(key, '+') != NULL) {
        if (parse_combined_key(key, &mods, &keycode) == 0) {
            shidp_send_key_tap(mods, keycode);
            printf("execute_action: key=%s (combined) mods=0x%02X keycode=0x%02X\n", 
                   key, mods, keycode);
        }
        return;
    }
    
    /* Parse modifier array */
    if (modifiers_array && cJSON_IsArray(modifiers_array)) {
        int size = cJSON_GetArraySize(modifiers_array);
        for (int i = 0; i < size; i++) {
            cJSON *mod_item = cJSON_GetArrayItem(modifiers_array, i);
            if (cJSON_IsString(mod_item)) {
                mods |= lookup_modifier(mod_item->valuestring);
            }
        }
    }

    /* If the key itself is a modifier, send it as a modifier-only tap */
    if (key) {
        uint8_t direct_mod = lookup_modifier(key);
        if (direct_mod != 0) {
            mods |= direct_mod;
            shidp_send_key_tap(mods, 0);
            printf("execute_action: modifier key=%s mods=0x%02X\n", key, mods);
            return;
        }
    }
    
    /* Check for media key */
    if (key) {
        uint16_t media = lookup_media_key(key);
        if (media != 0) {
            shidp_send_media_tap(media);
            printf("execute_action: media=%s usage=0x%04X\n", key, media);
            return;
        }
        
        /* Regular keycode */
        keycode = lookup_keycode(key);
        // #region agent log H4: keycode lookup
        log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
        if (log) {
            fprintf(log, "{\"timestamp\":%ld,\"location\":\"starkpad_action.c:348\",\"message\":\"keycode lookup\",\"data\":{\"key\":\"%s\",\"keycode\":%d,\"mods\":%d},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H4\"}\n", (long)(time(NULL)*1000), key, keycode, mods);
            fclose(log);
        }
        // #endregion
        if (keycode != 0) {
            shidp_send_key_tap(mods, keycode);
            printf("execute_action: key=%s mods=0x%02X keycode=0x%02X\n", 
                   key, mods, keycode);
        } else {
            printf("execute_action: unknown key '%s'\n", key);
        }
    }
}

static void execute_text_action(const char *text)
{
    if (!text) return;
    
    printf("execute_action: text=\"%s\"\n", text);
    
    /* Type each character */
    for (const char *p = text; *p != '\0'; p++) {
        char c = *p;
        uint8_t mods = 0;
        uint8_t keycode = 0;
        
        /* Handle uppercase letters */
        if (c >= 'A' && c <= 'Z') {
            mods = SHIDP_MOD_LSHIFT;
            char lower[2] = {(char)tolower(c), '\0'};
            keycode = lookup_keycode(lower);
        }
        /* Handle lowercase letters and numbers */
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            char key[2] = {c, '\0'};
            keycode = lookup_keycode(key);
        }
        /* Handle special characters that need shift */
        else {
            switch (c) {
                case ' ': keycode = lookup_keycode("SPACE"); break;
                case '!': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("1"); break;
                case '@': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("2"); break;
                case '#': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("3"); break;
                case '$': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("4"); break;
                case '%': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("5"); break;
                case '^': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("6"); break;
                case '&': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("7"); break;
                case '*': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("8"); break;
                case '(': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("9"); break;
                case ')': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("0"); break;
                case '-': keycode = lookup_keycode("-"); break;
                case '_': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("-"); break;
                case '=': keycode = lookup_keycode("="); break;
                case '+': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("="); break;
                case '[': keycode = lookup_keycode("["); break;
                case '{': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("["); break;
                case ']': keycode = lookup_keycode("]"); break;
                case '}': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("]"); break;
                case '\\': keycode = lookup_keycode("\\"); break;
                case '|': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("\\"); break;
                case ';': keycode = lookup_keycode(";"); break;
                case ':': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode(";"); break;
                case '\'': keycode = lookup_keycode("'"); break;
                case '"': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("'"); break;
                case '`': keycode = lookup_keycode("`"); break;
                case '~': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("`"); break;
                case ',': keycode = lookup_keycode(","); break;
                case '<': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode(","); break;
                case '.': keycode = lookup_keycode("."); break;
                case '>': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("."); break;
                case '/': keycode = lookup_keycode("/"); break;
                case '?': mods = SHIDP_MOD_LSHIFT; keycode = lookup_keycode("/"); break;
                case '\n': keycode = lookup_keycode("ENTER"); break;
                case '\t': keycode = lookup_keycode("TAB"); break;
                default:
                    continue; /* Skip unknown characters */
            }
        }
        
        if (keycode != 0) {
            shidp_send_key_tap(mods, keycode);
            usleep(20000); /* 20ms between characters for reliability */
        }
    }
}

/* ============================================================================
 * Public API
 * ============================================================================ */

void execute_action(const char *action_json)
{
    if (!action_json) {
        printf("execute_action: <null>\n");
        return;
    }
    
    /* Parse JSON action */
    cJSON *root = cJSON_Parse(action_json);
    if (!root) {
        printf("execute_action: invalid JSON: %s\n", action_json);
        return;
    }
    
    /* Get action type */
    cJSON *type = cJSON_GetObjectItem(root, "t");
    if (!type || !cJSON_IsString(type)) {
        printf("execute_action: missing or invalid type\n");
        cJSON_Delete(root);
        return;
    }
    
    const char *type_str = type->valuestring;
    
    /* Handle different action types */
    if (strcmp(type_str, "key") == 0) {
        cJSON *key = cJSON_GetObjectItem(root, "k");
        cJSON *mods = cJSON_GetObjectItem(root, "m");
        
        if (key && cJSON_IsString(key)) {
            execute_key_action(key->valuestring, mods);
        }
    }
    else if (strcmp(type_str, "text") == 0) {
        cJSON *text = cJSON_GetObjectItem(root, "k");
        
        if (text && cJSON_IsString(text)) {
            execute_text_action(text->valuestring);
        }
    }
    else if (strcmp(type_str, "layer") == 0) {
        /* Layer switching is handled by the UI, not SHIDP */
        cJSON *layer = cJSON_GetObjectItem(root, "k");
        if (layer && cJSON_IsString(layer)) {
            printf("execute_action: layer switch to %s (UI handles this)\n", 
                   layer->valuestring);
        }
    }
    else if (strcmp(type_str, "mouse") == 0) {
        cJSON *btn = cJSON_GetObjectItem(root, "button");
        if (btn && cJSON_IsNumber(btn)) {
            uint8_t button = (uint8_t)btn->valueint;
            shidp_send_mouse_click(button);
            printf("execute_action: mouse click button=%d\n", button);
        }
    }
    else {
        printf("execute_action: unknown type '%s'\n", type_str);
    }
    
    cJSON_Delete(root);
}

void execute_action_obj(cJSON *action)
{
    if (!action) {
        return;
    }
    
    /* Serialize to string and use the main function */
    char *json_str = cJSON_PrintUnformatted(action);
    if (json_str) {
        execute_action(json_str);
        free(json_str);
    }
}
