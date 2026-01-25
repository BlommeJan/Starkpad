#ifndef STARKPAD_THEME_H
#define STARKPAD_THEME_H

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

/**
 * Theme structure for Starkpad UI
 * All corner radii are 0px (strictly square per spec)
 */
typedef struct {
    /* Colors from config */
    lv_color_t color_bg;        /* Background: #0B0F14 */
    lv_color_t color_text;      /* Text/Icons: #EAEAEA */
    lv_color_t color_icon;      /* Primary/Active: #00FFD1 */
    lv_color_t color_env;       /* Environment/Borders: #1E2A38 */
    
    /* Legacy color names for compatibility */
    lv_color_t color_panel;
    lv_color_t color_key;
    lv_color_t color_key_text;
    lv_color_t color_accent;
    
    /* Base styles */
    lv_style_t style_bg;            /* Root background */
    lv_style_t style_panel;         /* Panel/container background */
    
    /* Key/button styles */
    lv_style_t style_key;           /* Normal macro key */
    lv_style_t style_key_active;    /* Pressed/active state */
    lv_style_t style_key_null;      /* Null/empty key (env_color border) */
    
    /* Navigation styles */
    lv_style_t style_nav_btn;       /* Category/subcategory button */
    lv_style_t style_nav_selected;  /* Selected category */
    lv_style_t style_subcategory_bg;/* Subcategory column when folder active */
    
    /* Typography styles */
    lv_style_t style_clock;         /* 40pt clock text */
    lv_style_t style_label_small;   /* 24pt subcategory labels */
    
    /* Touchpad style */
    lv_style_t style_touchpad;
    
} starkpad_theme_t;

/**
 * @brief Initialize theme with config
 */
void starkpad_theme_init(const starkpad_theme_config_t *cfg);

/**
 * @brief Cleanup theme resources
 */
void starkpad_theme_deinit(void);

/**
 * @brief Apply base background style to root object
 */
void starkpad_theme_apply(lv_obj_t *root);

/**
 * @brief Get theme singleton
 */
const starkpad_theme_t *starkpad_theme_get(void);

#endif /* STARKPAD_THEME_H */
