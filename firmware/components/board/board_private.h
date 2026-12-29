#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

/* The display has a bus of its own, so the SD card never has to wait for it. */
#define PIN_LCD_MOSI GPIO_NUM_35
#define PIN_LCD_SCK GPIO_NUM_36
#define PIN_LCD_CS GPIO_NUM_37
#define PIN_LCD_DC GPIO_NUM_34
#define PIN_LCD_RESET GPIO_NUM_33
#define PIN_LCD_BACKLIGHT GPIO_NUM_38
#define PIN_SD_SCK GPIO_NUM_40
#define PIN_SD_MISO GPIO_NUM_39
#define PIN_SD_MOSI GPIO_NUM_14
#define PIN_SD_CS GPIO_NUM_12
/* Chip select of a radio on the extension header, which shares the bus of the SD card. */
#define PIN_CAP_CS GPIO_NUM_5
#define PIN_I2C_SDA GPIO_NUM_8
#define PIN_I2C_SCL GPIO_NUM_9
#define PIN_BUTTON GPIO_NUM_0
#define PIN_BATTERY GPIO_NUM_10

#define LCD_SPI_HOST SPI2_HOST
#define SD_SPI_HOST SPI3_HOST
#define DRAW_BUFFER_LINES 16

void board_display_init(void);
void board_inputs_init(void);
void board_battery_init(void);
