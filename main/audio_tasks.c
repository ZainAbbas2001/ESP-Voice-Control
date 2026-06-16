#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "gpio_ctrl.h"
#include "sr_engine.h"
#include "audio_tasks.h"

static const char *TAG = "audio_tasks";

/* Shared context passed to both tasks at startup */
typedef struct {
    i2s_chan_handle_t  rx_chan;
    sr_engine_t       *engine;
} task_ctx_t;

static task_ctx_t s_ctx;

/* ─────────────────────────────────────────────────────────────────────────
 * Feed task — reads raw I2S frames, converts to 16-bit, pushes into AFE.
 * Pinned to core 1 so DMA interrupts stay off the main/system core.
 * ──────────────────────────────────────────────────────────────────────── */
static void audio_feed_task(void *arg)
{
    const sr_engine_t *eng       = s_ctx.engine;
    int                chunksize = eng->afe_handle->get_feed_chunksize(eng->afe_data);
    int32_t           *raw_buf   = malloc(chunksize * sizeof(int32_t));
    int16_t           *feed_buf  = malloc(chunksize * sizeof(int16_t));
    size_t             bytes_read;

    ESP_LOGI(TAG, "Feed task started — chunk %d samples", chunksize);

    while (1) {
        i2s_channel_read(s_ctx.rx_chan, raw_buf,
                         chunksize * sizeof(int32_t), &bytes_read, portMAX_DELAY);

        /* INMP441 places 24-bit audio in the top bits of the 32-bit word.
         * Shift right 14 (not 16) to retain amplitude headroom for the AFE. */
        for (int i = 0; i < chunksize; i++) {
            feed_buf[i] = (int16_t)(raw_buf[i] >> 14);
        }

        eng->afe_handle->feed(eng->afe_data, feed_buf);
    }

    free(raw_buf);
    free(feed_buf);
    vTaskDelete(NULL);
}

/* ─────────────────────────────────────────────────────────────────────────
 * Detect task — fetches AFE-processed audio, runs wake-word then command
 * recognition.  PIN_LISTEN_LED stays on during the command window.
 * Pinned to core 0.
 * ──────────────────────────────────────────────────────────────────────── */
static void audio_detect_task(void *arg)
{
    const sr_engine_t *eng        = s_ctx.engine;
    int                fetch_size = eng->afe_handle->get_fetch_chunksize(eng->afe_data);
    int16_t           *detect_buf = malloc(fetch_size * sizeof(int16_t));
    bool               listening  = false;
    TickType_t         deadline   = 0;

    ESP_LOGI(TAG, "Detect task started — waiting for wake word");

    while (1) {
        afe_fetch_result_t *res = eng->afe_handle->fetch(eng->afe_data);
        if (!res || res->ret_value == ESP_FAIL) {
            continue;
        }

        /* ── Wake word ──────────────────────────────────────────────────── */
        if (res->wakeup_state == WAKENET_DETECTED) {
            ESP_LOGI(TAG, "Wake word! Listening for command...");
            listening = true;
            deadline  = xTaskGetTickCount() + pdMS_TO_TICKS(CMD_TIMEOUT_MS);
            eng->multinet->clean(eng->mn_model_data);
            gpio_set_level(PIN_LISTEN_LED, 1);
        }

        if (!listening) {
            continue;
        }

        /* ── Command window timeout ────────────────────────────────────── */
        if (xTaskGetTickCount() > deadline) {
            ESP_LOGI(TAG, "Command timeout — back to idle");
            listening = false;
            gpio_set_level(PIN_LISTEN_LED, 0);
            continue;
        }

        /* ── Run MultiNet ──────────────────────────────────────────────── */
        memcpy(detect_buf, res->data, fetch_size * sizeof(int16_t));
        esp_mn_state_t state = eng->multinet->detect(eng->mn_model_data, detect_buf);

        if (state == ESP_MN_STATE_DETECTED) {
            esp_mn_results_t *result = eng->multinet->get_results(eng->mn_model_data);
            for (int i = 0; i < result->num; i++) {
                if (result->prob[i] > 0.5f) {
                    gpio_ctrl_execute(result->command_id[i]);
                    break;
                }
            }
            listening = false;
            gpio_set_level(PIN_LISTEN_LED, 0);

        } else if (state == ESP_MN_STATE_TIMEOUT) {
            ESP_LOGI(TAG, "No command recognised — resuming wake word detection");
            listening = false;
            gpio_set_level(PIN_LISTEN_LED, 0);
        }
    }

    free(detect_buf);
    vTaskDelete(NULL);
}

/* ─────────────────────────────────────────────────────────────────────────
 * Public entry point — stores shared context, then pins tasks to cores.
 * ──────────────────────────────────────────────────────────────────────── */
void audio_tasks_start(i2s_chan_handle_t rx_chan, sr_engine_t *engine)
{
    s_ctx.rx_chan = rx_chan;
    s_ctx.engine = engine;

    xTaskCreatePinnedToCore(audio_feed_task,   "audio_feed",   4096, NULL, 6, NULL, 1);
    xTaskCreatePinnedToCore(audio_detect_task, "audio_detect", 8192, NULL, 5, NULL, 0);
}
