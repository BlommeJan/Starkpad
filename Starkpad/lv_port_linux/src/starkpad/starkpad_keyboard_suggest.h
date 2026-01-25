#ifndef STARKPAD_KEYBOARD_SUGGEST_H
#define STARKPAD_KEYBOARD_SUGGEST_H

#include <stdbool.h>
#include <stddef.h>

/* Maximum suggestions returned */
#define SUGGEST_MAX_RESULTS 4

/* Maximum word length in dictionaries */
#define SUGGEST_MAX_WORD_LEN 32

/* Maximum text buffer length */
#define SUGGEST_MAX_TEXT_LEN 512

/* Filler words to skip for context selection */
#define SUGGEST_FILLER_COUNT 18

/**
 * Last action type for mode selection
 */
typedef enum {
    SUGGEST_ACTION_TYPING,      /* User is typing characters */
    SUGGEST_ACTION_SPACE,       /* User pressed space */
    SUGGEST_ACTION_SELECTION,   /* User tapped a suggestion chip */
    SUGGEST_ACTION_BACKSPACE,   /* User deleted character */
    SUGGEST_ACTION_NONE         /* No action yet */
} suggest_action_t;

/**
 * Suggestion input context
 */
typedef struct {
    char full_text[SUGGEST_MAX_TEXT_LEN];
    size_t cursor_position;
    suggest_action_t last_action;
    bool keyboard_active;
    size_t max_suggestions;
    char user_name[SUGGEST_MAX_WORD_LEN];
    char language[16];
} suggest_input_t;

/**
 * Suggestion result array
 */
typedef struct {
    char words[SUGGEST_MAX_RESULTS][SUGGEST_MAX_WORD_LEN];
    size_t count;
} suggest_result_t;

/**
 * @brief Initialize the suggestion engine
 * Loads dictionaries and bigrams into memory
 * @param user_name Default user name for phrase rules
 * @return 0 on success, -1 on error
 */
int suggest_init(const char *user_name);

/**
 * @brief Cleanup suggestion engine resources
 */
void suggest_deinit(void);

/**
 * @brief Get suggestions based on current context
 * @param input Current typing context
 * @param result Output suggestion array
 * @return Number of suggestions (0 to max_suggestions)
 */
size_t suggest_get(const suggest_input_t *input, suggest_result_t *result);

/**
 * @brief Record a completed word for learning
 * Updates user dictionary and bigrams
 * @param prev_word Previous word (for bigram) or NULL
 * @param word The completed word
 */
void suggest_learn_word(const char *prev_word, const char *word);

/**
 * @brief Check if suggestion engine is initialized
 */
bool suggest_is_ready(void);

/**
 * @brief Set user name for phrase rules
 */
void suggest_set_user_name(const char *name);

#endif /* STARKPAD_KEYBOARD_SUGGEST_H */
