#include "starkpad_ui.h"
#include "starkpad_theme.h"

#include <string.h>

/* ============================================================================
 * Position helpers based on layout mode
 * ============================================================================ */

static void position_touchpad(starkpad_ui_t *ui, bool left_layout, bool open)
{
    if (!ui || !ui->touchpad_area) return;
    
    int w = open ? TOUCHPAD_OPEN_W : TOUCHPAD_CLOSED_W;
    int x = left_layout ? POS_LEFT_TOUCHPAD_X : (SCREEN_W - w);
    
    lv_obj_set_pos(ui->touchpad_area, x, 0);
    lv_obj_set_size(ui->touchpad_area, w, TOUCHPAD_H);
}

static void position_category_col(starkpad_ui_t *ui, bool left_layout)
{
    if (!ui || !ui->cat_col) return;
    
    int x = left_layout ? POS_LEFT_CATEGORY_X : POS_RIGHT_CATEGORY_X;
    lv_obj_set_pos(ui->cat_col, x, 0);
    lv_obj_set_size(ui->cat_col, CATEGORY_COL_W, CATEGORY_COL_H);
}

static void position_subcategory_col(starkpad_ui_t *ui, bool left_layout)
{
    if (!ui || !ui->app_col) return;
    
    int x = left_layout ? POS_LEFT_SUBCATEGORY_X : POS_RIGHT_SUBCATEGORY_X;
    lv_obj_set_pos(ui->app_col, x, 0);
    lv_obj_set_size(ui->app_col, SUBCATEGORY_COL_W, SUBCATEGORY_COL_H);
}

static void position_grid(starkpad_ui_t *ui, bool left_layout)
{
    if (!ui || !ui->grid_container) return;
    
    int x = left_layout ? POS_LEFT_MACRO_GRID_X : POS_RIGHT_MACRO_GRID_X;
    lv_obj_set_pos(ui->grid_container, x, MACRO_GRID_Y);
    lv_obj_set_size(ui->grid_container, MACRO_GRID_W, MACRO_GRID_H);
    
    if (ui->grid) {
        /* Position macro grid 60px down to start at original 180px position (120+60) */
        lv_obj_set_pos(ui->grid, 0, 60);
        lv_obj_set_size(ui->grid, MACRO_GRID_W, 540);  /* Original macro grid height */
    }
}

static void position_header(starkpad_ui_t *ui, bool left_layout)
{
    if (!ui || !ui->header_area) return;
    
    /* Header spans the macro grid area width at top */
    int header_x = left_layout ? POS_LEFT_MACRO_GRID_X : POS_RIGHT_MACRO_GRID_X;
    lv_obj_set_pos(ui->header_area, header_x, 0);
    lv_obj_set_size(ui->header_area, MACRO_GRID_W, HEADER_ROW_H);
    
    /* Position keyboard button in corner based on layout */
    if (ui->keyboard_btn) {
        if (left_layout) {
            /* Touchpad on left: keyboard button at absolute right */
            int btn_x = POS_LEFT_TOP_KEY_X - header_x;
            lv_obj_set_pos(ui->keyboard_btn, btn_x, (HEADER_ROW_H - TOP_KEY_H) / 2);
        } else {
            /* Touchpad on right: keyboard button on left */
            int btn_x = POS_RIGHT_TOP_KEY_X - header_x;
            lv_obj_set_pos(ui->keyboard_btn, btn_x, (HEADER_ROW_H - TOP_KEY_H) / 2);
        }
    }
    
    /* Center clock in the header area - clean, prominent placement */
    if (ui->clock_label) {
        lv_obj_center(ui->clock_label);
    }
}

/* ============================================================================
 * Create dot pattern for touchpad visual
 * ============================================================================ */
static void create_touchpad_dots(lv_obj_t *touchpad_area)
{
    #define DOT_GRID_COLS 10
    #define DOT_GRID_ROWS 24
    #define DOT_SIZE 3
    #define DOT_SPACING 10
    
    const starkpad_theme_t *theme = starkpad_theme_get();
    
    lv_coord_t grid_w = DOT_GRID_COLS * DOT_SPACING;
    lv_coord_t grid_h = DOT_GRID_ROWS * DOT_SPACING;
    lv_coord_t start_x = (TOUCHPAD_CLOSED_W - grid_w) / 2;
    lv_coord_t start_y = (TOUCHPAD_H - grid_h) / 2;
    
    for (int row = 0; row < DOT_GRID_ROWS; row++) {
        for (int col = 0; col < DOT_GRID_COLS; col++) {
            lv_obj_t *dot = lv_obj_create(touchpad_area);
            lv_obj_set_size(dot, DOT_SIZE, DOT_SIZE);
            lv_obj_set_pos(dot, start_x + col * DOT_SPACING, 
                          start_y + row * DOT_SPACING);
            lv_obj_set_style_bg_color(dot, theme ? theme->color_env : lv_color_hex(0x1E2A38), 0);
            lv_obj_set_style_bg_opa(dot, LV_OPA_60, 0);
            lv_obj_set_style_border_width(dot, 0, 0);
            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
            lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        }
    }
}

/* ============================================================================
 * Apply styles to UI components
 * ============================================================================ */
static void apply_styles(starkpad_ui_t *ui)
{
    const starkpad_theme_t *theme = starkpad_theme_get();
    if (!theme) return;
    
    /* Root background */
    if (ui->root) {
        lv_obj_add_style(ui->root, &theme->style_bg, 0);
    }
    
    /* Touchpad area */
    if (ui->touchpad_area) {
        lv_obj_add_style(ui->touchpad_area, &theme->style_touchpad, 0);
    }
    
    /* Navigation columns */
    if (ui->cat_col) {
        lv_obj_add_style(ui->cat_col, &theme->style_panel, 0);
    }
    if (ui->app_col) {
        lv_obj_add_style(ui->app_col, &theme->style_subcategory_bg, 0);
    }
    
    /* Header */
    if (ui->header_area) {
        lv_obj_add_style(ui->header_area, &theme->style_panel, 0);
    }
    
    /* Grid container */
    if (ui->grid_container) {
        lv_obj_add_style(ui->grid_container, &theme->style_panel, 0);
        lv_obj_set_style_border_width(ui->grid_container, 0, 0);
    }
    if (ui->grid) {
        lv_obj_add_style(ui->grid, &theme->style_panel, 0);
        lv_obj_set_style_border_width(ui->grid, 0, 0);
    }
    
    /* Keyboard panel */
    if (ui->keyboard_panel) {
        lv_obj_add_style(ui->keyboard_panel, &theme->style_panel, 0);
        lv_obj_set_style_border_width(ui->keyboard_panel, 0, 0);
        lv_obj_set_style_pad_all(ui->keyboard_panel, 0, 0);
    }
    
    /* Keyboard button */
    if (ui->keyboard_btn) {
        lv_obj_add_style(ui->keyboard_btn, &theme->style_key, 0);
    }
    
    /* Clock label style */
    if (ui->clock_label) {
        lv_obj_add_style(ui->clock_label, &theme->style_clock, 0);
    }
}

/* ============================================================================
 * Public API: Create UI
 * ============================================================================ */
lv_obj_t *starkpad_ui_create(lv_obj_t *screen, starkpad_ui_t *ui_out)
{
    return starkpad_ui_create_with_config(screen, ui_out, NULL);
}

lv_obj_t *starkpad_ui_create_with_config(lv_obj_t *screen, starkpad_ui_t *ui_out, 
                                          const starkpad_config_t *cfg)
{
    if (!screen || !ui_out) {
        return NULL;
    }
    
    memset(ui_out, 0, sizeof(*ui_out));
    
    /* Determine layout mode */
    bool left_layout = cfg ? cfg->keyboard.touchpad_side_left : true;
    ui_out->touchpad_side_left = left_layout;
    ui_out->touchpad_open = false;
    ui_out->keyboard_visible = false;

    /* ========================================================================
     * Root container (1920x720, no scrolling, no padding)
     * ======================================================================== */
    ui_out->root = lv_obj_create(screen);
    lv_obj_set_size(ui_out->root, SCREEN_W, SCREEN_H);
    lv_obj_set_pos(ui_out->root, 0, 0);
    lv_obj_clear_flag(ui_out->root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(ui_out->root, 0, 0);
    lv_obj_set_style_border_width(ui_out->root, 0, 0);
    lv_obj_set_style_radius(ui_out->root, 0, 0);

    /* ========================================================================
     * Touchpad area (227x720 closed, 467x720 open)
     * Position: x=0 (left) or x=1693 (right)
     * ======================================================================== */
    ui_out->touchpad_area = lv_obj_create(ui_out->root);
    lv_obj_clear_flag(ui_out->touchpad_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ui_out->touchpad_area, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_all(ui_out->touchpad_area, 0, 0);
    lv_obj_set_style_radius(ui_out->touchpad_area, 0, 0);
    
    /* Create dot pattern */
    create_touchpad_dots(ui_out->touchpad_area);
    
    /* Touchpad mode label (hidden by default) */
    ui_out->touchpad_label = lv_label_create(ui_out->touchpad_area);
    lv_label_set_text(ui_out->touchpad_label, "TOUCHPAD");
    lv_obj_center(ui_out->touchpad_label);
    lv_obj_add_flag(ui_out->touchpad_label, LV_OBJ_FLAG_HIDDEN);

    /* ========================================================================
     * Category column (120x720)
     * Position: x=227 (left) or x=1573 (right)
     * ======================================================================== */
    ui_out->cat_col = lv_obj_create(ui_out->root);
    lv_obj_clear_flag(ui_out->cat_col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(ui_out->cat_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_out->cat_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(ui_out->cat_col, 0, 0);
    lv_obj_set_style_pad_row(ui_out->cat_col, 0, 0);
    lv_obj_set_style_radius(ui_out->cat_col, 0, 0);

    /* ========================================================================
     * Subcategory column (120x720)
     * Position: x=347 (left) or x=1453 (right)
     * ======================================================================== */
    ui_out->app_col = lv_obj_create(ui_out->root);
    lv_obj_clear_flag(ui_out->app_col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(ui_out->app_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_out->app_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(ui_out->app_col, 0, 0);
    lv_obj_set_style_pad_row(ui_out->app_col, 0, 0);
    lv_obj_set_style_radius(ui_out->app_col, 0, 0);

    /* ========================================================================
     * Header area (top 180px of macro area)
     * Contains clock and permanent keyboard button
     * ======================================================================== */
    ui_out->header_area = lv_obj_create(ui_out->root);
    lv_obj_clear_flag(ui_out->header_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(ui_out->header_area, 0, 0);
    lv_obj_set_style_radius(ui_out->header_area, 0, 0);
    
    /* Clock label */
    ui_out->clock_label = lv_label_create(ui_out->header_area);
    lv_label_set_text(ui_out->clock_label, "--:--");
    
    /* Permanent keyboard toggle button (120x108) */
    ui_out->keyboard_btn = lv_btn_create(ui_out->header_area);
    lv_obj_set_size(ui_out->keyboard_btn, TOP_KEY_W, TOP_KEY_H);
    lv_obj_set_style_radius(ui_out->keyboard_btn, 0, 0);
    lv_obj_set_flex_flow(ui_out->keyboard_btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_out->keyboard_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    /* Try to load PNG keyboard icon */
    lv_obj_t *kbd_icon = lv_image_create(ui_out->keyboard_btn);
    lv_image_set_src(kbd_icon, "A:/home/arduino/Starkpad/lv_port_linux/assets/icons/keyboard.png");
    lv_obj_set_size(kbd_icon, 32, 32);
    lv_image_set_scale(kbd_icon, (256 * 32) / 512);  /* Scale from ~512px to 32px */
    lv_obj_center(kbd_icon);  /* Center the icon */

    /* ========================================================================
     * Grid container (1440x540)
     * Position: x=480, y=180 (left) or x=0, y=180 (right)
     * ======================================================================== */
    ui_out->grid_container = lv_obj_create(ui_out->root);
    lv_obj_clear_flag(ui_out->grid_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(ui_out->grid_container, 0, 0);
    lv_obj_set_style_radius(ui_out->grid_container, 0, 0);

    /* ========================================================================
     * Macro grid (12x5 = 60 keys)
     * ======================================================================== */
    ui_out->grid = lv_obj_create(ui_out->grid_container);
    lv_obj_clear_flag(ui_out->grid, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(ui_out->grid, LV_LAYOUT_GRID);
    lv_obj_set_style_pad_all(ui_out->grid, 0, 0);
    lv_obj_set_style_pad_row(ui_out->grid, 0, 0);
    lv_obj_set_style_pad_column(ui_out->grid, 0, 0);
    lv_obj_set_style_radius(ui_out->grid, 0, 0);

    /* ========================================================================
     * System keyboard panel (hidden by default)
     * Positioned at Y=0 inside grid_container (starts at screen Y=120)
     * Full 600px height for suggestion strip + keys
     * ======================================================================== */
    ui_out->keyboard_panel = lv_obj_create(ui_out->grid_container);
    lv_obj_set_size(ui_out->keyboard_panel, MACRO_GRID_W, MACRO_GRID_H);
    lv_obj_set_pos(ui_out->keyboard_panel, 0, 0);
    lv_obj_add_flag(ui_out->keyboard_panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_out->keyboard_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_out->keyboard_panel, 0, 0);
    lv_obj_set_style_pad_all(ui_out->keyboard_panel, 0, 0);

    /* ========================================================================
     * Legacy compatibility pointers
     * ======================================================================== */
    ui_out->left_panel = ui_out->touchpad_area;
    ui_out->right_panel = ui_out->grid_container;
    ui_out->top_bar = ui_out->header_area;
    ui_out->pred_strip = NULL;
    ui_out->grid_area = ui_out->grid_container;

    /* ========================================================================
     * Apply styles and position everything
     * ======================================================================== */
    apply_styles(ui_out);
    starkpad_ui_update_layout(ui_out, left_layout);

    return ui_out->root;
}

/* ============================================================================
 * Update layout positions
 * ============================================================================ */
void starkpad_ui_update_layout(starkpad_ui_t *ui, bool touchpad_side_left)
{
    if (!ui) return;
    
    ui->touchpad_side_left = touchpad_side_left;
    
    position_touchpad(ui, touchpad_side_left, ui->touchpad_open);
    position_category_col(ui, touchpad_side_left);
    position_subcategory_col(ui, touchpad_side_left);
    position_header(ui, touchpad_side_left);
    position_grid(ui, touchpad_side_left);
}

/* ============================================================================
 * Touchpad animation callback
 * ============================================================================ */
static void touchpad_anim_cb(void *var, int32_t value)
{
    lv_obj_t *obj = (lv_obj_t *)var;
    lv_obj_set_width(obj, value);
}

/* ============================================================================
 * Set touchpad open/closed state with animation
 * ============================================================================ */
void starkpad_ui_set_touchpad_open(starkpad_ui_t *ui, bool open)
{
    if (!ui || !ui->touchpad_area) return;
    if (ui->touchpad_open == open) return;
    
    ui->touchpad_open = open;
    
    int start_w = open ? TOUCHPAD_CLOSED_W : TOUCHPAD_OPEN_W;
    int end_w = open ? TOUCHPAD_OPEN_W : TOUCHPAD_CLOSED_W;
    
    /* Animate width change */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, ui->touchpad_area);
    lv_anim_set_values(&a, start_w, end_w);
    lv_anim_set_time(&a, TOUCHPAD_ANIM_MS);
    lv_anim_set_exec_cb(&a, touchpad_anim_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
    
    /* Update touchpad position for right layout */
    if (!ui->touchpad_side_left) {
        int start_x = SCREEN_W - start_w;
        int end_x = SCREEN_W - end_w;
        
        lv_anim_t ax;
        lv_anim_init(&ax);
        lv_anim_set_var(&ax, ui->touchpad_area);
        lv_anim_set_values(&ax, start_x, end_x);
        lv_anim_set_time(&ax, TOUCHPAD_ANIM_MS);
        lv_anim_set_exec_cb(&ax, (lv_anim_exec_xcb_t)lv_obj_set_x);
        lv_anim_set_path_cb(&ax, lv_anim_path_linear);
        lv_anim_start(&ax);
    }
    
    /* Show/hide category and subcategory columns based on touchpad state */
    if (open) {
        lv_obj_set_style_opa(ui->cat_col, LV_OPA_40, 0);
        lv_obj_set_style_opa(ui->app_col, LV_OPA_40, 0);
        lv_obj_clear_flag(ui->touchpad_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_set_style_opa(ui->cat_col, LV_OPA_COVER, 0);
        lv_obj_set_style_opa(ui->app_col, LV_OPA_COVER, 0);
        lv_obj_add_flag(ui->touchpad_label, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ============================================================================
 * Toggle between macro grid and system keyboard
 * ============================================================================ */
void starkpad_ui_toggle_keyboard(starkpad_ui_t *ui)
{
    if (!ui || !ui->grid || !ui->keyboard_panel) return;
    
    ui->keyboard_visible = !ui->keyboard_visible;
    
    if (ui->keyboard_visible) {
        lv_obj_add_flag(ui->grid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui->keyboard_panel, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(ui->grid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(ui->keyboard_panel, LV_OBJ_FLAG_HIDDEN);
    }
}
