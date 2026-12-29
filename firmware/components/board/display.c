#include <stdlib.h>

#include "board.h"
#include "board_private.h"
#include "driver/ledc.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

#define LCD_CLOCK_HZ (40 * 1000 * 1000)
/* The visible part of the memory of the display controller, turned to landscape. */
#define LCD_GAP_X 40
#define LCD_GAP_Y 53
/* Values of the manufacturer. The backlight stays dark below the smallest duty. */
#define LIGHT_HZ 256
#define LIGHT_BITS LEDC_TIMER_8_BIT
#define LIGHT_MIN_DUTY 16
#define UI_STACK_BYTES 12288

static const char *TAG = "display";

/* Memory of LVGL (CONFIG_LV_USE_CUSTOM_MALLOC). It shares the heap with everything else,
 * because a separate pool would have to be large enough for the largest page. LVGL cannot
 * go on without memory, so a restart is better than a frozen screen. */
static void *check(void *memory, size_t size)
{
    if (!memory && size > 0) {
        ESP_LOGE(TAG, "no memory for %u bytes", (unsigned)size);
        abort();
    }
    return memory;
}

void lv_mem_init(void)
{
}

void lv_mem_deinit(void)
{
}

lv_mem_pool_t lv_mem_add_pool(void *memory, size_t bytes)
{
    return NULL;
}

void lv_mem_remove_pool(lv_mem_pool_t pool)
{
}

void *lv_malloc_core(size_t size)
{
    return check(malloc(size), size);
}

void *lv_realloc_core(void *memory, size_t size)
{
    return check(realloc(memory, size), size);
}

void lv_free_core(void *memory)
{
    free(memory);
}

void lv_mem_monitor_core(lv_mem_monitor_t *monitor)
{
}

lv_result_t lv_mem_test_core(void)
{
    return LV_RESULT_OK;
}

void board_backlight_set(uint8_t level)
{
    if (level > BOARD_BACKLIGHT_MAX) {
        level = BOARD_BACKLIGHT_MAX;
    }
    uint32_t range = (1u << LIGHT_BITS) - LIGHT_MIN_DUTY;
    uint32_t duty = level ? LIGHT_MIN_DUTY + level * range / BOARD_BACKLIGHT_MAX : 0;
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

static void init_backlight(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LIGHT_BITS,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = LIGHT_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = PIN_LCD_BACKLIGHT,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void board_display_init(void)
{
    init_backlight();
    esp_lcd_panel_io_handle_t io;
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = PIN_LCD_CS,
        .dc_gpio_num = PIN_LCD_DC,
        .pclk_hz = LCD_CLOCK_HZ,
        .trans_queue_depth = 4,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(LCD_SPI_HOST, &io_config, &io));

    esp_lcd_panel_handle_t panel;
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_LCD_RESET,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, LCD_GAP_X, LCD_GAP_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

    lvgl_port_cfg_t port = ESP_LVGL_PORT_INIT_CONFIG();
    port.task_affinity = 1;
    port.task_stack = UI_STACK_BYTES;
    ESP_ERROR_CHECK(lvgl_port_init(&port));
    const lvgl_port_display_cfg_t display = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = BOARD_WIDTH * DRAW_BUFFER_LINES,
        .double_buffer = true,
        .hres = BOARD_WIDTH,
        .vres = BOARD_HEIGHT,
        .rotation = {.swap_xy = true, .mirror_x = true},
        .flags = {.buff_dma = true, .swap_bytes = true},
    };
    ESP_ERROR_CHECK(lvgl_port_add_disp(&display) ? ESP_OK : ESP_FAIL);
}

void board_ui_lock(void)
{
    lvgl_port_lock(0);
}

void board_ui_unlock(void)
{
    lvgl_port_unlock();
}
