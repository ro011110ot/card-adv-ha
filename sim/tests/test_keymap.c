/* Events of the keyboard controller. The codes come from the wiring of the device:
 * 10 * line + 1 for the first of the eight keys of a line. */
#include <stdio.h>
#include <stdlib.h>

#include "keymap.h"

#define CHECK(condition)                                                 \
    do {                                                                 \
        if (!(condition)) {                                              \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            exit(1);                                                     \
        }                                                                \
    } while (0)

#define PRESS 0x80
#define SHIFT 7
#define FN 3

static keymap_t s_keymap;

static char press(uint8_t code)
{
    board_key_t key;
    if (!keymap_translate(&s_keymap, code | PRESS, &key)) {
        return 0;
    }
    CHECK(key.pressed && key.code == code);
    return key.character;
}

int main(void)
{
    board_key_t key;
    CHECK(press(1) == '`');
    CHECK(press(2) == '\t');
    CHECK(press(5) == '1');
    CHECK(press(6) == 'q');
    CHECK(press(65) == '\b');
    CHECK(press(67) == '\r');
    CHECK(press(68) == ' ');
    /* The arrows are printed on these keys. */
    CHECK(press(57) == ';' && press(58) == '.' && press(54) == ',' && press(64) == '/');

    CHECK(!keymap_translate(&s_keymap, SHIFT | PRESS, &key));
    CHECK(press(6) == 'Q' && press(5) == '!');
    CHECK(!keymap_translate(&s_keymap, SHIFT, &key));
    CHECK(press(6) == 'q');

    CHECK(!keymap_translate(&s_keymap, FN | PRESS, &key));
    CHECK(keymap_translate(&s_keymap, 57 | PRESS, &key) && key.fn);
    CHECK(!keymap_translate(&s_keymap, FN, &key));
    CHECK(keymap_translate(&s_keymap, 57, &key) && !key.fn && !key.pressed);

    /* All 56 keys have different codes, four of them no function. */
    int characters = 0, modifiers = 0;
    for (int code = 0; code < 128; code++) {
        keymap_t keymap = {0};
        if (keymap_translate(&keymap, (uint8_t)(code | PRESS), &key)) {
            characters++;
        } else if (keymap.shift || keymap.fn) {
            modifiers++;
        }
    }
    CHECK(characters == 51 && modifiers == 2);
    puts("all tests passed");
    return 0;
}
