#include "starkpad_sidebar.h"
#include "starkpad_app.h"
#include "starkpad_theme.h"
#include "util.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Icon configuration */
#define SIDEBAR_ICON_BASE_PATH "/home/arduino/Starkpad/lv_port_linux/assets/icons/"
#define SIDEBAR_ICON_SIZE 36

/* ============================================================================
 * Style application helpers
 * ============================================================================ */

static void apply_category_style(lv_obj_t *btn, bool selected, const starkpad_theme_t *theme)
{
    if (!btn || !theme) {
        return;
    }

    if (selected) {
        /* Selected: env_color background, icon_color text */
        lv_obj_add_style(btn, &theme->style_nav_selected, 0);
    } else {
        /* Unselected: normal nav button style */
        lv_obj_add_style(btn, &theme->style_nav_btn, 0);
    }
}

static void apply_app_style(lv_obj_t *btn, bool selected, const starkpad_theme_t *theme)
{
    if (!btn || !theme) {
        return;
    }

    /* Subcategory buttons always have env_color background */
    lv_obj_set_style_bg_color(btn, theme->color_env, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(btn, theme->color_text, 0);
    
    if (selected) {
        /* Selected app: border highlight only (keep env_color bg) */
        lv_obj_set_style_border_color(btn, theme->color_icon, 0);
        lv_obj_set_style_border_width(btn, 2, 0);
    } else {
        /* Unselected: subtle border */
        lv_obj_set_style_border_color(btn, theme->color_env, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
    }
}

/* ============================================================================
 * Event callbacks
 * ============================================================================ */

static void category_btn_event_cb(lv_event_t *e)
{
    size_t index = (size_t)(uintptr_t)lv_event_get_user_data(e);
    starkpad_app_select_category(index);
}

static void app_btn_event_cb(lv_event_t *e)
{
    size_t index = (size_t)(uintptr_t)lv_event_get_user_data(e);
    starkpad_app_select_app(index);
}

/* ============================================================================
 * Create a navigation button (120x120 cell)
 * ============================================================================ */
static lv_obj_t *create_nav_button(lv_obj_t *parent,
                                   const char *icon,
                                   const char *label,
                                   lv_event_cb_t cb,
                                   size_t index)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, NAV_CELL_W, NAV_CELL_H);  /* 120x120 per spec */
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(btn, 8, 0);
    lv_obj_set_style_radius(btn, 0, 0);  /* Square corners */
    lv_obj_set_style_text_align(btn, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, (void *)(uintptr_t)index);

    /* Try to load PNG icon */
    bool icon_loaded = false;
    if (!util_str_empty(icon) && theme) {
        char icon_path[512];
        snprintf(icon_path, sizeof(icon_path), "A:%s%s.png", SIDEBAR_ICON_BASE_PATH, icon);
        
        /* Check if file exists */
        char real_path[512];
        snprintf(real_path, sizeof(real_path), "%s%s.png", SIDEBAR_ICON_BASE_PATH, icon);
        FILE *f = fopen(real_path, "r");
        if (f) {
            fclose(f);
            
            lv_obj_t *img = lv_image_create(btn);
            lv_image_set_src(img, icon_path);
            lv_obj_set_size(img, SIDEBAR_ICON_SIZE, SIDEBAR_ICON_SIZE);
            lv_image_set_scale(img, (256 * SIDEBAR_ICON_SIZE) / 512);  /* Scale from ~512px to 36px */
            
            /* Recolor PNG icon to icon_color */
            lv_obj_set_style_image_recolor(img, theme->color_icon, 0);
            lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
            
            icon_loaded = true;
        }
    }
    
    /* Label - smaller text below icon, or larger if no icon */
    if (!util_str_empty(label)) {
        lv_obj_t *text_label = lv_label_create(btn);
        lv_label_set_text(text_label, label);
        if (theme) {
            lv_obj_set_style_text_color(text_label, theme->color_text, 0);
            /* Smaller font if icon shown, larger if label only */
            lv_obj_set_style_text_font(text_label, icon_loaded ? &lv_font_montserrat_12 : &lv_font_montserrat_16, 0);
        }
    }

    return btn;
}

/* ============================================================================
 * Build category sidebar (left column, 120x720)
 * ============================================================================ */
void starkpad_sidebar_build(lv_obj_t *cat_col,
                            lv_obj_t *app_col,
                            const starkpad_config_t *cfg,
                            size_t selected_category,
                            size_t selected_app)
{
    const starkpad_theme_t *theme = starkpad_theme_get();

    if (!cat_col || !app_col || !theme) {
        return;
    }

    lv_obj_clean(cat_col);
    lv_obj_clean(app_col);

    if (!cfg) {
        return;
    }

    /* Build category buttons */
    for (size_t i = 0; i < cfg->category_count; ++i) {
        const starkpad_category_t *category = &cfg->categories[i];
        
        lv_obj_t *btn = create_nav_button(cat_col, 
                                          category->icon, 
                                          category->label, 
                                          category_btn_event_cb, 
                                          i);
        apply_category_style(btn, i == selected_category, theme);
    }

    /* Build app buttons for selected category */
    starkpad_sidebar_rebuild_apps(app_col, cfg, selected_category, selected_app);
    
    /* Apply folder connection: fill subcategory column with env_color */
    lv_obj_add_style(app_col, &theme->style_subcategory_bg, 0);
}

/* ============================================================================
 * Rebuild app column for selected category
 * ============================================================================ */
void starkpad_sidebar_rebuild_apps(lv_obj_t *app_col,
                                   const starkpad_config_t *cfg,
                                   size_t selected_category,
                                   size_t selected_app)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    const starkpad_category_t *category = starkpad_config_get_category(cfg, selected_category);

    if (!app_col || !cfg || !theme) {
        return;
    }

    lv_obj_clean(app_col);

    if (!category) {
        return;
    }

    for (size_t i = 0; i < category->app_count; ++i) {
        const starkpad_app_t *app = &category->apps[i];

        lv_obj_t *btn = create_nav_button(app_col,
                                          app->icon,
                                          app->label,
                                          app_btn_event_cb,
                                          i);
        apply_app_style(btn, i == selected_app, theme);
    }
}

/* ============================================================================
 * Update category highlight (folder connection visual)
 * ============================================================================ */
void starkpad_sidebar_update_category_highlight(lv_obj_t *cat_col,
                                                const starkpad_config_t *cfg,
                                                size_t selected_category)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    uint32_t child_count = 0;

    if (!cat_col || !cfg || !theme) {
        return;
    }

    child_count = lv_obj_get_child_count(cat_col);

    for (uint32_t i = 0; i < child_count; ++i) {
        lv_obj_t *btn = lv_obj_get_child(cat_col, (int32_t)i);
        
        /* Remove all styles and reapply */
        lv_obj_remove_style_all(btn);
        apply_category_style(btn, i == selected_category, theme);
        
        /* Re-apply fixed size and layout (120x120 per spec) */
        lv_obj_set_size(btn, NAV_CELL_W, NAV_CELL_H);
        lv_obj_set_style_radius(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 8, 0);
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    }
}

/* ============================================================================
 * Update app highlight
 * ============================================================================ */
void starkpad_sidebar_update_app_highlight(lv_obj_t *app_col,
                                           const starkpad_config_t *cfg,
                                           size_t selected_category,
                                           size_t selected_app)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    uint32_t child_count = 0;
    
    (void)selected_category;  /* Unused but kept for API consistency */

    if (!app_col || !cfg || !theme) {
        return;
    }

    child_count = lv_obj_get_child_count(app_col);

    for (uint32_t i = 0; i < child_count; ++i) {
        lv_obj_t *btn = lv_obj_get_child(app_col, (int32_t)i);
        
        /* Remove all styles and reapply */
        lv_obj_remove_style_all(btn);
        apply_app_style(btn, i == selected_app, theme);
        
        /* Re-apply fixed size and layout (120x120 per spec) */
        lv_obj_set_size(btn, NAV_CELL_W, NAV_CELL_H);
        lv_obj_set_style_radius(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 8, 0);
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    }
}
