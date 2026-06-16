#include "driver/gpio.h"
#include "esp_log.h"
#include "gpio_ctrl.h"

static const char *TAG = "gpio_ctrl";

void gpio_ctrl_init(void)
{
    const uint64_t mask = (1ULL << PIN_LED)       |
                          (1ULL << PIN_LISTEN_LED) |
                          (1ULL << PIN_RELAY_1)    |
                          (1ULL << PIN_RELAY_2);

    gpio_config_t cfg = {
        .pin_bit_mask = mask,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));

    gpio_set_level(PIN_LED,        0);
    gpio_set_level(PIN_LISTEN_LED, 0);
    gpio_set_level(PIN_RELAY_1,    0);
    gpio_set_level(PIN_RELAY_2,    0);

    ESP_LOGI(TAG, "GPIO ready");
}

void gpio_ctrl_execute(int cmd_id)
{
    switch (cmd_id) {
    case CMD_LIGHT_ON:
        ESP_LOGI(TAG, "Light ON");
        gpio_set_level(PIN_LED, 1);
        break;
    case CMD_LIGHT_OFF:
        ESP_LOGI(TAG, "Light OFF");
        gpio_set_level(PIN_LED, 0);
        break;
    case CMD_RELAY_ON:
        ESP_LOGI(TAG, "Relay ON");
        gpio_set_level(PIN_RELAY_1, 1);
        break;
    case CMD_RELAY_OFF:
        ESP_LOGI(TAG, "Relay OFF");
        gpio_set_level(PIN_RELAY_1, 0);
        break;
    case CMD_ALL_ON:
        ESP_LOGI(TAG, "All ON");
        gpio_set_level(PIN_LED,     1);
        gpio_set_level(PIN_RELAY_1, 1);
        gpio_set_level(PIN_RELAY_2, 1);
        break;
    case CMD_ALL_OFF:
        ESP_LOGI(TAG, "All OFF");
        gpio_set_level(PIN_LED,     0);
        gpio_set_level(PIN_RELAY_1, 0);
        gpio_set_level(PIN_RELAY_2, 0);
        break;
    default:
        ESP_LOGW(TAG, "Unknown command id: %d", cmd_id);
        break;
    }
}
