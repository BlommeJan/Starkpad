#include "util.h"

bool util_str_empty(const char *s)
{
    return (s == NULL) || (s[0] == '\0');
}

const char *util_str_default(const char *s, const char *fallback)
{
    return util_str_empty(s) ? fallback : s;
}
