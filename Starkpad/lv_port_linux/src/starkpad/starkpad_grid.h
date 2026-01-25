#ifndef STARKPAD_GRID_H
#define STARKPAD_GRID_H

#include "lvgl/lvgl.h"
#include "starkpad_config.h"

void starkpad_grid_build(lv_obj_t *grid,
                         const starkpad_config_t *cfg,
                         size_t category_index,
                         size_t app_index);
void starkpad_grid_rebuild(lv_obj_t *grid,
                           const starkpad_config_t *cfg,
                           size_t category_index,
                           size_t app_index);

#endif /* STARKPAD_GRID_H */
