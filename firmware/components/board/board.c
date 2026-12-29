#include "board.h"

#include "board_private.h"
#include "esp_err.h"

static void output(gpio_num_t pin, int level)
{
    ESP_ERROR_CHECK(gpio_set_level(pin, level));
    ESP_ERROR_CHECK(gpio_set_direction(pin, GPIO_MODE_OUTPUT));
}

void board_init(void)
{
    /* Nobody may listen on a bus before its driver runs. */
    output(PIN_LCD_CS, 1);
    output(PIN_SD_CS, 1);
    output(PIN_CAP_CS, 1);

    const spi_bus_config_t lcd_bus = {
        .mosi_io_num = PIN_LCD_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_LCD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = BOARD_WIDTH * DRAW_BUFFER_LINES * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &lcd_bus, SPI_DMA_CH_AUTO));
    const spi_bus_config_t sd_bus = {
        .mosi_io_num = PIN_SD_MOSI,
        .miso_io_num = PIN_SD_MISO,
        .sclk_io_num = PIN_SD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SD_SPI_HOST, &sd_bus, SPI_DMA_CH_AUTO));

    board_display_init();
    board_battery_init();
    board_inputs_init();
}
