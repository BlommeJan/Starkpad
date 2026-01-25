#ifndef STARKPAD_UI_H
#define STARKPAD_UI_H

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

/**
 * UI component structure for Starkpad
 * Layout positions depend on touchpad_side_left setting
 */
typedef struct {
    /* Root container (1920x720) */
    lv_obj_t *root;
    
    /* Navigation columns */
    lv_obj_t *touchpad_area;     /* 227x720 (closed) / 467x720 (open) */
    lv_obj_t *touchpad_label;    /* "TOUCHPAD MODE" label */
    lv_obj_t *cat_col;           /* Category column: 120x720 */
    lv_obj_t *app_col;           /* Subcategory column: 120x720 */
    
    /* Header area */
    lv_obj_t *header_area;       /* Top 180px row */
    lv_obj_t *clock_label;       /* Clock display (40pt) */
    lv_obj_t *keyboard_btn;      /* Permanent keyboard key (120x108) */
    
    /* Main content */
    lv_obj_t *grid_container;    /* Container for macro grid + keyboard */
    lv_obj_t *grid;              /* Macro grid (1440x540, 12x5 keys) */
    lv_obj_t *keyboard_panel;    /* System keyboard (hidden by default) */
    
    /* Legacy compatibility */
    lv_obj_t *left_panel;
    lv_obj_t *right_panel;
    lv_obj_t *top_bar;
    lv_obj_t *pred_strip;
    lv_obj_t *grid_area;
    
    /* Layout state */
    bool touchpad_side_left;     /* Current layout mode */
    bool touchpad_open;          /* Touchpad expanded state */
    bool keyboard_visible;       /* System keyboard showing */
    
} starkpad_ui_t;

/**
 * @brief Create the UI layout
 * @param screen Parent screen object
 * @param ui_out Output structure to populate
 * @param cfg Configuration for layout settings
 * @return Root object or NULL on failure
 */
lv_obj_t *starkpad_ui_create(lv_obj_t *screen, starkpad_ui_t *ui_out);

/**
 * @brief Create UI with specific config
 */
lv_obj_t *starkpad_ui_create_with_config(lv_obj_t *screen, starkpad_ui_t *ui_out, 
                                          const starkpad_config_t *cfg);

/**
 * @brief Update layout positions based on touchpad_side_left setting
 */
void starkpad_ui_update_layout(starkpad_ui_t *ui, bool touchpad_side_left);

/**
 * @brief Set touchpad expanded state with animation
 */
void starkpad_ui_set_touchpad_open(starkpad_ui_t *ui, bool open);

/**
 * @brief Toggle between macro grid and system keyboard
 */
void starkpad_ui_toggle_keyboard(starkpad_ui_t *ui);

#endif /* STARKPAD_UI_H */
