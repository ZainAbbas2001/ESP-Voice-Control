#include "esp_log.h"
#include "i2s_mic.h"

static const char *TAG = "i2s_mic";

void i2s_mic_init(i2s_chan_handle_t *out_rx_chan)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, NULL, out_rx_chan));

    i2s_std_config_t std_cfg = {
        /* ESP-SR models require exactly 16 kHz */
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),

        /* INMP441 outputs 24-bit audio left-aligned in a 32-bit MSB frame.
         * Capture as 32-bit so the full word reaches the application; the
         * audio_tasks feed path shifts it down to 16-bit before the AFE. */
        .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,
                                                     I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_SCK,
            .ws   = I2S_WS,
            .dout = I2S_GPIO_UNUSED,
            .din  = I2S_SD,
        },
    };

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(*out_rx_chan, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(*out_rx_chan));

    ESP_LOGI(TAG, "I2S ready — 16 kHz, 32-bit MSB, mono");
}
