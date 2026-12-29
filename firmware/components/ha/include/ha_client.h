/* Home Assistant WebSocket client. Portable: the transport is provided by the caller.
 *
 * Threads: everything the client owns is protected by the UI lock (config.lock). The
 * network side calls the "transport events" WITHOUT the lock and from one task; messages
 * are parsed before the lock is taken. The user interface calls all other functions WITH the lock,
 * which is always the case inside LVGL callbacks. */
#pragma once

#include <stdint.h>

#include "ha_dashboard.h"
#include "ha_maintenance.h"
#include "ha_stream.h"
#include "ha_translations.h"

/* Memory for the parts of one message that are kept. Everything else is left out while
 * the message arrives, so messages may be much larger. */
#define HA_MAX_TREE_BYTES (56 * 1024)

typedef enum {
    HA_OFFLINE, /* Waiting for the next attempt. */
    HA_CONNECTING,
    HA_AUTHENTICATING,
    HA_ONLINE,
    HA_BAD_TOKEN, /* Final. Retrying could get the device banned. */
} ha_state_t;

typedef enum {
    HA_CHANGED_STATE = 1 << 0,
    HA_CHANGED_DASHBOARD_LIST = 1 << 1,
    HA_CHANGED_VIEW = 1 << 2, /* Items of the visible view were replaced. */
    HA_CHANGED_ENTITIES = 1 << 3,
    HA_CHANGED_MESSAGE = 1 << 4, /* ha_client_t.message is new. */
    HA_CHANGED_HISTORY = 1 << 5,
    HA_CHANGED_LANGUAGE = 1 << 6,     /* ha_client_t.language is known. */
    HA_CHANGED_TRANSLATIONS = 1 << 7,
    HA_CHANGED_MAINTENANCE = 1 << 8,
} ha_change_t;

typedef struct {
    /* Must not block and must not call the client back directly. */
    void (*open)(void *context);
    void (*send)(void *context, const char *text, size_t length);
    void (*close)(void *context);
    /* Protect the client and the user interface. */
    void (*lock)(void *context);
    void (*unlock)(void *context);
    /* Called with the lock held. what is a combination of ha_change_t. */
    void (*changed)(void *context, unsigned what);
    void *context;
} ha_client_config_t;

typedef struct {
    char *url_path; /* NULL: the default dashboard. */
    char *title;
} ha_dashboard_info_t;

#define HA_MAX_PENDING 16
#define HA_HISTORY_LINES 4
#define HA_HISTORY_POINTS 60
#define HA_MAX_HISTORIES 6

/* Average values of some sensors, oldest first. NAN where nothing is known. */
typedef struct {
    bool loading;
    bool done; /* Answered. False after the connection was lost while loading. */
    size_t lines, points;
    int64_t start_s;  /* Unix time of the first point. */
    int64_t length_s; /* Time from the first point until now. */
    char *ids[HA_HISTORY_LINES];
    float values[HA_HISTORY_LINES][HA_HISTORY_POINTS];
    uint16_t counts[HA_HISTORY_LINES][HA_HISTORY_POINTS]; /* Internal. */
} ha_history_t;

typedef struct {
    uint32_t id;
    int kind;
    size_t slot; /* Only for a history. */
} ha_pending_t;

struct ha_client {
    ha_client_config_t config;
    char *token;

    /* For the user interface, read only. */
    ha_state_t state;
    char version[24];
    bool stale;   /* Shown values are from before a connection loss. */
    bool loading; /* Waiting for a dashboard. */
    bool area_view; /* The dashboard was replaced by the area view. */
    char message[96];
    ha_dashboard_info_t *dashboards;
    size_t dashboard_count, dashboard_capacity;
    char *url_path;
    ha_dashboard_t dashboard;
    size_t view_index;
    ha_entities_t entities;
    char language[12]; /* Of the user, for example "de" or "pt-BR". Empty: unknown. */
    ha_translations_t translations;
    ha_history_t *histories[HA_MAX_HISTORIES]; /* NULL: not loaded. */
    ha_maintenance_t *maintenance;

    /* Internal. */
    bool enabled;
    uint32_t now_ms;
    uint32_t next_id;
    uint32_t subscription;
    bool snapshot_pending;
    uint32_t deadline_ms; /* Next attempt, or limit for the handshake. */
    uint32_t backoff_ms;
    uint32_t received_ms;
    uint32_t pinged_ms;
    uint32_t reload_ms; /* 0: no reload planned. */
    ha_pending_t pending[HA_MAX_PENDING];
    ha_stream_t stream; /* Only used by the network side. */
    char text_language[16]; /* Internal, like the masks of the domains with texts. */
    uint32_t texts_wanted, texts_loaded;
    size_t largest_tree; /* For the memory log. */
    int stream_kind, stream_step;
    size_t stream_slot;
    cJSON *areas, *registry, *devices;
};

void ha_client_init(ha_client_t *client, const ha_client_config_t *config,
                    const char *token);
void ha_client_free(ha_client_t *client);

/* Transport events, call without the lock. */
void ha_client_opened(ha_client_t *client);
void ha_client_closed(ha_client_t *client);
/* A text message in pieces of any size. */
void ha_client_message_begin(ha_client_t *client);
void ha_client_message_data(ha_client_t *client, const char *text, size_t length);
void ha_client_message_end(ha_client_t *client);
/* Call at least once per second with a millisecond clock that may wrap. */
void ha_client_tick(ha_client_t *client, uint32_t now_ms);

/* Control, call with the lock. */
/* While disabled the client stays offline, for example without Wi-Fi. Enabling starts
 * with an attempt at once, also after a rejected token. */
void ha_client_set_enabled(ha_client_t *client, bool enabled);
void ha_client_set_token(ha_client_t *client, const char *token);

/* User interface, call with the lock. */
void ha_client_select_dashboard(ha_client_t *client, const char *url_path);
void ha_client_select_view(ha_client_t *client, size_t index);
const ha_view_t *ha_client_view(const ha_client_t *client);
/* Runs a tap or hold action. Returns false if it does nothing on the network and has to
 * be handled by the user interface or is not possible. */
bool ha_client_perform(ha_client_t *client, const ha_action_t *action);
bool ha_client_toggle(ha_client_t *client, const char *entity_id);
/* data and target may be NULL and stay property of the caller. */
bool ha_client_call(ha_client_t *client, const char *service, const cJSON *data,
                    const cJSON *target);
/* Same with a single entity as target. Takes ownership of data, which may be NULL. */
bool ha_client_call_entity(ha_client_t *client, const char *service, const char *entity_id,
                           cJSON *data);
/* Replaces client->histories[slot]. More than HA_HISTORY_LINES sensors are ignored. */
void ha_client_load_history(ha_client_t *client, size_t slot, char *const *entity_ids,
                            size_t count, unsigned hours, int64_t now_s);
void ha_client_drop_history(ha_client_t *client, size_t slot);
/* Loads the texts for states. */
void ha_client_load_translations(ha_client_t *client, const char *language);
bool ha_can_toggle(const char *entity_id);
