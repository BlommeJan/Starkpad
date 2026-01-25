#ifndef STARKPAD_APP_H
#define STARKPAD_APP_H

#include <stddef.h>

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

int starkpad_app_init(void);
void starkpad_app_deinit(void);
void starkpad_app_reload_config(void);

lv_obj_t *starkpad_app_get_screen(void);

void starkpad_app_select_category(size_t index);
void starkpad_app_select_app(size_t index);

size_t starkpad_app_get_selected_category(void);
size_t starkpad_app_get_selected_app(void);

const starkpad_config_t *starkpad_app_get_config(void);

#endif /* STARKPAD_APP_H */
