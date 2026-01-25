#ifndef STARKPAD_KEYBOARD_H
#define STARKPAD_KEYBOARD_H

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

#define KB_MAX_PAGES 2
#define KB_KEYS_PER_PAGE 60  /* 12 cols x 5 rows */
#define KB_SUGGESTION_CHIPS 4  /* Max suggestion chips */
#define KB_TEXT_BUFFER_SIZE 512

/**
 * Keyboard key definition (same structure as macro keys)
 */
typedef struct {
    char *name;
    char *icon;
    char *action;
} starkpad_kb_key_t;

/**
 * Keyboard layout with multiple pages
 */
typedef struct {
    starkpad_kb_key_t *pages[KB_MAX_PAGES];  /* Array of key arrays */
    size_t key_counts[KB_MAX_PAGES];          /* Keys per page */
    size_t page_count;                        /* Number of pages loaded */
    size_t current_page;                      /* Currently displayed page */
    bool owns_memory;
} starkpad_kb_layout_t;

/**
 * @brief Load keyboard layout from JSON file
 * @param layout Output layout structure
 * @param language Language code (e.g., "en-US")
 * @return 0 on success, -1 on error
 */
int starkpad_keyboard_load(starkpad_kb_layout_t *layout, const char *language);

/**
 * @brief Free keyboard layout memory
 */
void starkpad_keyboard_free(starkpad_kb_layout_t *layout);

/**
 * @brief Build keyboard panel UI
 * @param parent Parent container (keyboard_panel from UI)
 * @param layout Loaded keyboard layout
 */
void starkpad_keyboard_build(lv_obj_t *parent, starkpad_kb_layout_t *layout);

/**
 * @brief Rebuild keyboard with different page
 */
void starkpad_keyboard_rebuild(lv_obj_t *parent, starkpad_kb_layout_t *layout);

/**
 * @brief Switch to specified page
 */
void starkpad_keyboard_set_page(starkpad_kb_layout_t *layout, size_t page);

/**
 * @brief Get current page index
 */
size_t starkpad_keyboard_get_page(const starkpad_kb_layout_t *layout);

/**
 * @brief Initialize the suggestion system
 * @param user_name User name for phrase rules (default "Jan")
 * @return 0 on success
 */
int starkpad_keyboard_suggest_init(const char *user_name);

/**
 * @brief Cleanup suggestion system
 */
void starkpad_keyboard_suggest_deinit(void);

/**
 * @brief Clear the internal text buffer
 */
void starkpad_keyboard_clear_buffer(void);

/**
 * @brief Get current text buffer contents
 */
const char *starkpad_keyboard_get_buffer(void);

/**
 * @brief Check if keyboard suggestions are active
 */
bool starkpad_keyboard_is_active(void);

#endif /* STARKPAD_KEYBOARD_H */
