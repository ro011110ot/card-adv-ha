/* Hardware access for the M5Stack Cardputer Adv.
 *
 * This header has no ESP-IDF types, so UI code that uses it also builds on the PC. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "keymap.h"

#define BOARD_WIDTH 240
#define BOARD_HEIGHT 135
#define BOARD_BACKLIGHT_MAX 16
#define BOARD_SD_PATH "/sdcard"

typedef struct {
    bool mounted;
    uint32_t size_mb;
    uint32_t clock_khz;
    char error[40]; /* Empty when mounted. */
} board_sd_t;

/* SPI buses, display with LVGL, battery, then the keyboard.
 * Aborts only if the display cannot start; everything else is reported. */
void board_init(void);

/* LVGL calls outside the LVGL task must be between these two. */
void board_ui_lock(void);
void board_ui_unlock(void);

/* 0 (off) to BOARD_BACKLIGHT_MAX. */
void board_backlight_set(uint8_t level);

/* The next key that was pressed or released. Returns false if there is none. */
bool board_key_read(board_key_t *key);
/* The button G0. */
bool board_button_pressed(void);

/* Battery voltage in mV, or -1 on error. */
int board_battery_mv(void);

/* Mounts a card that was inserted and drops a card that was removed.
 * Blocks; do not call it from the LVGL task. Never formats a card. */
void board_sd_poll(board_sd_t *status);
