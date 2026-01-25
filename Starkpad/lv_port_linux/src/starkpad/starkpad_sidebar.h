#ifndef STARKPAD_SIDEBAR_H
#define STARKPAD_SIDEBAR_H

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

void starkpad_sidebar_build(lv_obj_t *cat_col,
                            lv_obj_t *app_col,
                            const starkpad_config_t *cfg,
                            size_t selected_category,
                            size_t selected_app);
void starkpad_sidebar_rebuild_apps(lv_obj_t *app_col,
                                   const starkpad_config_t *cfg,
                                   size_t selected_category,
                                   size_t selected_app);
void starkpad_sidebar_update_category_highlight(lv_obj_t *cat_col,
                                                const starkpad_config_t *cfg,
                                                size_t selected_category);
void starkpad_sidebar_update_app_highlight(lv_obj_t *app_col,
                                           const starkpad_config_t *cfg,
                                           size_t selected_category,
                                           size_t selected_app);

#endif /* STARKPAD_SIDEBAR_H */
