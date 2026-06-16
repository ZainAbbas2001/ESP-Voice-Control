#pragma once

#include "driver/i2s_std.h"

/* I2S pin assignments for INMP441 MEMS microphone */
#define I2S_SCK   GPIO_NUM_42   /* serial clock (BCLK) */
#define I2S_WS    GPIO_NUM_2    /* word select (LRCLK) */
#define I2S_SD    GPIO_NUM_41   /* serial data (DOUT)  */

/* INMP441 L/R pin must be tied to GND to select the left (mono) channel */

void i2s_mic_init(i2s_chan_handle_t *out_rx_chan);
