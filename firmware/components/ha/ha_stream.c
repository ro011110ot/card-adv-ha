#include "ha_stream.h"

#include <stdlib.h>
#include <string.h>

/* A cJSON item and the overhead of two allocations on the 32-bit device. */
#define NODE_BYTES 48
#define TEXT_OVERHEAD_BYTES 8

enum {
    STATE_VALUE,
    STATE_FIRST_VALUE, /* Or the end of an empty array. */
    STATE_FIRST_KEY,   /* Or the end of an empty object. */
    STATE_KEY,
    STATE_COLON,
    STATE_NEXT, /* Comma or end. */
    STATE_TEXT,
    STATE_LITERAL,
    STATE_DONE,
};

void ha_stream_begin(ha_stream_t *stream, const ha_stream_config_t *config)
{
    cJSON_Delete(stream->root);
    stream->config = *config;
    stream->root = NULL;
    stream->depth = stream->bytes = stream->peak_bytes = stream->length = 0;
    stream->state = STATE_VALUE;
    stream->failed = false;
    stream->keep = HA_KEEP;
    stream->escape = stream->code = stream->high_surrogate = 0;
}

static size_t text_bytes(const char *text)
{
    return text ? strlen(text) + 1 + TEXT_OVERHEAD_BYTES : 0;
}

static size_t tree_bytes(const cJSON *node)
{
    size_t bytes = NODE_BYTES + text_bytes(node->string) + text_bytes(node->valuestring);
    for (const cJSON *child = node->child; child; child = child->next) {
        bytes += tree_bytes(child);
    }
    return bytes;
}

static bool is_stored(const ha_stream_t *stream)
{
    return stream->keep != HA_SKIP &&
           (stream->depth == 0 || stream->path[stream->depth - 1]);
}

/* Takes ownership of node. */
static void store(ha_stream_t *stream, cJSON *node)
{
    if (!node) {
        stream->failed = true;
        return;
    }
    cJSON *parent = stream->depth ? (cJSON *)stream->path[stream->depth - 1] : NULL;
    bool ok = true;
    if (!parent) {
        stream->root = node;
    } else if (cJSON_IsArray(parent)) {
        ok = cJSON_AddItemToArray(parent, node);
    } else {
        ok = cJSON_AddItemToObject(parent, stream->key, node);
    }
    stream->bytes += NODE_BYTES + text_bytes(node->string) + text_bytes(node->valuestring);
    if (stream->bytes > stream->peak_bytes) {
        stream->peak_bytes = stream->bytes;
    }
    if (!ok) {
        cJSON_Delete(node);
    }
    stream->failed = !ok || stream->bytes > stream->config.max_bytes;
}

static void value_done(ha_stream_t *stream)
{
    stream->keep = HA_KEEP;
    stream->state = stream->depth ? STATE_NEXT : STATE_DONE;
}

static void open_container(ha_stream_t *stream, bool is_array)
{
    if (stream->depth == HA_STREAM_DEPTH) {
        stream->failed = true;
        return;
    }
    cJSON *node = NULL;
    if (is_stored(stream)) {
        node = is_array ? cJSON_CreateArray() : cJSON_CreateObject();
        store(stream, node);
        if (stream->failed) {
            return;
        }
    }
    stream->is_array[stream->depth] = is_array;
    stream->path[stream->depth++] = stream->keep == HA_KEEP ? node : NULL;
    stream->keep = HA_KEEP;
    stream->state = is_array ? STATE_FIRST_VALUE : STATE_FIRST_KEY;
}

static void close_container(ha_stream_t *stream, bool is_array)
{
    if (stream->depth == 0 || stream->is_array[stream->depth - 1] != is_array) {
        stream->failed = true;
        return;
    }
    cJSON *node = (cJSON *)stream->path[--stream->depth];
    cJSON *parent = stream->depth ? (cJSON *)stream->path[stream->depth - 1] : NULL;
    if (node && !is_array && cJSON_IsArray(parent) && stream->config.finished &&
        !stream->config.finished(stream->config.context, stream, node)) {
        stream->bytes -= tree_bytes(node);
        cJSON_Delete(cJSON_DetachItemViaPointer(parent, node));
    }
    value_done(stream);
}

/* Removes the rest of a character that was cut off. */
static void trim_character(ha_stream_t *stream)
{
    size_t start = stream->length;
    while (start > 0 && (stream->text[start - 1] & 0xC0) == 0x80) {
        start--;
    }
    if (start == 0) {
        return;
    }
    unsigned char lead = (unsigned char)stream->text[start - 1];
    size_t wanted = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (stream->length - (start - 1) < wanted) {
        stream->length = start - 1;
    }
}

static void text_done(ha_stream_t *stream)
{
    bool cut = stream->length >= HA_STREAM_TEXT;
    if (cut) {
        stream->length = HA_STREAM_TEXT - 1;
        trim_character(stream);
    }
    stream->text[stream->length] = '\0';
    if (!stream->is_key) {
        if (is_stored(stream)) {
            store(stream, cJSON_CreateString(stream->text));
        }
        value_done(stream);
        return;
    }
    const cJSON *object = stream->path[stream->depth - 1];
    stream->keep = !object || cut ? HA_SKIP
                   : stream->config.filter
                       ? stream->config.filter(stream->config.context, stream, stream->text)
                       : HA_KEEP;
    memcpy(stream->key, stream->text, stream->length + 1);
    stream->state = STATE_COLON;
}

static void add_byte(ha_stream_t *stream, unsigned byte)
{
    /* The full buffer marks a text that is too long. */
    if (stream->length < HA_STREAM_TEXT) {
        stream->text[stream->length++] = (char)byte;
    }
}

static void add_code_point(ha_stream_t *stream, unsigned code)
{
    if (code < 0x80) {
        add_byte(stream, code);
    } else if (code < 0x800) {
        add_byte(stream, 0xC0 | code >> 6);
        add_byte(stream, 0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        add_byte(stream, 0xE0 | code >> 12);
        add_byte(stream, 0x80 | (code >> 6 & 0x3F));
        add_byte(stream, 0x80 | (code & 0x3F));
    } else {
        add_byte(stream, 0xF0 | code >> 18);
        add_byte(stream, 0x80 | (code >> 12 & 0x3F));
        add_byte(stream, 0x80 | (code >> 6 & 0x3F));
        add_byte(stream, 0x80 | (code & 0x3F));
    }
}

static void on_code_unit(ha_stream_t *stream, unsigned code)
{
    if (code >= 0xD800 && code < 0xDC00) {
        stream->high_surrogate = code;
    } else if (code >= 0xDC00 && code < 0xE000) {
        if (stream->high_surrogate) {
            add_code_point(stream, 0x10000 + ((stream->high_surrogate - 0xD800) << 10) +
                                       (code - 0xDC00));
        }
        stream->high_surrogate = 0;
    } else if (code) {
        add_code_point(stream, code);
    }
}

/* escape: 1 after a backslash, 2 to 5 for the digits of \uXXXX. */
static void on_escape(ha_stream_t *stream, char c)
{
    static const char from[] = "\"\\/bfnrt", to[] = "\"\\/\b\f\n\r\t";
    if (stream->escape == 1) {
        if (c == 'u') {
            stream->escape = 2;
            stream->code = 0;
            return;
        }
        const char *found = c ? strchr(from, c) : NULL;
        if (!found) {
            stream->failed = true;
            return;
        }
        add_byte(stream, (unsigned char)to[found - from]);
        stream->escape = 0;
        return;
    }
    unsigned digit = c >= '0' && c <= '9'   ? (unsigned)(c - '0')
                     : c >= 'a' && c <= 'f' ? (unsigned)(c - 'a' + 10)
                     : c >= 'A' && c <= 'F' ? (unsigned)(c - 'A' + 10)
                                            : 16;
    if (digit == 16) {
        stream->failed = true;
        return;
    }
    stream->code = stream->code << 4 | digit;
    if (++stream->escape == 6) {
        stream->escape = 0;
        on_code_unit(stream, stream->code);
    }
}

static void start_text(ha_stream_t *stream, bool is_key)
{
    stream->is_key = is_key;
    stream->length = 0;
    stream->escape = stream->high_surrogate = 0;
    stream->state = STATE_TEXT;
}

static void literal_done(ha_stream_t *stream)
{
    if (stream->length >= HA_STREAM_TEXT) {
        stream->failed = true;
        return;
    }
    stream->text[stream->length] = '\0';
    cJSON_bool stored = is_stored(stream);
    if (strcmp(stream->text, "null") == 0) {
        if (stored) {
            store(stream, cJSON_CreateNull());
        }
    } else if (strcmp(stream->text, "true") == 0 || strcmp(stream->text, "false") == 0) {
        if (stored) {
            store(stream, cJSON_CreateBool(stream->text[0] == 't'));
        }
    } else {
        char *end;
        double number = strtod(stream->text, &end);
        if (end == stream->text || *end) {
            stream->failed = true;
            return;
        }
        if (stored) {
            store(stream, cJSON_CreateNumber(number));
        }
    }
    value_done(stream);
}

static void on_value(ha_stream_t *stream, char c)
{
    if (c == '{' || c == '[') {
        open_container(stream, c == '[');
    } else if (c == '"') {
        start_text(stream, false);
    } else if (c == ']' && stream->state == STATE_FIRST_VALUE) {
        close_container(stream, true);
    } else if (c == '-' || (c >= '0' && c <= '9') || c == 't' || c == 'f' || c == 'n') {
        stream->length = 0;
        add_byte(stream, (unsigned char)c);
        stream->state = STATE_LITERAL;
    } else {
        stream->failed = true;
    }
}

static void on_character(ha_stream_t *stream, char c)
{
    if (stream->state == STATE_TEXT) {
        if (stream->escape) {
            on_escape(stream, c);
        } else if (c == '\\') {
            stream->escape = 1;
        } else if (c == '"') {
            text_done(stream);
        } else {
            add_byte(stream, (unsigned char)c);
        }
        return;
    }
    if (stream->state == STATE_LITERAL) {
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || c == '.' || c == '-' ||
            c == '+' || c == 'E') {
            add_byte(stream, (unsigned char)c);
            return;
        }
        literal_done(stream); /* c is the character after it. */
        if (stream->failed) {
            return;
        }
    }
    if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
        return;
    }
    switch (stream->state) {
    case STATE_VALUE:
    case STATE_FIRST_VALUE:
        on_value(stream, c);
        break;
    case STATE_FIRST_KEY:
    case STATE_KEY:
        if (c == '"') {
            start_text(stream, true);
        } else if (c == '}' && stream->state == STATE_FIRST_KEY) {
            close_container(stream, false);
        } else {
            stream->failed = true;
        }
        break;
    case STATE_COLON:
        stream->failed = c != ':';
        stream->state = STATE_VALUE;
        break;
    case STATE_NEXT:
        if (c == ',') {
            stream->state = stream->is_array[stream->depth - 1] ? STATE_VALUE : STATE_KEY;
        } else if (c == '}' || c == ']') {
            close_container(stream, c == ']');
        } else {
            stream->failed = true;
        }
        break;
    default: /* Something after the end. */
        stream->failed = true;
        break;
    }
}

void ha_stream_feed(ha_stream_t *stream, const char *text, size_t length)
{
    for (size_t i = 0; i < length && !stream->failed; i++) {
        on_character(stream, text[i]);
    }
    if (stream->failed && stream->root) {
        cJSON_Delete(stream->root); /* Free the memory before the rest arrives. */
        stream->root = NULL;
    }
}

cJSON *ha_stream_end(ha_stream_t *stream)
{
    cJSON *root = stream->root;
    stream->root = NULL;
    if (stream->failed || stream->state != STATE_DONE) {
        cJSON_Delete(root);
        return NULL;
    }
    return root;
}
