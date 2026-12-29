# Hardware

Sources, read 2026-12-29 and 2026-12-30: `m5stack/M5GFX`
(`extras/board_spec/boards/m5cardputer_adv.json`), `m5stack/M5Unified` (`Power_Class.inl`)
and `bmorcelli/Launcher` (`boards/m5stack-cardputer`). Nothing here is device tested yet.

ESP32-S3FN8, 240 MHz, 8 MB flash, no PSRAM. No touch.

| Function | GPIO |
| --- | --- |
| Display ST7789V2 240x135 | MOSI 35, SCK 36, CS 37, DC 34, RST 33 |
| Backlight | 38, PWM |
| SD card | SCK 40, MISO 39, MOSI 14, CS 12 |
| I2C | SDA 8, SCL 9 |
| Keyboard TCA8418 | I2C 0x34, INT 11 (not used, events are polled) |
| Audio ES8311, motion BMI270 (unused) | I2C 0x18, 0x69 |
| Button G0 | 0 |
| Battery ADC | 10 |
| LED (unused) | 21 |
| Extension header | 3, 4, 5, 6, 13, 15, plus I2C and the SD bus |

Display and SD card use different SPI hosts. A radio on the extension header shares the
bus of the SD card; its CS is GPIO 5, so that pin is HIGH.

## Display and backlight

- The panel shows 135x240 of a larger memory: offset 52, 40 in portrait. In landscape
  (`swap_xy` and `mirror_x`) the gap is x 40, y 53. Colours are inverted.
- PWM with 256 Hz and 8 bits. Below a duty of 16 the light stays off (values of M5GFX).

## Battery

GPIO 10 through a 1:1 divider, calibrated ADC. No charge status signal is known. More than
4.25 V is taken as USB power, as on the T-Deck; check this on the device.

## Keyboard

- Registers: matrix 0x1D = 0x7F, 0x1E = 0xFF, number of events 0x03 (low 4 bits), events 0x04
  (bit 7: pressed, 0: empty), status 0x02 (bit 3: events lost, write 1 to clear).
- An event is `10 * line + position`, position 1 to 8. A line covers two columns with four
  keys each. The layout is in `board/keymap.c` and tested by `sim/tests/test_keymap.c`.
- Shift and Fn are remembered from press to release. Ctrl, Opt and Alt do nothing.
- GPIO 0 is also the boot strap pin: held during reset, it enters download mode.
