#include "starkpad_config.h"
#include "util.h"
#include "../lib/cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Default Theme (System Default per spec)
 * ============================================================================ */
static const starkpad_theme_config_t default_theme = {
    .bg         = 0x0B0F14,   /* #0B0F14 */
    .text_color = 0xEAEAEA,   /* #EAEAEA */
    .icon_color = 0x00FFD1,   /* #00FFD1 */
    .env_color  = 0x1E2A38,   /* #1E2A38 */
    /* Legacy compatibility */
    .panel      = 0x1E2A38,
    .key        = 0x1E2A38,
    .key_text   = 0xEAEAEA,
    .accent     = 0x00FFD1,
};

static const starkpad_keyboard_config_t default_keyboard = {
    .language = "en-US",
    .touchpad_side_left = true,
};

/* ============================================================================
 * Helper: Parse hex color string (#RRGGBB or #RGB)
 * ============================================================================ */
static uint32_t parse_hex_color(const char *str)
{
    if (!str || str[0] != '#') {
        return 0;
    }
    
    unsigned int r, g, b;
    if (strlen(str) == 7) {
        /* #RRGGBB */
        if (sscanf(str + 1, "%02x%02x%02x", &r, &g, &b) == 3) {
            return (r << 16) | (g << 8) | b;
        }
    } else if (strlen(str) == 4) {
        /* #RGB */
        if (sscanf(str + 1, "%1x%1x%1x", &r, &g, &b) == 3) {
            r = (r << 4) | r;
            g = (g << 4) | g;
            b = (b << 4) | b;
            return (r << 16) | (g << 8) | b;
        }
    }
    return 0;
}

/* ============================================================================
 * Helper: Duplicate string
 * ============================================================================ */
static char *str_dup(const char *s)
{
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *d = malloc(len);
    if (d) memcpy(d, s, len);
    return d;
}

/* ============================================================================
 * Helper: Parse theme from JSON
 * ============================================================================ */
static void parse_theme(cJSON *theme_obj, starkpad_theme_config_t *theme)
{
    if (!theme_obj || !cJSON_IsObject(theme_obj)) {
        return;
    }
    
    /* Parse bg - can be color object or string */
    cJSON *bg = cJSON_GetObjectItem(theme_obj, "bg");
    if (bg) {
        if (cJSON_IsString(bg)) {
            theme->bg = parse_hex_color(cJSON_GetStringValue(bg));
        } else if (cJSON_IsObject(bg)) {
            cJSON *value = cJSON_GetObjectItem(bg, "value");
            if (value && cJSON_IsString(value)) {
                theme->bg = parse_hex_color(cJSON_GetStringValue(value));
            }
        }
    }
    
    /* Parse text_color */
    cJSON *text_color = cJSON_GetObjectItem(theme_obj, "text_color");
    if (text_color && cJSON_IsString(text_color)) {
        theme->text_color = parse_hex_color(cJSON_GetStringValue(text_color));
    }
    
    /* Parse icon_color */
    cJSON *icon_color = cJSON_GetObjectItem(theme_obj, "icon_color");
    if (icon_color && cJSON_IsString(icon_color)) {
        theme->icon_color = parse_hex_color(cJSON_GetStringValue(icon_color));
    }
    
    /* Parse env_color */
    cJSON *env_color = cJSON_GetObjectItem(theme_obj, "env_color");
    if (env_color && cJSON_IsString(env_color)) {
        theme->env_color = parse_hex_color(cJSON_GetStringValue(env_color));
    }
    
    /* Parse accent_color */
    cJSON *accent_color = cJSON_GetObjectItem(theme_obj, "accent_color");
    if (accent_color && cJSON_IsString(accent_color)) {
        theme->accent = parse_hex_color(cJSON_GetStringValue(accent_color));
    } else {
        /* Default to icon_color if not specified */
        theme->accent = theme->icon_color;
    }
    
    /* Set legacy compatibility values */
    theme->panel = theme->env_color;
    theme->key = theme->env_color;
    theme->key_text = theme->text_color;
}

/* ============================================================================
 * Helper: Parse keyboard settings from JSON
 * ============================================================================ */
static void parse_keyboard_settings(cJSON *keyboard_obj, starkpad_keyboard_config_t *keyboard)
{
    if (!keyboard_obj || !cJSON_IsObject(keyboard_obj)) {
        return;
    }
    
    cJSON *language = cJSON_GetObjectItem(keyboard_obj, "language");
    if (language && cJSON_IsString(language)) {
        strncpy(keyboard->language, cJSON_GetStringValue(language), sizeof(keyboard->language) - 1);
        keyboard->language[sizeof(keyboard->language) - 1] = '\0';
    }
    
    cJSON *touchpad_side = cJSON_GetObjectItem(keyboard_obj, "touchpad_side_left");
    if (touchpad_side) {
        keyboard->touchpad_side_left = cJSON_IsTrue(touchpad_side);
    }
}

/* ============================================================================
 * Helper: Convert action object to JSON string
 * ============================================================================ */
static char *action_to_string(cJSON *action)
{
    if (!action) return NULL;

    /* Use cJSON's encoder to ensure proper escaping */
    char *json_str = cJSON_PrintUnformatted(action);
    if (!json_str) {
        return NULL;
    }

    char *dup = str_dup(json_str);
    free(json_str);
    return dup;
}

/* ============================================================================
 * Helper: Parse single key from JSON
 * ============================================================================ */
static starkpad_key_t *parse_key(cJSON *key_obj)
{
    if (!key_obj || cJSON_IsNull(key_obj)) {
        return NULL;  /* NULL key slot */
    }
    
    if (!cJSON_IsObject(key_obj)) {
        return NULL;
    }
    
    starkpad_key_t *key = calloc(1, sizeof(starkpad_key_t));
    if (!key) return NULL;
    
    cJSON *name = cJSON_GetObjectItem(key_obj, "name");
    if (name && cJSON_IsString(name)) {
        key->label = str_dup(cJSON_GetStringValue(name));
    }
    
    cJSON *icon = cJSON_GetObjectItem(key_obj, "icon");
    if (icon && cJSON_IsString(icon)) {
        key->icon = str_dup(cJSON_GetStringValue(icon));
    }
    
    /* Look for "shortcut" field (new format) or "action" field (legacy) */
    cJSON *action = cJSON_GetObjectItem(key_obj, "shortcut");
    if (!action) {
        action = cJSON_GetObjectItem(key_obj, "action");
    }
    
    if (action) {
        key->action = action_to_string(action);
#ifdef STARKPAD_DEBUG_CONFIG
        printf("  Parsed key: label=%s action=%s\n", 
               key->label ? key->label : "(null)",
               key->action ? key->action : "(null)");
#endif
    }
    
    return key;
}

/* ============================================================================
 * Helper: Parse app (subcategory) from JSON
 * ============================================================================ */
static starkpad_app_t *parse_app(cJSON *app_obj)
{
    if (!app_obj || !cJSON_IsObject(app_obj)) {
        return NULL;
    }
    
    starkpad_app_t *app = calloc(1, sizeof(starkpad_app_t));
    if (!app) return NULL;
    
    cJSON *id = cJSON_GetObjectItem(app_obj, "id");
    if (id && cJSON_IsString(id)) {
        app->id = str_dup(cJSON_GetStringValue(id));
    }
    
    cJSON *label = cJSON_GetObjectItem(app_obj, "label");
    if (label && cJSON_IsString(label)) {
        app->label = str_dup(cJSON_GetStringValue(label));
    }
    
    cJSON *icon = cJSON_GetObjectItem(app_obj, "icon");
    if (icon && cJSON_IsString(icon)) {
        app->icon = str_dup(cJSON_GetStringValue(icon));
    }
    
    /* Parse keys array - must handle all 60 slots including nulls */
    cJSON *keys = cJSON_GetObjectItem(app_obj, "keys");
    if (keys && cJSON_IsArray(keys)) {
        int key_count = cJSON_GetArraySize(keys);
        for (int i = 0; i < key_count && i < GRID_SLOTS; i++) {
            cJSON *key_obj = cJSON_GetArrayItem(keys, i);
            app->keys[i] = parse_key(key_obj);  /* NULL for null entries */
        }
    }
    
    return app;
}

/* ============================================================================
 * Helper: Parse category from JSON
 * ============================================================================ */
static starkpad_category_t *parse_category(cJSON *cat_obj)
{
    if (!cat_obj || !cJSON_IsObject(cat_obj)) {
        return NULL;
    }
    
    starkpad_category_t *cat = calloc(1, sizeof(starkpad_category_t));
    if (!cat) return NULL;
    
    cJSON *id = cJSON_GetObjectItem(cat_obj, "id");
    if (id && cJSON_IsString(id)) {
        cat->id = str_dup(cJSON_GetStringValue(id));
    }
    
    cJSON *label = cJSON_GetObjectItem(cat_obj, "label");
    if (label && cJSON_IsString(label)) {
        cat->label = str_dup(cJSON_GetStringValue(label));
    }
    
    cJSON *icon = cJSON_GetObjectItem(cat_obj, "icon");
    if (icon && cJSON_IsString(icon)) {
        cat->icon = str_dup(cJSON_GetStringValue(icon));
    }
    
    /* Parse apps array */
    cJSON *apps = cJSON_GetObjectItem(cat_obj, "apps");
    if (apps && cJSON_IsArray(apps)) {
        cat->app_count = (size_t)cJSON_GetArraySize(apps);
        if (cat->app_count > 0) {
            cat->apps = calloc(cat->app_count, sizeof(starkpad_app_t));
            if (cat->apps) {
                for (size_t i = 0; i < cat->app_count; i++) {
                    cJSON *app_obj = cJSON_GetArrayItem(apps, (int)i);
                    starkpad_app_t *parsed_app = parse_app(app_obj);
                    if (parsed_app) {
                        memcpy(&cat->apps[i], parsed_app, sizeof(starkpad_app_t));
                        free(parsed_app);
                    }
                }
            }
        }
    }
    
    return cat;
}

/* ============================================================================
 * Helper: Free a key
 * ============================================================================ */
static void free_key(starkpad_key_t *key)
{
    if (!key) return;
    free(key->label);
    free(key->icon);
    free(key->action);
    free(key);
}

/* ============================================================================
 * Helper: Free an app
 * ============================================================================ */
static void free_app(starkpad_app_t *app)
{
    if (!app) return;
    free(app->id);
    free(app->label);
    free(app->icon);
    for (int i = 0; i < GRID_SLOTS; i++) {
        free_key(app->keys[i]);
    }
}

/* ============================================================================
 * Helper: Free a category
 * ============================================================================ */
static void free_category(starkpad_category_t *cat)
{
    if (!cat) return;
    free(cat->id);
    free(cat->label);
    free(cat->icon);
    if (cat->apps) {
        for (size_t i = 0; i < cat->app_count; i++) {
            free_app(&cat->apps[i]);
        }
        free(cat->apps);
    }
}

/* ============================================================================
 * Parse entire JSON config
 * ============================================================================ */
static int parse_json_config(const char *json_str, starkpad_config_t *cfg)
{
    cJSON *root = cJSON_Parse(json_str);
    if (!root) {
        fprintf(stderr, "Error: Failed to parse JSON config\n");
        return -1;
    }
    
    /* Parse settings */
    cJSON *settings = cJSON_GetObjectItem(root, "settings");
    if (settings && cJSON_IsObject(settings)) {
        cJSON *theme = cJSON_GetObjectItem(settings, "theme");
        parse_theme(theme, &cfg->theme);
        
        cJSON *keyboard = cJSON_GetObjectItem(settings, "keyboard");
        parse_keyboard_settings(keyboard, &cfg->keyboard);
    }
    
    /* Parse categories */
    cJSON *categories = cJSON_GetObjectItem(root, "categories");
    if (categories && cJSON_IsArray(categories)) {
        cfg->category_count = (size_t)cJSON_GetArraySize(categories);
        if (cfg->category_count > 0) {
            cfg->categories = calloc(cfg->category_count, sizeof(starkpad_category_t));
            if (cfg->categories) {
                for (size_t i = 0; i < cfg->category_count; i++) {
                    cJSON *cat_obj = cJSON_GetArrayItem(categories, (int)i);
                    starkpad_category_t *parsed_cat = parse_category(cat_obj);
                    if (parsed_cat) {
                        memcpy(&cfg->categories[i], parsed_cat, sizeof(starkpad_category_t));
                        free(parsed_cat);
                    }
                }
            }
        }
    }
    
    cJSON_Delete(root);
    cfg->owns_memory = true;
    return 0;
}

/* ============================================================================
 * Read file contents
 * ============================================================================ */
static char *read_file_contents(const char *path, size_t *out_size)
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
    if (out_size) *out_size = read;
    return buffer;
}

/* ============================================================================
 * Public API
 * ============================================================================ */

void starkpad_config_init(starkpad_config_t *cfg)
{
    if (!cfg) return;
    
    memset(cfg, 0, sizeof(*cfg));
    cfg->theme = default_theme;
    cfg->keyboard = default_keyboard;
}

int starkpad_config_load(starkpad_config_t *cfg, const char *path)
{
    if (!cfg) return -1;
    
    /* Initialize with defaults first */
    starkpad_config_init(cfg);
    
    if (!path) {
        fprintf(stderr, "Warning: No config path provided, using defaults.\n");
        return 0;
    }
    
    /* Read file */
    size_t size;
    char *json_str = read_file_contents(path, &size);
    if (!json_str) {
        fprintf(stderr, "Warning: Could not read config at %s, using defaults.\n", path);
        return 0;
    }
    
    /* Parse JSON */
    int result = parse_json_config(json_str, cfg);
    free(json_str);
    
    if (result != 0) {
        fprintf(stderr, "Warning: Config parse failed at %s, using defaults.\n", path);
        starkpad_config_init(cfg);
        return 0;
    }
    
    printf("Config loaded: touchpad_side_left=%s, language=%s\n",
           cfg->keyboard.touchpad_side_left ? "true" : "false",
           cfg->keyboard.language);
    printf("Theme: bg=0x%06X, text=0x%06X, icon=0x%06X, env=0x%06X\n",
           cfg->theme.bg, cfg->theme.text_color, 
           cfg->theme.icon_color, cfg->theme.env_color);
    printf("Categories: %zu\n", cfg->category_count);
    
    return 0;
}

void starkpad_config_free(starkpad_config_t *cfg)
{
    if (!cfg) return;
    
    if (cfg->owns_memory && cfg->categories) {
        for (size_t i = 0; i < cfg->category_count; i++) {
            free_category(&cfg->categories[i]);
        }
        free(cfg->categories);
    }
    
    memset(cfg, 0, sizeof(*cfg));
}

const starkpad_category_t *starkpad_config_get_category(const starkpad_config_t *cfg, size_t index)
{
    if (!cfg || index >= cfg->category_count) {
        return NULL;
    }
    return &cfg->categories[index];
}

const starkpad_app_t *starkpad_config_get_app(const starkpad_config_t *cfg, size_t cat_index, size_t app_index)
{
    const starkpad_category_t *cat = starkpad_config_get_category(cfg, cat_index);
    if (!cat || app_index >= cat->app_count) {
        return NULL;
    }
    return &cat->apps[app_index];
}
