#include "ha_translations.h"

#include <stdlib.h>
#include <string.h>

#define PREFIX "component."

/* Only states and presets are shown, the answer contains much more. */
bool ha_translations_wants(const char *key)
{
    return strncmp(key, PREFIX, strlen(PREFIX)) == 0 && strstr(key, ".state.") &&
           (!strstr(key, ".state_attributes.") || strstr(key, ".preset_mode."));
}

static const char *useful_key(const cJSON *item)
{
    return cJSON_IsString(item) && ha_translations_wants(item->string)
               ? item->string + strlen(PREFIX)
               : NULL;
}

static int compare(const void *a, const void *b)
{
    return strcmp(((const ha_translation_t *)a)->key, ((const ha_translation_t *)b)->key);
}

static const char *append(char **end, const char *text)
{
    char *start = *end;
    size_t size = strlen(text) + 1;
    memcpy(start, text, size);
    *end += size;
    return start;
}

void ha_translations_set(ha_translations_t *translations, const cJSON *resources)
{
    ha_translations_clear(translations);
    size_t count = 0, bytes = 0;
    const cJSON *item;
    cJSON_ArrayForEach(item, resources) {
        const char *key = useful_key(item);
        if (key) {
            count++;
            bytes += strlen(key) + strlen(item->valuestring) + 2;
        }
    }
    ha_translation_t *items =
        count ? cJSON_malloc(count * sizeof(*items) + bytes) : NULL;
    if (!items) {
        return;
    }
    char *end = (char *)(items + count);
    size_t i = 0;
    cJSON_ArrayForEach(item, resources) {
        const char *key = useful_key(item);
        if (key) {
            items[i].key = append(&end, key);
            items[i++].text = append(&end, item->valuestring);
        }
    }
    qsort(items, count, sizeof(*items), compare);
    translations->items = items;
    translations->count = count;
}

void ha_translations_clear(ha_translations_t *translations)
{
    cJSON_free(translations->items);
    *translations = (ha_translations_t){0};
}

const char *ha_translations_find(const ha_translations_t *translations, const char *key)
{
    if (!translations->count) {
        return NULL;
    }
    const ha_translation_t wanted = {.key = key};
    const ha_translation_t *found = bsearch(&wanted, translations->items,
                                            translations->count, sizeof(wanted), compare);
    return found ? found->text : NULL;
}
