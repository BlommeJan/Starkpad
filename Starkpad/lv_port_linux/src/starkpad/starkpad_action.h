#ifndef STARKPAD_ACTION_H
#define STARKPAD_ACTION_H

#include "../lib/cJSON.h"

/**
 * @brief Execute an action from JSON string
 * @param action_json JSON string like {"t":"key","k":"A","m":["CTRL"]}
 */
void execute_action(const char *action_json);

/**
 * @brief Execute an action from parsed cJSON object
 * @param action Parsed cJSON action object
 */
void execute_action_obj(cJSON *action);

#endif /* STARKPAD_ACTION_H */
