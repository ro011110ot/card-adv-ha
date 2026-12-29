/* Layout of the keyboard. Portable, tested on the PC. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t code;   /* The same for press and release of one key. */
    char character; /* ASCII with Shift applied. Backspace \b, Enter \r, Tab \t. */
    bool pressed;
    bool fn; /* Fn is held. */
} board_key_t;

typedef struct {
    bool shift, fn;
} keymap_t;

/* Takes an event of the keyboard controller TCA8418. Returns false for keys without a
 * character; keymap remembers whether Shift and Fn are held. */
bool keymap_translate(keymap_t *keymap, uint8_t event, board_key_t *key);
