#include <stdbool.h>         /* must precede esp-sr headers: esp_afe_config.h uses bool */
#include "esp_log.h"
#include "esp_afe_sr_models.h"
#include "esp_mn_models.h"
#include "esp_wn_models.h"
#include "model_path.h"
#include "gpio_ctrl.h"
#include "sr_engine.h"

static const char *TAG = "sr_engine";

/* Build a static linked list of voice commands for set_speech_commands().
 * Static storage keeps lifetime tied to the module — no heap fragmentation. */
static esp_mn_node_t *build_command_list(void)
{
    static const struct {
        int         id;
        const char *phrase;
    } cmds[] = {
        { CMD_LIGHT_ON,  "turn on the light"  },
        { CMD_LIGHT_OFF, "turn off the light" },
        { CMD_RELAY_ON,  "turn on relay"      },
        { CMD_RELAY_OFF, "turn off relay"     },
        { CMD_ALL_ON,    "turn everything on" },
        { CMD_ALL_OFF,   "turn everything off"},
    };
    static const int N = sizeof(cmds) / sizeof(cmds[0]);

    static esp_mn_phrase_t phrases[sizeof(cmds) / sizeof(cmds[0])];
    static esp_mn_node_t   nodes  [sizeof(cmds) / sizeof(cmds[0])];

    for (int i = 0; i < N; i++) {
        phrases[i] = (esp_mn_phrase_t){
            .string     = (char *)cmds[i].phrase,
            .phonemes   = NULL,
            .command_id = (int16_t)cmds[i].id,
            .threshold  = 0.0f,
            .wave       = NULL,
        };
        nodes[i].phrase = &phrases[i];
        nodes[i].next   = (i < N - 1) ? &nodes[i + 1] : NULL;
    }
    return &nodes[0];
}

void sr_engine_init(sr_engine_t *engine)
{
    srmodel_list_t *models = esp_srmodel_init("model");

    /* ── AFE ────────────────────────────────────────────────────────────── */
    engine->afe_handle = (esp_afe_sr_iface_t *)&ESP_AFE_SR_HANDLE;

    afe_config_t afe_cfg       = AFE_CONFIG_DEFAULT();
    afe_cfg.wakenet_model_name = esp_srmodel_filter(models, ESP_WN_PREFIX, NULL);
    afe_cfg.aec_init           = false;           /* no loudspeaker reference channel */
    afe_cfg.se_init            = false;           /* SE beamforming requires ≥2 mics  */
    afe_cfg.wakenet_mode       = DET_MODE_90;     /* single-channel; default is 2CH   */
    afe_cfg.pcm_config = (afe_pcm_config_t){
        .total_ch_num = 1,
        .mic_num      = 1,
        .ref_num      = 0,
        .sample_rate  = 16000,
    };

    engine->afe_data = engine->afe_handle->create_from_config(&afe_cfg);
    ESP_LOGI(TAG, "AFE ready — wake model: %s", afe_cfg.wakenet_model_name);

    /* ── MultiNet ────────────────────────────────────────────────────────── */
    char *mn_name         = esp_srmodel_filter(models, ESP_MN_PREFIX, ESP_MN_ENGLISH);
    engine->multinet      = esp_mn_handle_from_name(mn_name);
    engine->mn_model_data = engine->multinet->create(mn_name, CMD_TIMEOUT_MS);

    esp_mn_node_t  *cmd_root = build_command_list();
    esp_mn_error_t *err      = engine->multinet->set_speech_commands(engine->mn_model_data,
                                                                      cmd_root);
    if (err && err->num > 0) {
        for (int i = 0; i < err->num; i++) {
            ESP_LOGW(TAG, "Command rejected: \"%s\"", err->phrases[i]->string);
        }
    }

    ESP_LOGI(TAG, "MultiNet ready — model: %s", mn_name);
}
