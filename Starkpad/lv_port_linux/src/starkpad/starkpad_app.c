#include "starkpad_app.h"

#include "shidp.h"
#include "starkpad_config.h"
#include "starkpad_grid.h"
#include "starkpad_keyboard.h"
#include "starkpad_sidebar.h"
#include "starkpad_theme.h"
#include "starkpad_topbar.h"
#include "starkpad_touchpad.h"
#include "starkpad_ui.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <sys/stat.h>

/* SHIDP uses direct serial to /dev/ttyHS1 (MCU passthrough to RP2040) */

#define RELOAD_SIGNAL_FILE "/tmp/starkpad_reload_signal"

typedef struct {
    lv_obj_t *screen;
    starkpad_ui_t ui;
    starkpad_config_t config;
    starkpad_kb_layout_t keyboard_layout;
    size_t selected_category;
    size_t selected_app;
} starkpad_app_state_t;

static starkpad_app_state_t g_app;
static pid_t webserver_pid = 0;
static lv_timer_t *reload_check_timer = NULL;

/* Forward declaration */
static void check_reload_signal_cb(lv_timer_t *timer);

/* ============================================================================
 * Start webserver if not already running
 * ============================================================================ */
static void start_webserver(void)
{
    /* Check if webserver is already running via systemd */
    int status = system("systemctl is-active --quiet starkpad-webui");
    if (status == 0) {
        printf("Webserver already running via systemd\n");
        return;
    }

    /* Try to start via systemd first (preferred method - has proper capabilities) */
    printf("Starting webserver via systemd...\n");
    status = system("systemctl start starkpad-webui 2>/dev/null");
    if (status == 0) {
        printf("Webserver started via systemd\n");
        return;
    }

    /* Try with sudo if systemd start failed (user might not have direct systemd access) */
    printf("Trying to start webserver with sudo...\n");
    status = system("sudo systemctl start starkpad-webui 2>/dev/null");
    if (status == 0) {
        printf("Webserver started via systemd (with sudo)\n");
        return;
    }

    /* Fallback: start webserver directly as background process */
    /* Note: This may fail if we don't have CAP_NET_BIND_SERVICE for port 80 */
    printf("Attempting to start webserver directly (may require port 80 permissions)...\n");
    pid_t pid = fork();
    if (pid == 0) {
        /* Child process: start uvicorn */
        const char *web_server_dir = "/home/arduino/Starkpad/web-server";
        if (chdir(web_server_dir) != 0) {
            fprintf(stderr, "Warning: Could not change to webserver directory\n");
        }
        
        /* Redirect output to /dev/null to avoid interfering with main app */
        freopen("/dev/null", "w", stdout);
        freopen("/dev/null", "w", stderr);
        
        execl("/usr/bin/python3", "python3", "-m", "uvicorn", 
              "server:app", "--host", "0.0.0.0", "--port", "80", NULL);
        
        /* If execl fails, exit */
        fprintf(stderr, "Failed to start webserver: %s\n", strerror(errno));
        exit(1);
    } else if (pid > 0) {
        /* Parent process: save PID */
        webserver_pid = pid;
        printf("Webserver started with PID %d (direct mode)\n", pid);
    } else {
        /* Fork failed */
        fprintf(stderr, "Warning: Failed to fork webserver process: %s\n", strerror(errno));
        fprintf(stderr, "  Webserver may not be accessible. Check systemd service:\n");
        fprintf(stderr, "    sudo systemctl status starkpad-webui\n");
    }
}

/* ============================================================================
 * Build UI with current config
 * ============================================================================ */
static void starkpad_app_build_ui(void)
{
    /* Create UI with config for layout positioning */
    starkpad_ui_create_with_config(g_app.screen, &g_app.ui, &g_app.config);
    starkpad_theme_apply(g_app.ui.root);

    /* Build topbar (clock + keyboard toggle) */
    starkpad_topbar_build(&g_app.ui);

    /* Build sidebar navigation */
    starkpad_sidebar_build(g_app.ui.cat_col,
                           g_app.ui.app_col,
                           &g_app.config,
                           g_app.selected_category,
                           g_app.selected_app);

    /* Build macro grid */
    starkpad_grid_build(g_app.ui.grid,
                        &g_app.config,
                        g_app.selected_category,
                        g_app.selected_app);

    /* Build keyboard panel (using loaded layout) */
    if (g_app.ui.keyboard_panel && g_app.keyboard_layout.page_count > 0) {
        starkpad_keyboard_build(g_app.ui.keyboard_panel, &g_app.keyboard_layout);
    }

    /* Initialize touchpad */
    starkpad_touchpad_init(&g_app.ui);
}

/* ============================================================================
 * Initialize app
 * ============================================================================ */
int starkpad_app_init(void)
{
    memset(&g_app, 0, sizeof(g_app));

    /* Start webserver automatically */
    start_webserver();

    /* Initialize SHIDP direct serial (MCU passthrough to RP2040) */
    if (shidp_init(NULL) != 0) {
        fprintf(stderr, "Warning: SHIDP init failed (HID disabled)\n");
        fprintf(stderr, "  Make sure arduino-router is STOPPED:\n");
        fprintf(stderr, "    sudo systemctl stop arduino-router\n");
    }

    /* Load config from JSON file */
    starkpad_config_init(&g_app.config);
    if (starkpad_config_load(&g_app.config, STARKPAD_CONFIG_PATH) != 0) {
        fprintf(stderr, "Warning: config load failed, using defaults.\n");
    }

    /* Load keyboard layout based on language setting */
    if (starkpad_keyboard_load(&g_app.keyboard_layout, g_app.config.keyboard.language) != 0) {
        fprintf(stderr, "Warning: keyboard layout load failed for '%s'\n", 
                g_app.config.keyboard.language);
    }

    /* Initialize keyboard suggestion system */
    if (starkpad_keyboard_suggest_init("jan") != 0) {
        fprintf(stderr, "Warning: keyboard suggestion init failed\n");
    }

    /* Initialize theme with config colors */
    starkpad_theme_init(&g_app.config.theme);

    /* Create screen */
    g_app.screen = lv_obj_create(NULL);
    if (!g_app.screen) {
        return -1;
    }
    lv_scr_load(g_app.screen);

    /* Initialize selection state */
    g_app.selected_category = 0;
    g_app.selected_app = 0;

    /* Build the UI */
    starkpad_app_build_ui();
    
    /* Start timer to check for reload signal every second */
    reload_check_timer = lv_timer_create(check_reload_signal_cb, 1000, NULL);

    printf("Starkpad initialized: %zu categories, layout=%s, keyboard=%s\n",
           g_app.config.category_count,
           g_app.config.keyboard.touchpad_side_left ? "left" : "right",
           g_app.config.keyboard.language);

    return 0;
}

/* ============================================================================
 * Cleanup
 * ============================================================================ */
void starkpad_app_deinit(void)
{
    /* Stop reload check timer */
    if (reload_check_timer) {
        lv_timer_del(reload_check_timer);
        reload_check_timer = NULL;
    }
    
    /* Cleanup SHIDP communication */
    shidp_deinit();
    
    /* Note: Don't kill webserver here - let systemd manage it or let it run */
    /* If we started it directly, it will continue running in background */
    
    starkpad_topbar_deinit();
    starkpad_keyboard_suggest_deinit();
    starkpad_theme_deinit();
    starkpad_keyboard_free(&g_app.keyboard_layout);
    starkpad_config_free(&g_app.config);

    if (g_app.screen) {
        lv_obj_del(g_app.screen);
        g_app.screen = NULL;
    }

    memset(&g_app, 0, sizeof(g_app));
    webserver_pid = 0;
}

/* ============================================================================
 * Getters
 * ============================================================================ */
lv_obj_t *starkpad_app_get_screen(void)
{
    return g_app.screen;
}

const starkpad_config_t *starkpad_app_get_config(void)
{
    return &g_app.config;
}

size_t starkpad_app_get_selected_category(void)
{
    return g_app.selected_category;
}

size_t starkpad_app_get_selected_app(void)
{
    return g_app.selected_app;
}

/* ============================================================================
 * Category selection
 * ============================================================================ */
void starkpad_app_select_category(size_t index)
{
    if (index >= g_app.config.category_count) {
        return;
    }

    if (g_app.selected_category == index) {
        return;
    }

    g_app.selected_category = index;
    g_app.selected_app = 0;

    /* Update category highlight (folder connection) */
    starkpad_sidebar_update_category_highlight(g_app.ui.cat_col, 
                                               &g_app.config, 
                                               g_app.selected_category);
    
    /* Rebuild app column for new category */
    starkpad_sidebar_rebuild_apps(g_app.ui.app_col,
                                  &g_app.config,
                                  g_app.selected_category,
                                  g_app.selected_app);
    
    /* Rebuild grid for new category/app */
    starkpad_grid_rebuild(g_app.ui.grid,
                          &g_app.config,
                          g_app.selected_category,
                          g_app.selected_app);

    printf("Selected category: %zu\n", index);
}

/* ============================================================================
 * App (subcategory) selection
 * ============================================================================ */
void starkpad_app_select_app(size_t index)
{
    const starkpad_category_t *category = starkpad_config_get_category(&g_app.config, 
                                                                        g_app.selected_category);

    if (!category || index >= category->app_count) {
        return;
    }

    if (g_app.selected_app == index) {
        return;
    }

    g_app.selected_app = index;

    /* Update app highlight */
    starkpad_sidebar_update_app_highlight(g_app.ui.app_col,
                                          &g_app.config,
                                          g_app.selected_category,
                                          g_app.selected_app);

    /* Rebuild grid for new app */
    starkpad_grid_rebuild(g_app.ui.grid,
                          &g_app.config,
                          g_app.selected_category,
                          g_app.selected_app);

    printf("Selected app: %zu\n", index);
}

/* ============================================================================
 * Reload configuration from disk
 * ============================================================================ */
void starkpad_app_reload_config(void)
{
    printf("Reloading configuration...\n");
    
    /* Save current selection state */
    size_t saved_category = g_app.selected_category;
    size_t saved_app = g_app.selected_app;
    
    /* Free old config and keyboard layout */
    starkpad_config_free(&g_app.config);
    starkpad_keyboard_free(&g_app.keyboard_layout);
    
    /* Reload config from JSON file */
    starkpad_config_init(&g_app.config);
    if (starkpad_config_load(&g_app.config, STARKPAD_CONFIG_PATH) != 0) {
        fprintf(stderr, "Warning: config reload failed, using defaults.\n");
    }
    
    /* Reload keyboard layout based on (possibly new) language setting */
    if (starkpad_keyboard_load(&g_app.keyboard_layout, g_app.config.keyboard.language) != 0) {
        fprintf(stderr, "Warning: keyboard layout reload failed for '%s'\n", 
                g_app.config.keyboard.language);
    }
    
    /* Reinitialize theme with new colors */
    starkpad_theme_deinit();
    starkpad_theme_init(&g_app.config.theme);
    starkpad_theme_apply(g_app.ui.root);
    
    /* Restore selection state (or clamp to valid range) */
    if (saved_category >= g_app.config.category_count) {
        saved_category = 0;
    }
    g_app.selected_category = saved_category;
    
    const starkpad_category_t *category = starkpad_config_get_category(&g_app.config, 
                                                                        saved_category);
    if (category && saved_app >= category->app_count) {
        saved_app = 0;
    }
    g_app.selected_app = saved_app;
    
    /* Rebuild sidebar with new config */
    starkpad_sidebar_rebuild_apps(g_app.ui.app_col,
                                  &g_app.config,
                                  g_app.selected_category,
                                  g_app.selected_app);
    
    starkpad_sidebar_update_category_highlight(g_app.ui.cat_col,
                                               &g_app.config,
                                               g_app.selected_category);
    
    /* Rebuild grid with new config */
    starkpad_grid_rebuild(g_app.ui.grid,
                          &g_app.config,
                          g_app.selected_category,
                          g_app.selected_app);
    
    /* Rebuild keyboard with new layout */
    if (g_app.ui.keyboard_panel && g_app.keyboard_layout.page_count > 0) {
        /* Clear old keyboard */
        lv_obj_clean(g_app.ui.keyboard_panel);
        /* Build new one */
        starkpad_keyboard_build(g_app.ui.keyboard_panel, &g_app.keyboard_layout);
    }
    
    printf("Configuration reloaded successfully: %zu categories, layout=%s, keyboard=%s\n",
           g_app.config.category_count,
           g_app.config.keyboard.touchpad_side_left ? "left" : "right",
           g_app.config.keyboard.language);
}

/* ============================================================================
 * Timer callback to check for reload signal
 * ============================================================================ */
static void check_reload_signal_cb(lv_timer_t *timer)
{
    (void)timer;
    
    /* Check if signal file exists */
    struct stat st;
    if (stat(RELOAD_SIGNAL_FILE, &st) == 0) {
        /* Signal file exists - trigger reload */
        printf("Reload signal detected\n");
        
        /* Remove signal file */
        unlink(RELOAD_SIGNAL_FILE);
        
        /* Reload config */
        starkpad_app_reload_config();
    }
}
