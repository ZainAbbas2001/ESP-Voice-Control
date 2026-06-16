#include "esp_log.h"
#include "gpio_ctrl.h"
#include "i2s_mic.h"
#include "sr_engine.h"
#include "audio_tasks.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Voice Control starting");

    static sr_engine_t engine;
    i2s_chan_handle_t  rx_chan;

    gpio_ctrl_init();
    i2s_mic_init(&rx_chan);
    sr_engine_init(&engine);
    audio_tasks_start(rx_chan, &engine);

    ESP_LOGI(TAG, "Say \"Hi Lexin\" to activate, then speak a command");
}
