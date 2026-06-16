#pragma once

#include <stdbool.h>         /* esp_afe_config.h uses bool without including stdbool.h */
#include "esp_afe_sr_iface.h"
#include "esp_mn_iface.h"

/* Maximum time (ms) MultiNet waits for a command after wake word */
#define CMD_TIMEOUT_MS  5000

typedef struct {
    const esp_afe_sr_iface_t *afe_handle;
    esp_afe_sr_data_t        *afe_data;
    const esp_mn_iface_t     *multinet;
    model_iface_data_t       *mn_model_data;
} sr_engine_t;

void sr_engine_init(sr_engine_t *engine);
