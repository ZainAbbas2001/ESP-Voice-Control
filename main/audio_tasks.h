#pragma once

#include "driver/i2s_std.h"
#include "sr_engine.h"

void audio_tasks_start(i2s_chan_handle_t rx_chan, sr_engine_t *engine);
