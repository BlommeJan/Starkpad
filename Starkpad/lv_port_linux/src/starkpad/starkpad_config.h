#ifndef STARKPAD_CONFIG_H
#define STARKPAD_CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Config file path */
#define STARKPAD_CONFIG_PATH "/home/arduino/Starkpad/lv_port_linux/ui-config/config.json"

/* ============================================================================
 * Layout Constants (per spec: 1920x720 frame)
 * ============================================================================ */
#define SCREEN_W            1920
#define SCREEN_H            720

/* Navigation columns */
#define CATEGORY_COL_W      120
#define CATEGORY_COL_H      720
#define SUBCATEGORY_COL_W   120
#define SUBCATEGORY_COL_H   720

/* Category/Subcategory cells */
#define NAV_CELL_W          120
#define NAV_CELL_H          120

/* Touchpad */
#define TOUCHPAD_CLOSED_W   227
#define TOUCHPAD_OPEN_W     467
#define TOUCHPAD_H          720
#define TOUCHPAD_ANIM_MS    150

/* Macro grid */
#define MACRO_GRID_W        1440
#define MACRO_GRID_H        600
#define MACRO_GRID_Y        120   /* Container position from top */
#define MACRO_GRID_GAP      13    /* Gap between subcategory col and grid */
#define GRID_COLS           12
#define GRID_ROWS           5
#define GRID_SLOTS          (GRID_COLS * GRID_ROWS)  /* 60 keys */
#define MACRO_KEY_W         120
#define MACRO_KEY_H         108   /* 5 rows × 108px = 540px */

/* Top permanent key */
#define TOP_KEY_W           120
#define TOP_KEY_H           100

/* Clock row height (above macro grid) */
#define HEADER_ROW_H        120

/* Positions when touchpad_side_left = true (default) */
#define POS_LEFT_TOUCHPAD_X         0
#define POS_LEFT_CATEGORY_X         227
#define POS_LEFT_SUBCATEGORY_X      347
#define POS_LEFT_MACRO_GRID_X       480   /* 347 + 120 + 13 = 480 */
#define POS_LEFT_TOP_KEY_X          1800

/* Positions when touchpad_side_left = false (mirrored) */
#define POS_RIGHT_TOUCHPAD_X        1693
#define POS_RIGHT_CATEGORY_X        1573
#define POS_RIGHT_SUBCATEGORY_X     1453
#define POS_RIGHT_MACRO_GRID_X      0
#define POS_RIGHT_TOP_KEY_X         0

/* Typography */
#define FONT_SIZE_CLOCK     40
#define FONT_SIZE_SUBCAT    24
#define ICON_SIZE           48

/* Legacy compatibility defines */
#define LEFT_W              (TOUCHPAD_CLOSED_W + CATEGORY_COL_W + SUBCATEGORY_COL_W)
#define TOUCHPAD_W          TOUCHPAD_CLOSED_W
#define CAT_W               CATEGORY_COL_W
#define APP_W               SUBCATEGORY_COL_W
#define TOPBAR_H            HEADER_ROW_H
#define PRED_H              0

/* ============================================================================
 * Theme configuration
 * ============================================================================ */
typedef struct {
    uint32_t bg;            /* Background color */
    uint32_t text_color;    /* Text/icon default color */
    uint32_t icon_color;    /* Primary/active state color */
    uint32_t env_color;     /* Environment/grid borders color */
    /* Legacy fields for compatibility */
    uint32_t panel;
    uint32_t key;
    uint32_t key_text;
    uint32_t accent;
} starkpad_theme_config_t;

/* ============================================================================
 * Keyboard/Layout settings
 * ============================================================================ */
typedef struct {
    char language[16];          /* e.g., "en-US" */
    bool touchpad_side_left;    /* true = left layout, false = mirrored right */
} starkpad_keyboard_config_t;

/* ============================================================================
 * Key definition
 * ============================================================================ */
typedef struct {
    char *label;        /* Display name */
    char *icon;         /* Icon identifier (FontAwesome name or path) */
    char *action;       /* JSON action string */
} starkpad_key_t;

/* ============================================================================
 * App (subcategory) definition
 * ============================================================================ */
typedef struct {
    char *id;
    char *label;
    char *icon;
    uint32_t color;
    starkpad_key_t *keys[GRID_SLOTS];  /* 60 keys, NULL for empty slots */
} starkpad_app_t;

/* ============================================================================
 * Category definition
 * ============================================================================ */
typedef struct {
    char *id;
    char *label;
    char *icon;
    uint32_t color;
    starkpad_app_t *apps;
    size_t app_count;
} starkpad_category_t;

/* ============================================================================
 * Main configuration structure
 * ============================================================================ */
typedef struct {
    starkpad_theme_config_t theme;
    starkpad_keyboard_config_t keyboard;
    starkpad_category_t *categories;
    size_t category_count;
    bool owns_memory;  /* true if config owns allocated memory */
} starkpad_config_t;

/* ============================================================================
 * API Functions
 * ============================================================================ */

/**
 * @brief Initialize config structure to defaults
 */
void starkpad_config_init(starkpad_config_t *cfg);

/**
 * @brief Load configuration from JSON file
 * @param cfg Config structure to populate
 * @param path Path to config.json file
 * @return 0 on success, -1 on error (falls back to defaults)
 */
int starkpad_config_load(starkpad_config_t *cfg, const char *path);

/**
 * @brief Free config memory if owns_memory is true
 */
void starkpad_config_free(starkpad_config_t *cfg);

/**
 * @brief Get category by index
 */
const starkpad_category_t *starkpad_config_get_category(const starkpad_config_t *cfg, size_t index);

/**
 * @brief Get app by category and app index
 */
const starkpad_app_t *starkpad_config_get_app(const starkpad_config_t *cfg, size_t cat_index, size_t app_index);

/**
 * @brief Check if layout is left-handed (touchpad on left)
 */
static inline bool starkpad_config_is_left_layout(const starkpad_config_t *cfg) {
    return cfg ? cfg->keyboard.touchpad_side_left : true;
}

/**
 * @brief Get touchpad X position based on layout
 */
static inline int starkpad_config_get_touchpad_x(const starkpad_config_t *cfg) {
    return starkpad_config_is_left_layout(cfg) ? POS_LEFT_TOUCHPAD_X : POS_RIGHT_TOUCHPAD_X;
}

/**
 * @brief Get category column X position based on layout
 */
static inline int starkpad_config_get_category_x(const starkpad_config_t *cfg) {
    return starkpad_config_is_left_layout(cfg) ? POS_LEFT_CATEGORY_X : POS_RIGHT_CATEGORY_X;
}

/**
 * @brief Get subcategory column X position based on layout
 */
static inline int starkpad_config_get_subcategory_x(const starkpad_config_t *cfg) {
    return starkpad_config_is_left_layout(cfg) ? POS_LEFT_SUBCATEGORY_X : POS_RIGHT_SUBCATEGORY_X;
}

/**
 * @brief Get macro grid X position based on layout
 */
static inline int starkpad_config_get_grid_x(const starkpad_config_t *cfg) {
    return starkpad_config_is_left_layout(cfg) ? POS_LEFT_MACRO_GRID_X : POS_RIGHT_MACRO_GRID_X;
}

/**
 * @brief Get top key X position based on layout
 */
static inline int starkpad_config_get_top_key_x(const starkpad_config_t *cfg) {
    return starkpad_config_is_left_layout(cfg) ? POS_LEFT_TOP_KEY_X : POS_RIGHT_TOP_KEY_X;
}

#endif /* STARKPAD_CONFIG_H */
