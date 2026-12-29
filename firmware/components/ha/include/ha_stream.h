/* JSON parser for messages that do not fit into memory. It gets the text in pieces of any
 * size and builds a cJSON tree of only those parts that the caller wants. */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "cJSON.h"

#define HA_STREAM_DEPTH 32
#define HA_STREAM_TEXT 512 /* Longer texts are cut off, members with longer names left out. */

typedef enum {
    HA_KEEP,
    HA_SKIP,
    HA_KEEP_EMPTY, /* The member without its content. */
} ha_keep_t;

typedef struct ha_stream ha_stream_t;

typedef struct {
    /* Decides about a member of the innermost object stream->path[stream->depth - 1]. The
     * object has all members that were kept before this one. */
    ha_keep_t (*filter)(void *context, const ha_stream_t *stream, const char *key);
    /* An object is complete. Return false to remove it again. stream->path has its
     * parents. Only called for objects in arrays. */
    bool (*finished)(void *context, const ha_stream_t *stream, const cJSON *object);
    void *context;
    size_t max_bytes; /* Approximate size of the tree on the device. */
} ha_stream_config_t;

struct ha_stream {
    ha_stream_config_t config;
    const cJSON *path[HA_STREAM_DEPTH]; /* NULL: content is left out. */
    size_t depth;
    size_t bytes, peak_bytes;

    /* Internal. */
    cJSON *root;
    bool is_array[HA_STREAM_DEPTH];
    int state;
    bool failed;
    ha_keep_t keep;
    bool is_key;
    unsigned escape, code, high_surrogate;
    size_t length;
    char text[HA_STREAM_TEXT];
    char key[HA_STREAM_TEXT];
};

void ha_stream_begin(ha_stream_t *stream, const ha_stream_config_t *config);
void ha_stream_feed(ha_stream_t *stream, const char *text, size_t length);
/* Returns the tree, or NULL if the text was not valid or the tree too large. */
cJSON *ha_stream_end(ha_stream_t *stream);
