#include "starkpad_keyboard_suggest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================================
 * Configuration paths
 * ============================================================================ */
#define SUGGEST_BASE_PATH "/home/arduino/Starkpad/lv_port_linux/ui-config/suggestions/"
#define SUGGEST_BASE_DICT_FILE   SUGGEST_BASE_PATH "base_dict.txt"
#define SUGGEST_BASE_BIGRAM_FILE SUGGEST_BASE_PATH "base_bigrams.txt"
#define SUGGEST_USER_DICT_FILE   SUGGEST_BASE_PATH "user_dict.txt"
#define SUGGEST_USER_BIGRAM_FILE SUGGEST_BASE_PATH "user_bigrams.txt"

/* Maximum entries */
#define MAX_DICT_WORDS      50000
#define MAX_BIGRAM_ENTRIES  10000
#define MAX_BIGRAM_NEXT     8

/* Cache size */
#define CACHE_SIZE 16

/* ============================================================================
 * Internal data structures
 * ============================================================================ */

/* Bigram entry: word -> list of (next_word, score) */
typedef struct {
    char word[SUGGEST_MAX_WORD_LEN];
    char next[MAX_BIGRAM_NEXT][SUGGEST_MAX_WORD_LEN];
    int scores[MAX_BIGRAM_NEXT];
    size_t next_count;
} bigram_entry_t;

/* Dictionary: sorted array of words */
typedef struct {
    char (*words)[SUGGEST_MAX_WORD_LEN];
    size_t count;
    size_t capacity;
} dict_t;

/* Bigram map */
typedef struct {
    bigram_entry_t *entries;
    size_t count;
    size_t capacity;
} bigram_map_t;

/* Cache entry */
typedef struct {
    char query[SUGGEST_MAX_WORD_LEN];
    char context[SUGGEST_MAX_WORD_LEN];
    bool is_autocomplete;
    suggest_result_t result;
    bool valid;
} cache_entry_t;

/* Global state */
static struct {
    dict_t base_dict;
    dict_t user_dict;
    bigram_map_t base_bigrams;
    bigram_map_t user_bigrams;
    char user_name[SUGGEST_MAX_WORD_LEN];
    cache_entry_t cache[CACHE_SIZE];
    size_t cache_idx;
    bool ready;
} g_suggest;

/* Filler words to skip for context */
static const char *g_fillers[SUGGEST_FILLER_COUNT] = {
    "the", "a", "an", "to", "of", "and", "or", "in", "on", "for",
    "with", "is", "it", "i", "am", "are", "was", "were"
};

/* Fallback suggestions when nothing matches */
static const char *g_fallback[] = {"the", "a", "to", "and"};
#define FALLBACK_COUNT 4

/* ============================================================================
 * Helper functions
 * ============================================================================ */

static void str_tolower(char *s)
{
    for (; *s; ++s) {
        *s = (char)tolower((unsigned char)*s);
    }
}

static bool is_alpha_word(const char *s)
{
    if (!s || !*s) return false;
    for (; *s; ++s) {
        if (!isalpha((unsigned char)*s) && *s != '\'') return false;
    }
    return true;
}

static bool is_filler(const char *word)
{
    if (!word) return false;
    for (size_t i = 0; i < SUGGEST_FILLER_COUNT; i++) {
        if (strcasecmp(word, g_fillers[i]) == 0) return true;
    }
    return false;
}

static int cmp_word(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

/* ============================================================================
 * Dictionary operations
 * ============================================================================ */

static void dict_init(dict_t *d, size_t capacity)
{
    d->words = calloc(capacity, SUGGEST_MAX_WORD_LEN);
    d->count = 0;
    d->capacity = capacity;
}

static void dict_free(dict_t *d)
{
    free(d->words);
    d->words = NULL;
    d->count = 0;
    d->capacity = 0;
}

static bool dict_contains(const dict_t *d, const char *word)
{
    if (!d->words || d->count == 0) return false;
    /* Linear search since dictionary is frequency-sorted, not alphabetically sorted */
    for (size_t i = 0; i < d->count; i++) {
        if (strcmp(d->words[i], word) == 0) return true;
    }
    return false;
}

static bool dict_add(dict_t *d, const char *word)
{
    if (!d->words || d->count >= d->capacity) return false;
    if (dict_contains(d, word)) return false;
    
    strncpy(d->words[d->count], word, SUGGEST_MAX_WORD_LEN - 1);
    d->words[d->count][SUGGEST_MAX_WORD_LEN - 1] = '\0';
    d->count++;
    
    /* NOTE: Do NOT sort - preserve frequency order from file */
    return true;
}

static size_t dict_prefix_search(const dict_t *d, const char *prefix, 
                                  char results[][SUGGEST_MAX_WORD_LEN], size_t max_results)
{
    if (!d->words || d->count == 0 || !prefix || !*prefix) return 0;
    
    size_t prefix_len = strlen(prefix);
    size_t found = 0;
    
    /* Linear search through frequency-sorted dictionary
     * Dictionary is sorted by frequency (most common first), not alphabetically
     * So first N matches will be the most common words with this prefix */
    for (size_t i = 0; i < d->count && found < max_results; i++) {
        if (strncmp(d->words[i], prefix, prefix_len) == 0) {
            /* Skip exact match of the prefix itself */
            if (strcmp(d->words[i], prefix) == 0) {
                continue;
            }
            strncpy(results[found], d->words[i], SUGGEST_MAX_WORD_LEN - 1);
            results[found][SUGGEST_MAX_WORD_LEN - 1] = '\0';
            found++;
        }
    }
    
    return found;
}

static int dict_load(dict_t *d, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    
    char line[256];
    while (fgets(line, sizeof(line), f) && d->count < d->capacity) {
        /* Strip newline */
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        nl = strchr(line, '\r');
        if (nl) *nl = '\0';
        
        /* Skip empty lines */
        if (!line[0]) continue;
        
        /* Lowercase and validate */
        str_tolower(line);
        if (!is_alpha_word(line)) continue;
        
        strncpy(d->words[d->count], line, SUGGEST_MAX_WORD_LEN - 1);
        d->words[d->count][SUGGEST_MAX_WORD_LEN - 1] = '\0';
        d->count++;
    }
    
    fclose(f);
    
    /* NOTE: Do NOT sort - preserve frequency order from file */
    
    return 0;
}

static int dict_save(const dict_t *d, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    
    for (size_t i = 0; i < d->count; i++) {
        fprintf(f, "%s\n", d->words[i]);
    }
    
    fclose(f);
    return 0;
}

/* ============================================================================
 * Bigram operations
 * ============================================================================ */

static void bigram_init(bigram_map_t *b, size_t capacity)
{
    b->entries = calloc(capacity, sizeof(bigram_entry_t));
    b->count = 0;
    b->capacity = capacity;
}

static void bigram_free(bigram_map_t *b)
{
    free(b->entries);
    b->entries = NULL;
    b->count = 0;
    b->capacity = 0;
}

static bigram_entry_t *bigram_find(bigram_map_t *b, const char *word)
{
    for (size_t i = 0; i < b->count; i++) {
        if (strcmp(b->entries[i].word, word) == 0) {
            return &b->entries[i];
        }
    }
    return NULL;
}

static size_t bigram_get_next(const bigram_map_t *b, const char *word,
                               char results[][SUGGEST_MAX_WORD_LEN], size_t max_results)
{
    if (!b->entries || !word) return 0;
    
    for (size_t i = 0; i < b->count; i++) {
        if (strcmp(b->entries[i].word, word) == 0) {
            size_t n = b->entries[i].next_count;
            if (n > max_results) n = max_results;
            for (size_t j = 0; j < n; j++) {
                strncpy(results[j], b->entries[i].next[j], SUGGEST_MAX_WORD_LEN - 1);
                results[j][SUGGEST_MAX_WORD_LEN - 1] = '\0';
            }
            return n;
        }
    }
    return 0;
}

static bool bigram_add(bigram_map_t *b, const char *word, const char *next_word, int score)
{
    if (!b->entries || !word || !next_word) return false;
    
    bigram_entry_t *entry = bigram_find(b, word);
    
    if (!entry) {
        /* Create new entry */
        if (b->count >= b->capacity) return false;
        entry = &b->entries[b->count++];
        strncpy(entry->word, word, SUGGEST_MAX_WORD_LEN - 1);
        entry->word[SUGGEST_MAX_WORD_LEN - 1] = '\0';
        entry->next_count = 0;
    }
    
    /* Check if next_word already exists */
    for (size_t i = 0; i < entry->next_count; i++) {
        if (strcmp(entry->next[i], next_word) == 0) {
            entry->scores[i] += score; /* Boost existing */
            return true;
        }
    }
    
    /* Add new next word */
    if (entry->next_count < MAX_BIGRAM_NEXT) {
        strncpy(entry->next[entry->next_count], next_word, SUGGEST_MAX_WORD_LEN - 1);
        entry->next[entry->next_count][SUGGEST_MAX_WORD_LEN - 1] = '\0';
        entry->scores[entry->next_count] = score;
        entry->next_count++;
        return true;
    }
    
    return false;
}

static int bigram_load(bigram_map_t *b, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    
    char line[512];
    while (fgets(line, sizeof(line), f) && b->count < b->capacity) {
        /* Strip newline */
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        
        /* Format: word\tnext1:score next2:score ... */
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        
        *tab = '\0';
        char word[SUGGEST_MAX_WORD_LEN];
        strncpy(word, line, SUGGEST_MAX_WORD_LEN - 1);
        word[SUGGEST_MAX_WORD_LEN - 1] = '\0';
        str_tolower(word);
        
        char *rest = tab + 1;
        char *tok = strtok(rest, " ");
        while (tok) {
            char *colon = strchr(tok, ':');
            int score = 50; /* Default score */
            if (colon) {
                *colon = '\0';
                score = atoi(colon + 1);
            }
            
            char next[SUGGEST_MAX_WORD_LEN];
            strncpy(next, tok, SUGGEST_MAX_WORD_LEN - 1);
            next[SUGGEST_MAX_WORD_LEN - 1] = '\0';
            str_tolower(next);
            
            bigram_add(b, word, next, score);
            
            tok = strtok(NULL, " ");
        }
    }
    
    fclose(f);
    return 0;
}

static int bigram_save(const bigram_map_t *b, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    
    for (size_t i = 0; i < b->count; i++) {
        const bigram_entry_t *e = &b->entries[i];
        fprintf(f, "%s\t", e->word);
        for (size_t j = 0; j < e->next_count; j++) {
            if (j > 0) fprintf(f, " ");
            fprintf(f, "%s:%d", e->next[j], e->scores[j]);
        }
        fprintf(f, "\n");
    }
    
    fclose(f);
    return 0;
}

/* ============================================================================
 * Context parsing
 * ============================================================================ */

/* Extract current token (word being typed at cursor) */
static void get_current_token(const char *text, size_t cursor, char *token, size_t max_len)
{
    token[0] = '\0';
    if (!text || cursor == 0) return;
    
    /* Find start of current word */
    size_t start = cursor;
    while (start > 0 && isalpha((unsigned char)text[start - 1])) {
        start--;
    }
    
    /* Copy token */
    size_t len = cursor - start;
    if (len >= max_len) len = max_len - 1;
    
    strncpy(token, text + start, len);
    token[len] = '\0';
    str_tolower(token);
}

/* Extract last completed word before cursor */
static void get_last_word(const char *text, size_t cursor, char *word, size_t max_len)
{
    word[0] = '\0';
    if (!text || cursor == 0) return;
    
    /* Skip current token (if any) */
    size_t pos = cursor;
    while (pos > 0 && isalpha((unsigned char)text[pos - 1])) {
        pos--;
    }
    
    /* Skip whitespace */
    while (pos > 0 && !isalpha((unsigned char)text[pos - 1])) {
        pos--;
    }
    
    if (pos == 0) return;
    
    /* Find start of previous word */
    size_t end = pos;
    while (pos > 0 && isalpha((unsigned char)text[pos - 1])) {
        pos--;
    }
    
    size_t len = end - pos;
    if (len >= max_len) len = max_len - 1;
    
    strncpy(word, text + pos, len);
    word[len] = '\0';
    str_tolower(word);
}

/* Get context word (skip fillers) */
static void get_context_word(const char *text, size_t cursor, char *word, size_t max_len)
{
    char last[SUGGEST_MAX_WORD_LEN];
    get_last_word(text, cursor, last, SUGGEST_MAX_WORD_LEN);
    
    if (!last[0] || !is_filler(last)) {
        strncpy(word, last, max_len - 1);
        word[max_len - 1] = '\0';
        return;
    }
    
    /* Last word is filler, try the one before */
    size_t pos = cursor;
    
    /* Skip current token */
    while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
    while (pos > 0 && !isalpha((unsigned char)text[pos - 1])) pos--;
    
    /* Skip the filler word */
    while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
    while (pos > 0 && !isalpha((unsigned char)text[pos - 1])) pos--;
    
    if (pos == 0) {
        word[0] = '\0';
        return;
    }
    
    /* Find the word before filler */
    size_t end = pos;
    while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
    
    size_t len = end - pos;
    if (len >= max_len) len = max_len - 1;
    
    strncpy(word, text + pos, len);
    word[len] = '\0';
    str_tolower(word);
}

/* Check last two words for phrase matching */
static bool check_phrase_i_am(const char *text, size_t cursor)
{
    char last[SUGGEST_MAX_WORD_LEN];
    get_last_word(text, cursor, last, SUGGEST_MAX_WORD_LEN);
    
    /* Check for "i'm" or "im" */
    if (strcasecmp(last, "i'm") == 0 || strcasecmp(last, "im") == 0) {
        return true;
    }
    
    /* Check for "am" preceded by "i" */
    if (strcasecmp(last, "am") == 0) {
        /* Get word before "am" */
        size_t pos = cursor;
        while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
        while (pos > 0 && !isalpha((unsigned char)text[pos - 1])) pos--;
        while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
        while (pos > 0 && !isalpha((unsigned char)text[pos - 1])) pos--;
        
        if (pos == 0) {
            /* Check if starts with "i" */
            size_t end = 0;
            while (end < cursor && !isalpha((unsigned char)text[end])) end++;
            if (end < cursor && (text[end] == 'i' || text[end] == 'I')) {
                size_t word_end = end + 1;
                if (word_end >= cursor || !isalpha((unsigned char)text[word_end])) {
                    return true;
                }
            }
            return false;
        }
        
        size_t end = pos;
        while (pos > 0 && isalpha((unsigned char)text[pos - 1])) pos--;
        
        char prev[SUGGEST_MAX_WORD_LEN];
        size_t len = end - pos;
        if (len >= SUGGEST_MAX_WORD_LEN) len = SUGGEST_MAX_WORD_LEN - 1;
        strncpy(prev, text + pos, len);
        prev[len] = '\0';
        
        if (strcasecmp(prev, "i") == 0) {
            return true;
        }
    }
    
    return false;
}

static bool check_phrase_hello(const char *text, size_t cursor)
{
    char last[SUGGEST_MAX_WORD_LEN];
    get_last_word(text, cursor, last, SUGGEST_MAX_WORD_LEN);
    return strcasecmp(last, "hello") == 0;
}

/* ============================================================================
 * Cache operations
 * ============================================================================ */

static cache_entry_t *cache_lookup(const char *query, const char *context, bool is_autocomplete)
{
    for (size_t i = 0; i < CACHE_SIZE; i++) {
        cache_entry_t *e = &g_suggest.cache[i];
        if (e->valid && 
            e->is_autocomplete == is_autocomplete &&
            strcmp(e->query, query) == 0 &&
            strcmp(e->context, context) == 0) {
            return e;
        }
    }
    return NULL;
}

static void cache_store(const char *query, const char *context, bool is_autocomplete,
                        const suggest_result_t *result)
{
    cache_entry_t *e = &g_suggest.cache[g_suggest.cache_idx];
    g_suggest.cache_idx = (g_suggest.cache_idx + 1) % CACHE_SIZE;
    
    strncpy(e->query, query, SUGGEST_MAX_WORD_LEN - 1);
    e->query[SUGGEST_MAX_WORD_LEN - 1] = '\0';
    strncpy(e->context, context, SUGGEST_MAX_WORD_LEN - 1);
    e->context[SUGGEST_MAX_WORD_LEN - 1] = '\0';
    e->is_autocomplete = is_autocomplete;
    e->result = *result;
    e->valid = true;
}

/* ============================================================================
 * Result building helpers
 * ============================================================================ */

static bool result_contains(const suggest_result_t *r, const char *word)
{
    for (size_t i = 0; i < r->count; i++) {
        if (strcmp(r->words[i], word) == 0) return true;
    }
    return false;
}

static void result_add(suggest_result_t *r, const char *word, size_t max)
{
    if (!word || !*word || r->count >= max) return;
    if (!is_alpha_word(word)) return;
    if (result_contains(r, word)) return;
    
    strncpy(r->words[r->count], word, SUGGEST_MAX_WORD_LEN - 1);
    r->words[r->count][SUGGEST_MAX_WORD_LEN - 1] = '\0';
    str_tolower(r->words[r->count]);
    r->count++;
}

/* ============================================================================
 * Public API
 * ============================================================================ */

int suggest_init(const char *user_name)
{
    memset(&g_suggest, 0, sizeof(g_suggest));
    
    /* Set user name */
    if (user_name && *user_name) {
        strncpy(g_suggest.user_name, user_name, SUGGEST_MAX_WORD_LEN - 1);
        g_suggest.user_name[SUGGEST_MAX_WORD_LEN - 1] = '\0';
        str_tolower(g_suggest.user_name);
    } else {
        strcpy(g_suggest.user_name, "jan");
    }
    
    /* Initialize dictionaries */
    dict_init(&g_suggest.base_dict, MAX_DICT_WORDS);
    dict_init(&g_suggest.user_dict, MAX_DICT_WORDS / 10);
    bigram_init(&g_suggest.base_bigrams, MAX_BIGRAM_ENTRIES);
    bigram_init(&g_suggest.user_bigrams, MAX_BIGRAM_ENTRIES / 10);
    
    /* Load base dictionary */
    if (dict_load(&g_suggest.base_dict, SUGGEST_BASE_DICT_FILE) != 0) {
        /* Non-fatal: continue without base dict */
    }
    
    /* Load user dictionary */
    dict_load(&g_suggest.user_dict, SUGGEST_USER_DICT_FILE);
    
    /* Load bigrams */
    bigram_load(&g_suggest.base_bigrams, SUGGEST_BASE_BIGRAM_FILE);
    bigram_load(&g_suggest.user_bigrams, SUGGEST_USER_BIGRAM_FILE);
    
    g_suggest.ready = true;
    return 0;
}

void suggest_deinit(void)
{
    if (!g_suggest.ready) return;
    
    /* Save user data */
    dict_save(&g_suggest.user_dict, SUGGEST_USER_DICT_FILE);
    bigram_save(&g_suggest.user_bigrams, SUGGEST_USER_BIGRAM_FILE);
    
    dict_free(&g_suggest.base_dict);
    dict_free(&g_suggest.user_dict);
    bigram_free(&g_suggest.base_bigrams);
    bigram_free(&g_suggest.user_bigrams);
    
    memset(&g_suggest, 0, sizeof(g_suggest));
}

bool suggest_is_ready(void)
{
    return g_suggest.ready;
}

void suggest_set_user_name(const char *name)
{
    if (name && *name) {
        strncpy(g_suggest.user_name, name, SUGGEST_MAX_WORD_LEN - 1);
        g_suggest.user_name[SUGGEST_MAX_WORD_LEN - 1] = '\0';
        str_tolower(g_suggest.user_name);
    }
}

size_t suggest_get(const suggest_input_t *input, suggest_result_t *result)
{
    memset(result, 0, sizeof(*result));
    
    if (!g_suggest.ready) return 0;
    if (!input || !input->keyboard_active) return 0;
    
    size_t max_suggestions = input->max_suggestions;
    if (max_suggestions == 0 || max_suggestions > SUGGEST_MAX_RESULTS) {
        max_suggestions = SUGGEST_MAX_RESULTS;
    }
    
    /* Parse context */
    char current_token[SUGGEST_MAX_WORD_LEN];
    char context_word[SUGGEST_MAX_WORD_LEN];
    
    get_current_token(input->full_text, input->cursor_position, 
                      current_token, SUGGEST_MAX_WORD_LEN);
    get_context_word(input->full_text, input->cursor_position,
                     context_word, SUGGEST_MAX_WORD_LEN);
    
    /* Determine mode */
    bool is_autocomplete = false;
    if (input->last_action == SUGGEST_ACTION_TYPING && strlen(current_token) >= 1) {
        is_autocomplete = true;
    }
    
    /* Check cache */
    const char *cache_key = is_autocomplete ? current_token : context_word;
    cache_entry_t *cached = cache_lookup(cache_key, context_word, is_autocomplete);
    if (cached) {
        *result = cached->result;
        return result->count;
    }
    
    /* ==== PHRASE RULES (highest priority) ==== */
    
    /* "i am" / "i'm" / "im" → [user_name, "here", "a"] */
    if (check_phrase_i_am(input->full_text, input->cursor_position)) {
        result_add(result, g_suggest.user_name, max_suggestions);
        result_add(result, "here", max_suggestions);
        result_add(result, "a", max_suggestions);
    }
    
    /* "hello" → ["there", "here", user_name] */
    if (check_phrase_hello(input->full_text, input->cursor_position)) {
        result_add(result, "there", max_suggestions);
        result_add(result, "here", max_suggestions);
        result_add(result, g_suggest.user_name, max_suggestions);
    }
    
    if (result->count >= max_suggestions) {
        cache_store(cache_key, context_word, is_autocomplete, result);
        return result->count;
    }
    
    /* ==== MODE-SPECIFIC SUGGESTIONS ==== */
    
    if (is_autocomplete) {
        /* AUTOCOMPLETE: prefix matching */
        char matches[SUGGEST_MAX_RESULTS][SUGGEST_MAX_WORD_LEN];
        
        /* User dictionary first */
        size_t n = dict_prefix_search(&g_suggest.user_dict, current_token, 
                                       matches, max_suggestions);
        for (size_t i = 0; i < n && result->count < max_suggestions; i++) {
            result_add(result, matches[i], max_suggestions);
        }
        
        /* Base dictionary */
        n = dict_prefix_search(&g_suggest.base_dict, current_token,
                               matches, max_suggestions);
        
        for (size_t i = 0; i < n && result->count < max_suggestions; i++) {
            result_add(result, matches[i], max_suggestions);
        }
    } else {
        /* NEXT-WORD: bigram lookup */
        if (context_word[0]) {
            char next_words[MAX_BIGRAM_NEXT][SUGGEST_MAX_WORD_LEN];
            
            /* User bigrams first */
            size_t n = bigram_get_next(&g_suggest.user_bigrams, context_word,
                                        next_words, MAX_BIGRAM_NEXT);
            for (size_t i = 0; i < n && result->count < max_suggestions; i++) {
                result_add(result, next_words[i], max_suggestions);
            }
            
            /* Base bigrams */
            n = bigram_get_next(&g_suggest.base_bigrams, context_word,
                                next_words, MAX_BIGRAM_NEXT);
            for (size_t i = 0; i < n && result->count < max_suggestions; i++) {
                result_add(result, next_words[i], max_suggestions);
            }
        }
    }
    
    /* ==== FALLBACK ==== */
    if (result->count < max_suggestions) {
        for (size_t i = 0; i < FALLBACK_COUNT && result->count < max_suggestions; i++) {
            result_add(result, g_fallback[i], max_suggestions);
        }
    }
    
    cache_store(cache_key, context_word, is_autocomplete, result);
    return result->count;
}

void suggest_learn_word(const char *prev_word, const char *word)
{
    if (!g_suggest.ready || !word || !*word) return;
    
    char lower_word[SUGGEST_MAX_WORD_LEN];
    strncpy(lower_word, word, SUGGEST_MAX_WORD_LEN - 1);
    lower_word[SUGGEST_MAX_WORD_LEN - 1] = '\0';
    str_tolower(lower_word);
    
    if (!is_alpha_word(lower_word)) return;
    
    /* Add to user dictionary */
    if (!dict_contains(&g_suggest.base_dict, lower_word)) {
        dict_add(&g_suggest.user_dict, lower_word);
    }
    
    /* Add bigram if we have previous word */
    if (prev_word && *prev_word) {
        char lower_prev[SUGGEST_MAX_WORD_LEN];
        strncpy(lower_prev, prev_word, SUGGEST_MAX_WORD_LEN - 1);
        lower_prev[SUGGEST_MAX_WORD_LEN - 1] = '\0';
        str_tolower(lower_prev);
        
        if (is_alpha_word(lower_prev)) {
            bigram_add(&g_suggest.user_bigrams, lower_prev, lower_word, 10);
        }
    }
}
