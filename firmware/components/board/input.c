#include "board.h"
#include "board_private.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"

#define I2C_TIMEOUT_MS 20
#define I2C_CLOCK_HZ 400000

/* Keyboard controller TCA8418. */
#define KEYBOARD_ADDRESS 0x34
#define REG_CONFIG 0x01
#define REG_STATUS 0x02
#define REG_EVENT_COUNT 0x03
#define REG_EVENT 0x04
#define REG_MATRIX_ROWS 0x1D
#define REG_MATRIX_COLUMNS 0x1E
#define STATUS_OVERFLOW 0x08
#define STATUS_ALL 0x1F
#define EVENT_COUNT_MASK 0x0F

static const char *TAG = "input";

static i2c_master_dev_handle_t s_keyboard;
static keymap_t s_keymap;

static bool set_register(uint8_t address, uint8_t value)
{
    const uint8_t data[] = {address, value};
    return i2c_master_transmit(s_keyboard, data, sizeof(data), I2C_TIMEOUT_MS) == ESP_OK;
}

static bool get_register(uint8_t address, uint8_t *value)
{
    return i2c_master_transmit_receive(s_keyboard, &address, 1, value, 1,
                                       I2C_TIMEOUT_MS) == ESP_OK;
}

void board_inputs_init(void)
{
    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << PIN_BUTTON,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));

    i2c_master_bus_handle_t bus;
    const i2c_master_bus_config_t config = {
        .i2c_port = -1,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = KEYBOARD_ADDRESS,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &device, &s_keyboard));

    /* 7 rows and 8 columns belong to the matrix. Events are polled, not signalled. */
    bool ok = set_register(REG_CONFIG, 0) && set_register(REG_MATRIX_ROWS, 0x7F) &&
              set_register(REG_MATRIX_COLUMNS, 0xFF);
    /* Forget what was pressed before, for example in the Launcher. */
    uint8_t event = 1;
    for (int i = 0; ok && event != 0 && i < 16; i++) {
        ok = get_register(REG_EVENT, &event);
    }
    ok = ok && set_register(REG_STATUS, STATUS_ALL);
    if (ok) {
        ESP_LOGI(TAG, "keyboard found");
    } else {
        ESP_LOGE(TAG, "keyboard not found");
    }
}

bool board_key_read(board_key_t *key)
{
    uint8_t count, status, event;
    while (get_register(REG_EVENT_COUNT, &count) && (count & EVENT_COUNT_MASK)) {
        if (get_register(REG_STATUS, &status) && (status & STATUS_OVERFLOW)) {
            /* Events were lost, maybe the release of Shift or Fn. */
            s_keymap = (keymap_t){0};
            set_register(REG_STATUS, STATUS_ALL);
        }
        if (!get_register(REG_EVENT, &event)) {
            return false;
        }
        if (keymap_translate(&s_keymap, event, key)) {
            return true;
        }
    }
    return false;
}

bool board_button_pressed(void)
{
    return gpio_get_level(PIN_BUTTON) == 0;
}
