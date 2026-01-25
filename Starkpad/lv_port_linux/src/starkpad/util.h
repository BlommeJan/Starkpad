#ifndef STARKPAD_UTIL_H
#define STARKPAD_UTIL_H

#include <stdbool.h>
#include <stddef.h>

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

bool util_str_empty(const char *s);
const char *util_str_default(const char *s, const char *fallback);

#endif /* STARKPAD_UTIL_H */
