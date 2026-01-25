#include "starkpad_topbar.h"
#include "starkpad_theme.h"

#include <stdio.h>
#include <time.h>

#include "lvgl/lvgl.h"

static starkpad_ui_t *g_ui = NULL;
static lv_timer_t *clock_timer = NULL;
static int last_minute = -1;

/* ============================================================================
 * Clock update
 * ============================================================================ */
static void update_clock_label(void)
{
    if (!g_ui || !g_ui->clock_label) {
        return;
    }
    
    time_t now = time(NULL);
    struct tm tm_now;
    char buf[6];

#if defined(_POSIX_THREAD_SAFE_FUNCTIONS)
    localtime_r(&now, &tm_now);
#else
    tm_now = *localtime(&now);
#endif

    if (tm_now.tm_min == last_minute) {
        return;
    }

    last_minute = tm_now.tm_min;
    strftime(buf, sizeof(buf), "%H:%M", &tm_now);
    lv_label_set_text(g_ui->clock_label, buf);
}

static void clock_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    update_clock_label();
}

/* ============================================================================
 * Keyboard toggle callback
 * ============================================================================ */
static void keyboard_btn_event_cb(lv_event_t *e)
{
    if (!e || lv_event_get_code(e) != LV_EVENT_CLICKED) {
        return;
    }
    
    if (g_ui) {
        starkpad_ui_toggle_keyboard(g_ui);
        printf("Keyboard toggled: %s\n", g_ui->keyboard_visible ? "visible" : "hidden");
    }
}

/* ============================================================================
 * Build topbar (header area with clock and keyboard button)
 * ============================================================================ */
void starkpad_topbar_build(starkpad_ui_t *ui)
{
    const starkpad_theme_t *theme = starkpad_theme_get();

    if (!ui || !theme) {
        return;
    }

    g_ui = ui;

    /* Clock label styling - large, centered, elegant */
    if (ui->clock_label) {
        lv_obj_add_style(ui->clock_label, &theme->style_clock, 0);
        
        /* Use 32pt Montserrat font for compact header */
        lv_obj_set_style_text_font(ui->clock_label, &lv_font_montserrat_32, 0);
        
        /* Use the accent/icon color for the clock to make it pop */
        lv_obj_set_style_text_color(ui->clock_label, theme->color_icon, 0);
        
        /* Add subtle letter spacing for elegance */
        lv_obj_set_style_text_letter_space(ui->clock_label, 6, 0);
    }

    /* Keyboard button (matches TOP_KEY dimensions) */
    if (ui->keyboard_btn) {
        lv_obj_remove_style_all(ui->keyboard_btn);
        lv_obj_add_style(ui->keyboard_btn, &theme->style_key, 0);
        lv_obj_set_size(ui->keyboard_btn, TOP_KEY_W, TOP_KEY_H);
        lv_obj_set_style_radius(ui->keyboard_btn, 0, 0);
        lv_obj_set_style_pad_all(ui->keyboard_btn, 4, 0);
        
        /* Apply icon color to the keyboard icon */
        lv_obj_t *kbd_icon = lv_obj_get_child(ui->keyboard_btn, 0);
        if (kbd_icon) {
            lv_obj_set_style_image_recolor(kbd_icon, theme->color_icon, 0);
            lv_obj_set_style_image_recolor_opa(kbd_icon, LV_OPA_COVER, 0);
        }
        
        /* Add click handler */
        lv_obj_add_event_cb(ui->keyboard_btn, keyboard_btn_event_cb, LV_EVENT_CLICKED, NULL);
    }

    /* Initial clock update */
    update_clock_label();

    /* Start clock timer (update every second) */
    if (!clock_timer) {
        clock_timer = lv_timer_create(clock_timer_cb, 1000, NULL);
    }
}

/* ============================================================================
 * Cleanup
 * ============================================================================ */
void starkpad_topbar_deinit(void)
{
    if (clock_timer) {
        lv_timer_del(clock_timer);
        clock_timer = NULL;
    }
    g_ui = NULL;
    last_minute = -1;
}
