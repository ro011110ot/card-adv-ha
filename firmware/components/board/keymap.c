#include "keymap.h"

#define EVENT_PRESSED 0x80
#define ROWS 4
#define COLUMNS 14
#define KEY_SHIFT 1
#define KEY_FN 2

/* Ctrl, Opt and Alt have no function (0). */
static const char s_plain[ROWS][COLUMNS] = {
    {'`', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b'},
    {'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\\'},
    {KEY_FN, KEY_SHIFT, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '\r'},
    {0, 0, 0, 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', ' '},
};
static const char s_shifted[ROWS][COLUMNS] = {
    {'~', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b'},
    {'\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '|'},
    {KEY_FN, KEY_SHIFT, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '\r'},
    {0, 0, 0, 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', ' '},
};

bool keymap_translate(keymap_t *keymap, uint8_t event, board_key_t *key)
{
    uint8_t code = event & ~EVENT_PRESSED;
    bool pressed = event & EVENT_PRESSED;
    /* The controller counts ten codes per line and uses eight of them. Each of its seven
     * lines covers two neighbouring columns with four keys each. */
    unsigned line = code / 10, position = code % 10;
    if (line > 6 || position < 1 || position > 8) {
        return false;
    }
    unsigned row = (position - 1) % ROWS;
    unsigned column = 2 * line + (position - 1) / ROWS;
    char character = (keymap->shift ? s_shifted : s_plain)[row][column];
    if (character == KEY_SHIFT) {
        keymap->shift = pressed;
        return false;
    }
    if (character == KEY_FN) {
        keymap->fn = pressed;
        return false;
    }
    *key = (board_key_t){
        .code = code, .character = character, .pressed = pressed, .fn = keymap->fn};
    return character != 0;
}
