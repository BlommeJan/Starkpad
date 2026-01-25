#ifndef STARKPAD_TOUCHPAD_H
#define STARKPAD_TOUCHPAD_H

#include <stdbool.h>

#include "starkpad_ui.h"

/**
 * @brief Initialize touchpad with new state machine behavior
 * 
 * Features:
 * - Press-and-hold (350ms) to expand
 * - Release doesn't instantly collapse
 * - 3-second inactivity timer before collapse
 * - Any interaction resets timer
 * - Smooth animations
 */
void starkpad_touchpad_init(starkpad_ui_t *ui);

/**
 * @brief Get touchpad expanded state
 * @return true if touchpad is expanded (in EXPANDED_HELD or EXPANDED_IDLE state)
 */
bool starkpad_touchpad_get_enabled(void);

/**
 * @brief Manually set touchpad expanded state
 * @param enabled true to expand, false to collapse
 */
void starkpad_touchpad_set_enabled(bool enabled);

/**
 * @brief Clean up touchpad timers (optional, call on app exit)
 */
void starkpad_touchpad_cleanup(void);

#endif /* STARKPAD_TOUCHPAD_H */
