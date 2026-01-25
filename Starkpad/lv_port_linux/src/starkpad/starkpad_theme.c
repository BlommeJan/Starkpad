#include "starkpad_theme.h"

#include <string.h>

static starkpad_theme_t g_theme;
static bool g_theme_ready = false;

/* Default theme colors per spec */
#define DEFAULT_BG          0x0B0F14
#define DEFAULT_TEXT        0xEAEAEA
#define DEFAULT_ICON        0x00FFD1
#define DEFAULT_ENV         0x1E2A38

static void theme_reset(void)
{
    if (!g_theme_ready) {
        return;
    }

    lv_style_reset(&g_theme.style_bg);
    lv_style_reset(&g_theme.style_panel);
    lv_style_reset(&g_theme.style_key);
    lv_style_reset(&g_theme.style_key_active);
    lv_style_reset(&g_theme.style_key_null);
    lv_style_reset(&g_theme.style_nav_btn);
    lv_style_reset(&g_theme.style_nav_selected);
    lv_style_reset(&g_theme.style_subcategory_bg);
    lv_style_reset(&g_theme.style_clock);
    lv_style_reset(&g_theme.style_label_small);
    lv_style_reset(&g_theme.style_touchpad);
    
    memset(&g_theme, 0, sizeof(g_theme));
    g_theme_ready = false;
}

void starkpad_theme_init(const starkpad_theme_config_t *cfg)
{
    theme_reset();

    /* Set colors from config or defaults */
    uint32_t bg_color = cfg ? cfg->bg : DEFAULT_BG;
    uint32_t text_color = cfg ? cfg->text_color : DEFAULT_TEXT;
    uint32_t icon_color = cfg ? cfg->icon_color : DEFAULT_ICON;
    uint32_t env_color = cfg ? cfg->env_color : DEFAULT_ENV;
    uint32_t accent_color = cfg ? cfg->accent : DEFAULT_ICON;  /* Default to icon_color if not set */

    /* Primary colors */
    g_theme.color_bg = lv_color_hex(bg_color);
    g_theme.color_text = lv_color_hex(text_color);
    g_theme.color_icon = lv_color_hex(icon_color);
    g_theme.color_env = lv_color_hex(env_color);
    
    /* Legacy compatibility */
    g_theme.color_panel = g_theme.color_env;
    g_theme.color_key = g_theme.color_env;
    g_theme.color_key_text = g_theme.color_text;
    g_theme.color_accent = lv_color_hex(accent_color);

    /* ========================================================================
     * style_bg - Root background style
     * ======================================================================== */
    lv_style_init(&g_theme.style_bg);
    lv_style_set_bg_color(&g_theme.style_bg, g_theme.color_bg);
    lv_style_set_bg_opa(&g_theme.style_bg, LV_OPA_COVER);
    lv_style_set_text_color(&g_theme.style_bg, g_theme.color_text);
    lv_style_set_border_width(&g_theme.style_bg, 0);
    lv_style_set_radius(&g_theme.style_bg, 0);  /* Square corners */
    lv_style_set_pad_all(&g_theme.style_bg, 0);

    /* ========================================================================
     * style_panel - Panel/container background (env_color)
     * ======================================================================== */
    lv_style_init(&g_theme.style_panel);
    lv_style_set_bg_color(&g_theme.style_panel, g_theme.color_bg);
    lv_style_set_bg_opa(&g_theme.style_panel, LV_OPA_COVER);
    lv_style_set_text_color(&g_theme.style_panel, g_theme.color_text);
    lv_style_set_border_width(&g_theme.style_panel, 0);
    lv_style_set_radius(&g_theme.style_panel, 0);  /* Square corners */
    lv_style_set_pad_all(&g_theme.style_panel, 0);

    /* ========================================================================
     * style_key - Normal macro key button
     * Border uses accent_color (lines between), bg uses env_color (button fill)
     * Text color set to text_color for text labels
     * ======================================================================== */
    lv_style_init(&g_theme.style_key);
    lv_style_set_bg_color(&g_theme.style_key, g_theme.color_env);
    lv_style_set_bg_opa(&g_theme.style_key, LV_OPA_COVER);
    lv_style_set_border_color(&g_theme.style_key, g_theme.color_accent);
    lv_style_set_border_width(&g_theme.style_key, 1);
    lv_style_set_radius(&g_theme.style_key, 0);  /* Square corners */
    lv_style_set_text_color(&g_theme.style_key, g_theme.color_text);
    lv_style_set_pad_all(&g_theme.style_key, 4);

    /* ========================================================================
     * style_key_active - Pressed/active key state (icon_color bg)
     * ======================================================================== */
    lv_style_init(&g_theme.style_key_active);
    lv_style_set_bg_color(&g_theme.style_key_active, g_theme.color_icon);
    lv_style_set_bg_opa(&g_theme.style_key_active, LV_OPA_COVER);
    lv_style_set_border_width(&g_theme.style_key_active, 0);
    lv_style_set_radius(&g_theme.style_key_active, 0);  /* Square corners */
    lv_style_set_text_color(&g_theme.style_key_active, g_theme.color_bg);

    /* ========================================================================
     * style_key_null - Empty/null key slot
     * Border uses accent_color (lines between) for consistent grid visibility
     * ======================================================================== */
    lv_style_init(&g_theme.style_key_null);
    lv_style_set_bg_color(&g_theme.style_key_null, g_theme.color_bg);
    lv_style_set_bg_opa(&g_theme.style_key_null, LV_OPA_COVER);
    lv_style_set_border_color(&g_theme.style_key_null, g_theme.color_accent);
    lv_style_set_border_width(&g_theme.style_key_null, 1);
    lv_style_set_radius(&g_theme.style_key_null, 0);  /* Square corners */

    /* ========================================================================
     * style_nav_btn - Navigation button (category/subcategory)
     * 120x120 cells
     * Border uses accent_color (lines between)
     * ======================================================================== */
    lv_style_init(&g_theme.style_nav_btn);
    lv_style_set_bg_color(&g_theme.style_nav_btn, g_theme.color_bg);
    lv_style_set_bg_opa(&g_theme.style_nav_btn, LV_OPA_COVER);
    lv_style_set_border_color(&g_theme.style_nav_btn, g_theme.color_accent);
    lv_style_set_border_width(&g_theme.style_nav_btn, 1);
    lv_style_set_radius(&g_theme.style_nav_btn, 0);  /* Square corners */
    lv_style_set_text_color(&g_theme.style_nav_btn, g_theme.color_text);
    lv_style_set_pad_all(&g_theme.style_nav_btn, 8);

    /* ========================================================================
     * style_nav_selected - Selected category (env_color background)
     * ======================================================================== */
    lv_style_init(&g_theme.style_nav_selected);
    lv_style_set_bg_color(&g_theme.style_nav_selected, g_theme.color_env);
    lv_style_set_bg_opa(&g_theme.style_nav_selected, LV_OPA_COVER);
    lv_style_set_border_width(&g_theme.style_nav_selected, 0);
    lv_style_set_radius(&g_theme.style_nav_selected, 0);
    lv_style_set_text_color(&g_theme.style_nav_selected, g_theme.color_icon);

    /* ========================================================================
     * style_subcategory_bg - Subcategory column with folder connection
     * Filled with env_color when category is selected
     * ======================================================================== */
    lv_style_init(&g_theme.style_subcategory_bg);
    lv_style_set_bg_color(&g_theme.style_subcategory_bg, g_theme.color_env);
    lv_style_set_bg_opa(&g_theme.style_subcategory_bg, LV_OPA_COVER);
    lv_style_set_border_width(&g_theme.style_subcategory_bg, 0);
    lv_style_set_radius(&g_theme.style_subcategory_bg, 0);

    /* ========================================================================
     * style_clock - Clock text (40pt)
     * Uses icon_color for visibility
     * ======================================================================== */
    lv_style_init(&g_theme.style_clock);
    lv_style_set_text_color(&g_theme.style_clock, g_theme.color_icon);
    /* Font size set via lv_obj_set_style_text_font() in topbar */

    /* ========================================================================
     * style_label_small - Subcategory icon labels (24pt)
     * ======================================================================== */
    lv_style_init(&g_theme.style_label_small);
    lv_style_set_text_color(&g_theme.style_label_small, g_theme.color_text);
    /* Font size set via lv_obj_set_style_text_font() in sidebar */

    /* ========================================================================
     * style_touchpad - Touchpad area
     * Border uses accent_color
     * ======================================================================== */
    lv_style_init(&g_theme.style_touchpad);
    lv_style_set_bg_color(&g_theme.style_touchpad, g_theme.color_bg);
    lv_style_set_bg_opa(&g_theme.style_touchpad, LV_OPA_COVER);
    lv_style_set_border_color(&g_theme.style_touchpad, g_theme.color_accent);
    lv_style_set_border_width(&g_theme.style_touchpad, 1);
    lv_style_set_radius(&g_theme.style_touchpad, 0);

    g_theme_ready = true;
}

void starkpad_theme_deinit(void)
{
    theme_reset();
}

void starkpad_theme_apply(lv_obj_t *root)
{
    if (!root) {
        return;
    }

    if (!g_theme_ready) {
        starkpad_theme_init(NULL);
    }

    lv_obj_add_style(root, &g_theme.style_bg, 0);
}

const starkpad_theme_t *starkpad_theme_get(void)
{
    if (!g_theme_ready) {
        return NULL;
    }
    return &g_theme;
}
