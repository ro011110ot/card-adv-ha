/* Allocation helpers. Running out of memory in small allocations is fatal by design:
 * large inputs are limited before they are parsed. */
#pragma once

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static inline bool ha_is_one_of(const char *text, const char *const *list, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (strcmp(text, list[i]) == 0) {
            return true;
        }
    }
    return false;
}

#define HA_IS_ONE_OF(text, list) ha_is_one_of(text, list, sizeof(list) / sizeof(list[0]))

static inline void *ha_grow(void *items, size_t count, size_t *capacity, size_t size)
{
    if (count < *capacity) {
        return items;
    }
    *capacity = *capacity ? *capacity * 2 : 8;
    items = realloc(items, *capacity * size);
    if (!items) {
        abort();
    }
    return items;
}

static inline char *ha_strdup(const char *text)
{
    if (!text) {
        return NULL;
    }
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);
    if (!copy) {
        abort();
    }
    return memcpy(copy, text, size);
}
