#include "input.h"

#include <string.h>

#include "board.h"
#include "lvgl.h"
#include "ui.h"

#define POLL_MS 15
#define HOLD_MS 600
#define REPEAT_DELAY_MS 500
#define REPEAT_MS 90

static int s_brightness = BOARD_BACKLIGHT_MAX;
static int s_timeout_s;
static bool s_asleep;
static board_key_t s_held; /* Enter, or a key that repeats. code 0: none. */
static uint32_t s_held_at, s_repeated_at;

/* Call for every key. Returns true if the key only woke the display. */
static bool activity(void)
{
    lv_display_trigger_activity(NULL);
    if (!s_asleep) {
        return false;
    }
    s_asleep = false;
    board_backlight_set((uint8_t)s_brightness);
    return true;
}

/* With Fn the arrows also work while a text is typed, and Esc leaves the page. */
static void send(const board_key_t *key)
{
    static const struct {
        char character;
        ui_key_t key;
    } keys[] = {{';', UI_KEY_UP},    {'.', UI_KEY_DOWN}, {',', UI_KEY_LEFT},
                {'/', UI_KEY_RIGHT}, {'`', UI_KEY_BACK}};
    for (size_t i = 0; key->fn && i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (keys[i].character == key->character) {
            ui_key(keys[i].key);
            return;
        }
    }
    ui_character(key->character);
}

static void on_key(const board_key_t *key)
{
    if (!key->pressed) {
        if (key->code == s_held.code) {
            if (s_held.character == '\r') {
                send(&s_held); /* A short press. */
            }
            s_held.code = 0;
        }
        return;
    }
    s_held.code = 0;
    if (activity()) {
        return;
    }
    if (key->character != '\r') {
        send(key);
    }
    if (strchr("\r\b;.,/", key->character)) {
        s_held = *key;
        s_held_at = s_repeated_at = lv_tick_get();
    }
}

static void poll_held(void)
{
    if (!s_held.code) {
        return;
    }
    if (s_held.character == '\r') {
        if (lv_tick_elaps(s_held_at) >= HOLD_MS) {
            s_held.code = 0;
            ui_key(UI_KEY_HOLD);
        }
    } else if (lv_tick_elaps(s_held_at) >= REPEAT_DELAY_MS &&
               lv_tick_elaps(s_repeated_at) >= REPEAT_MS) {
        s_repeated_at = lv_tick_get();
        send(&s_held);
    }
}

static void poll_button(void)
{
    static bool pressed;
    bool now = board_button_pressed();
    if (now && !pressed && !activity()) {
        ui_key(UI_KEY_MENU);
    }
    pressed = now;
}

static void poll(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    board_key_t key;
    while (board_key_read(&key)) {
        on_key(&key);
    }
    poll_held();
    poll_button();
    if (!s_asleep && s_timeout_s > 0 &&
        lv_display_get_inactive_time(NULL) > (uint32_t)s_timeout_s * 1000) {
        s_asleep = true;
        board_backlight_set(0);
    }
}

void input_init(void)
{
    lv_timer_create(poll, POLL_MS, NULL);
}

void input_set_display(int brightness, int timeout_s)
{
    s_brightness = brightness;
    s_timeout_s = timeout_s;
    if (!s_asleep) {
        board_backlight_set((uint8_t)brightness);
    }
}
