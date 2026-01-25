#include "starkpad_grid.h"
#include "starkpad_action.h"
#include "starkpad_theme.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

/* Grid descriptor arrays */
static lv_coord_t col_dsc[GRID_COLS + 1];
static lv_coord_t row_dsc[GRID_ROWS + 1];
static bool grid_dsc_ready = false;

/* Icon configuration */
#define GRID_ICON_BASE_PATH "/home/arduino/Starkpad/lv_port_linux/assets/icons/"
#define GRID_ICON_SIZE 36

static void init_grid_dsc(void)
{
    if (grid_dsc_ready) {
        return;
    }

    /* 12 columns, each 120px (MACRO_KEY_W) */
    for (size_t i = 0; i < GRID_COLS; ++i) {
        col_dsc[i] = MACRO_KEY_W;
    }
    col_dsc[GRID_COLS] = LV_GRID_TEMPLATE_LAST;

    /* 5 rows, each 108px (MACRO_KEY_H) */
    for (size_t i = 0; i < GRID_ROWS; ++i) {
        row_dsc[i] = MACRO_KEY_H;
    }
    row_dsc[GRID_ROWS] = LV_GRID_TEMPLATE_LAST;

    grid_dsc_ready = true;
}

/* Event callback for key buttons */
static void key_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target(e);
    const starkpad_key_t *key = (const starkpad_key_t *)lv_event_get_user_data(e);
    const starkpad_theme_t *theme = starkpad_theme_get();

    if (!theme) {
        return;
    }

    /* Only handle events for non-null keys */
    if (!key) {
        return;
    }

    if (code == LV_EVENT_PRESSED) {
        /* Flash effect on press */
        lv_obj_add_style(btn, &theme->style_key_active, 0);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        /* Remove flash effect on release */
        lv_obj_remove_style(btn, &theme->style_key_active, 0);
    } else if (code == LV_EVENT_CLICKED) {
        printf("Key pressed: label=%s action=%s\n",
               util_str_default(key->label, ""),
               util_str_default(key->action, "<null>"));

        execute_action(key->action);
    }
}

/**
 * Build the macro grid with all 60 buttons
 * Null keys are rendered as blank buttons with env_color border
 */
void starkpad_grid_build(lv_obj_t *grid,
                         const starkpad_config_t *cfg,
                         size_t category_index,
                         size_t app_index)
{
    const starkpad_app_t *app = NULL;
    const starkpad_theme_t *theme = starkpad_theme_get();

    if (!grid || !theme) {
        return;
    }

    init_grid_dsc();
    lv_obj_set_grid_dsc_array(grid, col_dsc, row_dsc);

    /* Get the app if config is available */
    if (cfg) {
        app = starkpad_config_get_app(cfg, category_index, app_index);
    }

    /* Render ALL 60 buttons (12 cols x 5 rows) */
    for (size_t i = 0; i < GRID_SLOTS; ++i) {
        const starkpad_key_t *key = app ? app->keys[i] : NULL;
        
        size_t row = i / GRID_COLS;
        size_t col = i % GRID_COLS;

        lv_obj_t *btn = lv_btn_create(grid);
        lv_obj_set_grid_cell(btn,
                             LV_GRID_ALIGN_STRETCH, (lv_coord_t)col, 1,
                             LV_GRID_ALIGN_STRETCH, (lv_coord_t)row, 1);
        lv_obj_set_style_radius(btn, 0, 0);  /* Square corners */
        lv_obj_set_style_pad_all(btn, 4, 0);

        if (key) {
            /* Normal key with content */
            lv_obj_add_style(btn, &theme->style_key, 0);
            lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_text_align(btn, LV_TEXT_ALIGN_CENTER, 0);
            
            /* Register events for functional keys */
            lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_PRESSED, (void *)key);
            lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_RELEASED, (void *)key);
            lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_PRESS_LOST, (void *)key);
            lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_CLICKED, (void *)key);

            /* Try to load PNG icon first */
            bool icon_loaded = false;
            if (!util_str_empty(key->icon)) {
                char icon_path[512];
                snprintf(icon_path, sizeof(icon_path), "A:%s%s.png", GRID_ICON_BASE_PATH, key->icon);
                
                /* Check if file exists */
                char real_path[512];
                snprintf(real_path, sizeof(real_path), "%s%s.png", GRID_ICON_BASE_PATH, key->icon);
                FILE *f = fopen(real_path, "r");
                if (f) {
                    fclose(f);
                    
                    lv_obj_t *img = lv_image_create(btn);
                    lv_image_set_src(img, icon_path);
                    lv_obj_set_size(img, GRID_ICON_SIZE, GRID_ICON_SIZE);
                    lv_image_set_scale(img, (256 * GRID_ICON_SIZE) / 512);  /* Scale from ~512px to 36px */
                    
                    /* Recolor PNG icon to icon_color */
                    lv_obj_set_style_image_recolor(img, theme->color_icon, 0);
                    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
                    
                    icon_loaded = true;
                }
            }
            
            /* Label - displayed below icon (smaller) or prominently if no icon */
            if (!util_str_empty(key->label)) {
                lv_obj_t *text_label = lv_label_create(btn);
                lv_label_set_text(text_label, key->label);
                lv_obj_set_style_text_color(text_label, theme->color_text, 0);
                /* Smaller font if icon shown */
                lv_obj_set_style_text_font(text_label, icon_loaded ? &lv_font_montserrat_12 : &lv_font_montserrat_18, 0);
            }
        } else {
            /* Null/empty key - blank button with env_color border */
            lv_obj_add_style(btn, &theme->style_key_null, 0);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        }
    }
}

void starkpad_grid_rebuild(lv_obj_t *grid,
                           const starkpad_config_t *cfg,
                           size_t category_index,
                           size_t app_index)
{
    if (!grid) {
        return;
    }

    lv_obj_clean(grid);
    starkpad_grid_build(grid, cfg, category_index, app_index);
}
