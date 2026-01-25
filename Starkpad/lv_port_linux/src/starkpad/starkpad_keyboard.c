#include "starkpad_keyboard.h"
#include "starkpad_keyboard_suggest.h"
#include "starkpad_action.h"
#include "starkpad_theme.h"
#include "../lib/cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* Base path for keyboard layouts */
#define KB_LAYOUT_BASE_PATH "/home/arduino/Starkpad/lv_port_linux/ui-config/kb-layouts/"

/* Icon configuration */
#define KB_ICON_BASE_PATH "/home/arduino/Starkpad/lv_port_linux/assets/icons/"
#define KB_ICON_SIZE 36

/* Suggestion strip height */
#define KB_SUGGEST_STRIP_H 50
#define KB_SUGGEST_CHIP_W 180
#define KB_SUGGEST_CHIP_H 40

/* Grid descriptors for keyboard */
static lv_coord_t kb_col_dsc[GRID_COLS + 1];
static lv_coord_t kb_row_dsc[GRID_ROWS + 1];
static bool kb_grid_ready = false;

/* Global reference for layer switching */
static lv_obj_t *g_kb_parent = NULL;
static starkpad_kb_layout_t *g_kb_layout = NULL;

/* ============================================================================
 * Internal text buffer and suggestion state
 * ============================================================================ */
static struct {
    char text[KB_TEXT_BUFFER_SIZE];
    size_t cursor;
    suggest_action_t last_action;
    char last_word[SUGGEST_MAX_WORD_LEN];
    bool active;
    bool suggest_initialized;
    /* Suggestion strip UI elements */
    lv_obj_t *suggest_strip;
    lv_obj_t *chip_btns[KB_SUGGESTION_CHIPS];
    lv_obj_t *chip_labels[KB_SUGGESTION_CHIPS];
    char chip_words[KB_SUGGESTION_CHIPS][SUGGEST_MAX_WORD_LEN];
    bool is_autocomplete;
} g_kb_state;

/* ============================================================================
 * Helper: Initialize grid descriptors
 * ============================================================================ */
static void init_kb_grid_dsc(void)
{
    if (kb_grid_ready) return;
    
    for (size_t i = 0; i < GRID_COLS; ++i) {
        kb_col_dsc[i] = MACRO_KEY_W;
    }
    kb_col_dsc[GRID_COLS] = LV_GRID_TEMPLATE_LAST;
    
    for (size_t i = 0; i < GRID_ROWS; ++i) {
        kb_row_dsc[i] = MACRO_KEY_H;
    }
    kb_row_dsc[GRID_ROWS] = LV_GRID_TEMPLATE_LAST;
    
    kb_grid_ready = true;
}

/* ============================================================================
 * Helper: Get current token being typed
 * ============================================================================ */
static void kb_get_current_token(char *token, size_t max_len)
{
    token[0] = '\0';
    if (g_kb_state.cursor == 0) return;
    
    size_t start = g_kb_state.cursor;
    while (start > 0 && isalpha((unsigned char)g_kb_state.text[start - 1])) {
        start--;
    }
    
    size_t len = g_kb_state.cursor - start;
    if (len >= max_len) len = max_len - 1;
    
    strncpy(token, g_kb_state.text + start, len);
    token[len] = '\0';
}

/* ============================================================================
 * Helper: Update suggestion strip UI
 * ============================================================================ */
static void kb_update_suggestions(void)
{
    if (!g_kb_state.active || !g_kb_state.suggest_initialized) return;
    if (!g_kb_state.suggest_strip) return;
    
    /* Get current token to determine mode */
    char current_token[SUGGEST_MAX_WORD_LEN];
    kb_get_current_token(current_token, SUGGEST_MAX_WORD_LEN);
    
    /* Autocomplete mode: typing and have at least 1 character */
    /* Next-word mode: just pressed space or no current token */
    bool is_typing = (g_kb_state.last_action == SUGGEST_ACTION_TYPING);
    bool has_token = (strlen(current_token) >= 1);
    g_kb_state.is_autocomplete = (is_typing && has_token);
    
    suggest_input_t input;
    memset(&input, 0, sizeof(input));
    
    strncpy(input.full_text, g_kb_state.text, SUGGEST_MAX_TEXT_LEN - 1);
    input.cursor_position = g_kb_state.cursor;
    
    /* Override last_action for suggestion engine logic */
    if (g_kb_state.is_autocomplete && strlen(current_token) >= 2) {
        input.last_action = SUGGEST_ACTION_TYPING;
    } else if (g_kb_state.last_action == SUGGEST_ACTION_SPACE || !has_token) {
        input.last_action = SUGGEST_ACTION_SPACE;
    } else {
        input.last_action = g_kb_state.last_action;
    }
    
    input.keyboard_active = g_kb_state.active;
    input.max_suggestions = KB_SUGGESTION_CHIPS;
    strcpy(input.user_name, "jan");
    strcpy(input.language, "en");
    
    suggest_result_t result;
    size_t count = suggest_get(&input, &result);
    
    /* Update chip buttons */
    for (size_t i = 0; i < KB_SUGGESTION_CHIPS; i++) {
        if (g_kb_state.chip_btns[i]) {
            if (i < count && result.words[i][0]) {
                strncpy(g_kb_state.chip_words[i], result.words[i], SUGGEST_MAX_WORD_LEN - 1);
                g_kb_state.chip_words[i][SUGGEST_MAX_WORD_LEN - 1] = '\0';
                
                if (g_kb_state.chip_labels[i]) {
                    lv_label_set_text(g_kb_state.chip_labels[i], result.words[i]);
                }
                lv_obj_clear_flag(g_kb_state.chip_btns[i], LV_OBJ_FLAG_HIDDEN);
            } else {
                g_kb_state.chip_words[i][0] = '\0';
                lv_obj_add_flag(g_kb_state.chip_btns[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}

/* ============================================================================
 * Helper: Insert text into buffer at cursor
 * ============================================================================ */
static void kb_buffer_insert(const char *text)
{
    if (!text) return;
    
    size_t text_len = strlen(text);
    size_t buf_len = strlen(g_kb_state.text);
    
    if (buf_len + text_len >= KB_TEXT_BUFFER_SIZE - 1) return;
    
    /* Make room at cursor */
    memmove(g_kb_state.text + g_kb_state.cursor + text_len,
            g_kb_state.text + g_kb_state.cursor,
            buf_len - g_kb_state.cursor + 1);
    
    /* Insert text */
    memcpy(g_kb_state.text + g_kb_state.cursor, text, text_len);
    g_kb_state.cursor += text_len;
}

/* ============================================================================
 * Helper: Delete character before cursor (backspace)
 * ============================================================================ */
static void kb_buffer_backspace(void)
{
    if (g_kb_state.cursor == 0) return;
    
    size_t buf_len = strlen(g_kb_state.text);
    memmove(g_kb_state.text + g_kb_state.cursor - 1,
            g_kb_state.text + g_kb_state.cursor,
            buf_len - g_kb_state.cursor + 1);
    g_kb_state.cursor--;
}

/* ============================================================================
 * Helper: Record word completion for learning
 * ============================================================================ */
static void kb_record_word_completion(void)
{
    char current_token[SUGGEST_MAX_WORD_LEN];
    kb_get_current_token(current_token, SUGGEST_MAX_WORD_LEN);
    
    if (current_token[0] && strlen(current_token) >= 2) {
        suggest_learn_word(g_kb_state.last_word, current_token);
        strncpy(g_kb_state.last_word, current_token, SUGGEST_MAX_WORD_LEN - 1);
        g_kb_state.last_word[SUGGEST_MAX_WORD_LEN - 1] = '\0';
    }
}

/* ============================================================================
 * Helper: Duplicate string
 * ============================================================================ */
static char *kb_str_dup(const char *s)
{
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *d = malloc(len);
    if (d) memcpy(d, s, len);
    return d;
}

/* ============================================================================
 * Helper: Read file contents
 * ============================================================================ */
static char *read_file_contents(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (size <= 0) {
        fclose(f);
        return NULL;
    }
    
    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }
    
    size_t read = fread(buffer, 1, (size_t)size, f);
    fclose(f);
    
    buffer[read] = '\0';
    return buffer;
}

/* ============================================================================
 * Helper: Convert action object to JSON string
 * ============================================================================ */
static char *action_to_string(cJSON *action)
{
    if (!action) return NULL;

    /* Use cJSON's encoder to ensure proper serialization including modifiers */
    char *json_str = cJSON_PrintUnformatted(action);
    if (!json_str) {
        return NULL;
    }

    char *dup = kb_str_dup(json_str);
    free(json_str);
    return dup;
}

/* ============================================================================
 * Helper: Parse page array from JSON
 * ============================================================================ */
static starkpad_kb_key_t *parse_page(cJSON *page_array, size_t *out_count)
{
    if (!page_array || !cJSON_IsArray(page_array)) {
        *out_count = 0;
        return NULL;
    }
    
    int count = cJSON_GetArraySize(page_array);
    if (count <= 0) {
        *out_count = 0;
        return NULL;
    }
    
    /* Allocate exactly 60 keys for consistent grid */
    starkpad_kb_key_t *keys = calloc(KB_KEYS_PER_PAGE, sizeof(starkpad_kb_key_t));
    if (!keys) {
        *out_count = 0;
        return NULL;
    }
    
    for (int i = 0; i < count && i < KB_KEYS_PER_PAGE; i++) {
        cJSON *key_obj = cJSON_GetArrayItem(page_array, i);
        
        if (!key_obj || cJSON_IsNull(key_obj)) {
            /* Null slot - leave as zeros */
            continue;
        }
        
        if (!cJSON_IsObject(key_obj)) {
            continue;
        }
        
        cJSON *name = cJSON_GetObjectItem(key_obj, "name");
        if (name && cJSON_IsString(name)) {
            keys[i].name = kb_str_dup(cJSON_GetStringValue(name));
        }
        
        cJSON *icon = cJSON_GetObjectItem(key_obj, "icon");
        if (icon && cJSON_IsString(icon)) {
            keys[i].icon = kb_str_dup(cJSON_GetStringValue(icon));
        }
        
        cJSON *action = cJSON_GetObjectItem(key_obj, "action");
        if (action) {
            keys[i].action = action_to_string(action);
        }
    }
    
    *out_count = KB_KEYS_PER_PAGE;
    return keys;
}

/* ============================================================================
 * Load keyboard layout from JSON
 * ============================================================================ */
int starkpad_keyboard_load(starkpad_kb_layout_t *layout, const char *language)
{
    if (!layout) return -1;
    
    memset(layout, 0, sizeof(*layout));
    
    /* Build path to layout file */
    char path[256];
    snprintf(path, sizeof(path), "%s%s.json", KB_LAYOUT_BASE_PATH, 
             language ? language : "en-US");
    
    printf("Loading keyboard layout: %s\n", path);
    
    /* Read file */
    char *json_str = read_file_contents(path);
    if (!json_str) {
        fprintf(stderr, "Warning: Could not read keyboard layout at %s\n", path);
        return -1;
    }
    
    /* Parse JSON */
    cJSON *root = cJSON_Parse(json_str);
    free(json_str);
    
    if (!root) {
        fprintf(stderr, "Error: Failed to parse keyboard layout JSON\n");
        return -1;
    }
    
    /* Parse page1 */
    cJSON *page1 = cJSON_GetObjectItem(root, "page1");
    if (page1) {
        layout->pages[0] = parse_page(page1, &layout->key_counts[0]);
        if (layout->pages[0]) {
            layout->page_count = 1;
        }
    }
    
    /* Parse page2 */
    cJSON *page2 = cJSON_GetObjectItem(root, "page2");
    if (page2) {
        layout->pages[1] = parse_page(page2, &layout->key_counts[1]);
        if (layout->pages[1]) {
            layout->page_count = 2;
        }
    }
    
    cJSON_Delete(root);
    
    layout->current_page = 0;
    layout->owns_memory = true;
    
    printf("Keyboard layout loaded: %zu pages\n", layout->page_count);
    
    return 0;
}

/* ============================================================================
 * Free keyboard layout
 * ============================================================================ */
void starkpad_keyboard_free(starkpad_kb_layout_t *layout)
{
    if (!layout || !layout->owns_memory) return;
    
    for (size_t p = 0; p < KB_MAX_PAGES; p++) {
        if (layout->pages[p]) {
            for (size_t i = 0; i < layout->key_counts[p]; i++) {
                free(layout->pages[p][i].name);
                free(layout->pages[p][i].icon);
                free(layout->pages[p][i].action);
            }
            free(layout->pages[p]);
        }
    }
    
    memset(layout, 0, sizeof(*layout));
}

/* ============================================================================
 * Suggestion chip click callback
 * ============================================================================ */
static void kb_chip_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;
    
    size_t chip_idx = (size_t)(uintptr_t)lv_event_get_user_data(e);
    if (chip_idx >= KB_SUGGESTION_CHIPS) return;
    
    const char *word = g_kb_state.chip_words[chip_idx];
    if (!word || !word[0]) return;
    
    if (g_kb_state.is_autocomplete) {
        /* Replace current token with selected word */
        char current_token[SUGGEST_MAX_WORD_LEN];
        kb_get_current_token(current_token, SUGGEST_MAX_WORD_LEN);
        
        /* Delete current token via backspace actions */
        size_t token_len = strlen(current_token);
        char backspace_action[] = "{\"t\":\"key\",\"k\":\"BACKSPACE\"}";
        for (size_t i = 0; i < token_len; i++) {
            execute_action(backspace_action);
            kb_buffer_backspace();
        }
        
        /* Type selected word via text action */
        char text_action[256];
        snprintf(text_action, sizeof(text_action), "{\"t\":\"text\",\"k\":\"%s\"}", word);
        execute_action(text_action);
        kb_buffer_insert(word);
        
        /* Add space */
        char space_action[] = "{\"t\":\"key\",\"k\":\"SPACE\"}";
        execute_action(space_action);
        kb_buffer_insert(" ");
        
        /* Record completion */
        suggest_learn_word(g_kb_state.last_word, word);
        strncpy(g_kb_state.last_word, word, SUGGEST_MAX_WORD_LEN - 1);
    } else {
        /* Next-word mode: append word + space */
        char text_action[256];
        snprintf(text_action, sizeof(text_action), "{\"t\":\"text\",\"k\":\"%s\"}", word);
        execute_action(text_action);
        kb_buffer_insert(word);
        
        /* Add space */
        char space_action[] = "{\"t\":\"key\",\"k\":\"SPACE\"}";
        execute_action(space_action);
        kb_buffer_insert(" ");
        
        /* Record bigram */
        suggest_learn_word(g_kb_state.last_word, word);
        strncpy(g_kb_state.last_word, word, SUGGEST_MAX_WORD_LEN - 1);
    }
    
    g_kb_state.last_action = SUGGEST_ACTION_SELECTION;
    kb_update_suggestions();
}

/* ============================================================================
 * Keyboard key event callback
 * ============================================================================ */
static void kb_key_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target(e);
    starkpad_kb_key_t *key = (starkpad_kb_key_t *)lv_event_get_user_data(e);
    const starkpad_theme_t *theme = starkpad_theme_get();
    
    if (!theme || !key) return;
    
    if (code == LV_EVENT_PRESSED) {
        lv_obj_add_style(btn, &theme->style_key_active, 0);
    } 
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        lv_obj_remove_style(btn, &theme->style_key_active, 0);
    } 
    else if (code == LV_EVENT_CLICKED) {
        /* Check for layer switch action */
        if (key->action && strstr(key->action, "\"t\":\"layer\"")) {
            /* Extract layer number */
            char *k_pos = strstr(key->action, "\"k\":\"");
            if (k_pos) {
                int layer = atoi(k_pos + 5);
                
                if (g_kb_layout && g_kb_parent) {
                    starkpad_keyboard_set_page(g_kb_layout, (size_t)layer);
                    starkpad_keyboard_rebuild(g_kb_parent, g_kb_layout);
                }
            }
        } else {
            /* Track text buffer changes based on action */
            if (key->action) {
                /* Parse action to determine buffer update */
                cJSON *action = cJSON_Parse(key->action);
                if (action) {
                    cJSON *type = cJSON_GetObjectItem(action, "t");
                    cJSON *k = cJSON_GetObjectItem(action, "k");
                    
                    if (type && cJSON_IsString(type) && k && cJSON_IsString(k)) {
                        const char *type_str = type->valuestring;
                        const char *key_str = k->valuestring;
                        
                        if (strcmp(type_str, "key") == 0) {
                            /* Handle special keys */
                            if (strcasecmp(key_str, "BACKSPACE") == 0 || 
                                strcasecmp(key_str, "BKSP") == 0) {
                                kb_buffer_backspace();
                                g_kb_state.last_action = SUGGEST_ACTION_BACKSPACE;
                            }
                            else if (strcasecmp(key_str, "SPACE") == 0) {
                                kb_record_word_completion();
                                kb_buffer_insert(" ");
                                g_kb_state.last_action = SUGGEST_ACTION_SPACE;
                            }
                            else if (strcasecmp(key_str, "ENTER") == 0 ||
                                     strcasecmp(key_str, "RETURN") == 0) {
                                kb_record_word_completion();
                                kb_buffer_insert("\n");
                                g_kb_state.last_action = SUGGEST_ACTION_SPACE;
                            }
                            else if (strlen(key_str) == 1 && isalpha((unsigned char)key_str[0])) {
                                /* Single letter key */
                                char lower[2] = {(char)tolower((unsigned char)key_str[0]), '\0'};
                                kb_buffer_insert(lower);
                                g_kb_state.last_action = SUGGEST_ACTION_TYPING;
                            }
                            else if (strlen(key_str) == 1) {
                                /* Other single character (number, symbol) */
                                kb_buffer_insert(key_str);
                                g_kb_state.last_action = SUGGEST_ACTION_TYPING;
                            }
                        }
                        else if (strcmp(type_str, "text") == 0) {
                            /* Text action - insert the text */
                            kb_buffer_insert(key_str);
                            g_kb_state.last_action = SUGGEST_ACTION_TYPING;
                        }
                    }
                    cJSON_Delete(action);
                }
                
                /* Execute the actual action via SHIDP */
                // #region agent log H4: button click detected
                FILE *log = fopen("/home/arduino/Starkpad/.cursor/debug.log", "a");
                if (log) {
                    fprintf(log, "{\"timestamp\":%ld,\"location\":\"starkpad_keyboard.c:544\",\"message\":\"button click detected\",\"data\":{\"action\":\"%s\"},\"sessionId\":\"debug-session\",\"hypothesisId\":\"H4\"}\n", (long)(time(NULL)*1000), key->action ? key->action : "NULL");
                    fclose(log);
                }
                // #endregion
                execute_action(key->action);
            }
            
            /* Update suggestions after key action */
            kb_update_suggestions();
        }
    }
}

/* ============================================================================
 * Helper: Check if string is a single character
 * ============================================================================ */
static bool is_single_char(const char *str)
{
    if (!str) return false;
    /* Single ASCII char or empty */
    return strlen(str) == 1;
}

/* ============================================================================
 * Helper: Build suggestion strip container
 * ============================================================================ */
static void kb_build_suggest_strip(lv_obj_t *parent)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    if (!theme) return;
    
    /* Create suggestion strip container */
    g_kb_state.suggest_strip = lv_obj_create(parent);
    lv_obj_set_size(g_kb_state.suggest_strip, MACRO_GRID_W, KB_SUGGEST_STRIP_H);
    lv_obj_set_pos(g_kb_state.suggest_strip, 0, 0);
    lv_obj_clear_flag(g_kb_state.suggest_strip, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(g_kb_state.suggest_strip, theme->color_bg, 0);
    lv_obj_set_style_bg_opa(g_kb_state.suggest_strip, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(g_kb_state.suggest_strip, 0, 0);
    lv_obj_set_style_pad_all(g_kb_state.suggest_strip, 4, 0);
    lv_obj_set_style_radius(g_kb_state.suggest_strip, 0, 0);
    
    /* Use flex layout for chips */
    lv_obj_set_flex_flow(g_kb_state.suggest_strip, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_kb_state.suggest_strip, LV_FLEX_ALIGN_CENTER, 
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(g_kb_state.suggest_strip, 8, 0);
    
    /* Create suggestion chip buttons */
    for (size_t i = 0; i < KB_SUGGESTION_CHIPS; i++) {
        lv_obj_t *chip = lv_btn_create(g_kb_state.suggest_strip);
        lv_obj_set_size(chip, KB_SUGGEST_CHIP_W, KB_SUGGEST_CHIP_H);
        lv_obj_set_style_radius(chip, 6, 0);
        lv_obj_set_style_bg_color(chip, theme->color_env, 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(chip, theme->color_accent, 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_pad_all(chip, 4, 0);
        
        /* Hover/pressed style */
        lv_obj_set_style_bg_color(chip, theme->color_icon, LV_STATE_PRESSED);
        lv_obj_set_style_text_color(chip, theme->color_bg, LV_STATE_PRESSED);
        
        /* Create label inside chip */
        lv_obj_t *label = lv_label_create(chip);
        lv_label_set_text(label, "");
        lv_obj_center(label);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_18, 0);
        lv_obj_set_style_text_color(label, theme->color_text, 0);
        lv_obj_set_style_text_color(label, theme->color_bg, LV_STATE_PRESSED);
        
        /* Register click event */
        lv_obj_add_event_cb(chip, kb_chip_event_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        
        /* Store references */
        g_kb_state.chip_btns[i] = chip;
        g_kb_state.chip_labels[i] = label;
        g_kb_state.chip_words[i][0] = '\0';
        
        /* Initially hidden */
        lv_obj_add_flag(chip, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ============================================================================
 * Build keyboard UI
 * ============================================================================ */
void starkpad_keyboard_build(lv_obj_t *parent, starkpad_kb_layout_t *layout)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    
    if (!parent || !layout || !theme) return;
    if (layout->page_count == 0) return;
    
    /* Store global references for layer switching */
    g_kb_parent = parent;
    g_kb_layout = layout;
    
    /* Mark keyboard as active */
    g_kb_state.active = true;
    
    init_kb_grid_dsc();
    
    /* Clear existing content */
    lv_obj_clean(parent);
    
    /* Reset suggestion strip references */
    g_kb_state.suggest_strip = NULL;
    for (size_t i = 0; i < KB_SUGGESTION_CHIPS; i++) {
        g_kb_state.chip_btns[i] = NULL;
        g_kb_state.chip_labels[i] = NULL;
    }
    
    /* Parent uses column flex to stack suggestion strip + key grid */
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(parent, 0, 0);
    lv_obj_set_style_pad_row(parent, 0, 0);
    
    /* Build suggestion strip */
    kb_build_suggest_strip(parent);
    
    /* Create key grid container - fills remaining space after suggestion strip */
    lv_obj_t *key_grid = lv_obj_create(parent);
    lv_obj_set_size(key_grid, MACRO_GRID_W, MACRO_GRID_H - KB_SUGGEST_STRIP_H);
    lv_obj_clear_flag(key_grid, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(key_grid, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(key_grid, 0, 0);
    lv_obj_set_style_pad_all(key_grid, 0, 0);
    lv_obj_set_style_radius(key_grid, 0, 0);
    
    /* Set up grid layout for keys - use slightly taller rows to fill 550px */
    static lv_coord_t kb_row_tall[GRID_ROWS + 1];
    for (size_t i = 0; i < GRID_ROWS; ++i) {
        kb_row_tall[i] = 110;  /* 5 rows × 110px = 550px */
    }
    kb_row_tall[GRID_ROWS] = LV_GRID_TEMPLATE_LAST;
    
    lv_obj_set_layout(key_grid, LV_LAYOUT_GRID);
    lv_obj_set_grid_dsc_array(key_grid, kb_col_dsc, kb_row_tall);
    lv_obj_set_style_pad_row(key_grid, 0, 0);
    lv_obj_set_style_pad_column(key_grid, 0, 0);
    
    /* Get current page keys */
    size_t page = layout->current_page;
    if (page >= layout->page_count) page = 0;
    
    starkpad_kb_key_t *keys = layout->pages[page];
    size_t key_count = layout->key_counts[page];
    
    if (!keys) return;
    
    /* Build all 60 keys */
    for (size_t i = 0; i < KB_KEYS_PER_PAGE && i < key_count; i++) {
        starkpad_kb_key_t *key = &keys[i];
        
        size_t row = i / GRID_COLS;
        size_t col = i % GRID_COLS;
        
        lv_obj_t *btn = lv_btn_create(key_grid);
        lv_obj_set_grid_cell(btn,
                             LV_GRID_ALIGN_STRETCH, (lv_coord_t)col, 1,
                             LV_GRID_ALIGN_STRETCH, (lv_coord_t)row, 1);
        lv_obj_set_style_radius(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 2, 0);
        
        if (key->name || key->icon) {
            /* Normal key with content */
            lv_obj_add_style(btn, &theme->style_key, 0);
            lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_text_align(btn, LV_TEXT_ALIGN_CENTER, 0);
            /* Set text color on button so it applies to children and changes with active state */
            lv_obj_set_style_text_color(btn, theme->color_text, 0);
            
            /* Register events */
            lv_obj_add_event_cb(btn, kb_key_event_cb, LV_EVENT_PRESSED, key);
            lv_obj_add_event_cb(btn, kb_key_event_cb, LV_EVENT_RELEASED, key);
            lv_obj_add_event_cb(btn, kb_key_event_cb, LV_EVENT_PRESS_LOST, key);
            lv_obj_add_event_cb(btn, kb_key_event_cb, LV_EVENT_CLICKED, key);
            
            /* Try to load PNG icon first */
            bool icon_loaded = false;
            if (key->icon && strlen(key->icon) > 0) {
                char icon_path[512];
                snprintf(icon_path, sizeof(icon_path), "A:%s%s.png", KB_ICON_BASE_PATH, key->icon);
                
                /* Check if file exists */
                char real_path[512];
                snprintf(real_path, sizeof(real_path), "%s%s.png", KB_ICON_BASE_PATH, key->icon);
                FILE *f = fopen(real_path, "r");
                if (f) {
                    fclose(f);
                    
                    lv_obj_t *img = lv_image_create(btn);
                    lv_image_set_src(img, icon_path);
                    lv_obj_set_size(img, KB_ICON_SIZE, KB_ICON_SIZE);
                    lv_image_set_scale(img, (256 * KB_ICON_SIZE) / 512);  /* Scale from ~512px to 36px */
                    
                    /* Recolor PNG icon to icon_color */
                    lv_obj_set_style_image_recolor(img, theme->color_icon, 0);
                    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
                    
                    icon_loaded = true;
                }
            }
            
            /* Display key name as text label (always show, smaller if icon present) */
            if (key->name) {
                lv_obj_t *label = lv_label_create(btn);
                lv_label_set_text(label, key->name);
                
                if (icon_loaded) {
                    /* Smaller font when icon is also shown */
                    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
                } else {
                    /* Single char = larger font, multi-char (word) = smaller font */
                    if (is_single_char(key->name)) {
                        lv_obj_set_style_text_font(label, &lv_font_montserrat_22, 0);
                    } else {
                        /* Shorter words get slightly larger font */
                        size_t len = strlen(key->name);
                        if (len <= 3) {
                            lv_obj_set_style_text_font(label, &lv_font_montserrat_18, 0);
                        } else if (len <= 5) {
                            lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
                        } else {
                            lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
                        }
                    }
                }
            }
        } else {
            /* Empty key slot */
            lv_obj_add_style(btn, &theme->style_key_null, 0);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        }
    }
    
    /* Initial suggestion update */
    kb_update_suggestions();
}

/* ============================================================================
 * Rebuild keyboard with current page
 * ============================================================================ */
void starkpad_keyboard_rebuild(lv_obj_t *parent, starkpad_kb_layout_t *layout)
{
    starkpad_keyboard_build(parent, layout);
}

/* ============================================================================
 * Set current page
 * ============================================================================ */
void starkpad_keyboard_set_page(starkpad_kb_layout_t *layout, size_t page)
{
    if (!layout) return;
    if (page >= layout->page_count) page = 0;
    layout->current_page = page;
}

/* ============================================================================
 * Get current page
 * ============================================================================ */
size_t starkpad_keyboard_get_page(const starkpad_kb_layout_t *layout)
{
    return layout ? layout->current_page : 0;
}

/* ============================================================================
 * Initialize suggestion system
 * ============================================================================ */
int starkpad_keyboard_suggest_init(const char *user_name)
{
    if (g_kb_state.suggest_initialized) return 0;
    
    /* Clear state */
    memset(&g_kb_state, 0, sizeof(g_kb_state));
    g_kb_state.last_action = SUGGEST_ACTION_NONE;
    
    /* Initialize suggestion engine */
    if (suggest_init(user_name) != 0) {
        return -1;
    }
    
    g_kb_state.suggest_initialized = true;
    return 0;
}

/* ============================================================================
 * Cleanup suggestion system
 * ============================================================================ */
void starkpad_keyboard_suggest_deinit(void)
{
    if (!g_kb_state.suggest_initialized) return;
    
    suggest_deinit();
    
    memset(&g_kb_state, 0, sizeof(g_kb_state));
    g_kb_state.suggest_initialized = false;
}

/* ============================================================================
 * Clear internal text buffer
 * ============================================================================ */
void starkpad_keyboard_clear_buffer(void)
{
    memset(g_kb_state.text, 0, sizeof(g_kb_state.text));
    g_kb_state.cursor = 0;
    g_kb_state.last_action = SUGGEST_ACTION_NONE;
    g_kb_state.last_word[0] = '\0';
    
    kb_update_suggestions();
}

/* ============================================================================
 * Get current text buffer
 * ============================================================================ */
const char *starkpad_keyboard_get_buffer(void)
{
    return g_kb_state.text;
}

/* ============================================================================
 * Check if keyboard is active
 * ============================================================================ */
bool starkpad_keyboard_is_active(void)
{
    return g_kb_state.active;
}
