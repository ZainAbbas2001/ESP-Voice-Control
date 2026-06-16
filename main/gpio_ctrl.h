#pragma once

/* Pin assignments — edit to match your board */
#define PIN_LED         GPIO_NUM_10   /* controlled load (LED or relay trigger) */
#define PIN_LISTEN_LED  GPIO_NUM_11   /* lit while listening for a command      */
#define PIN_RELAY_1     GPIO_NUM_12
#define PIN_RELAY_2     GPIO_NUM_13

/* Voice command IDs — must match sr_engine.c registration */
#define CMD_LIGHT_ON    1
#define CMD_LIGHT_OFF   2
#define CMD_RELAY_ON    3
#define CMD_RELAY_OFF   4
#define CMD_ALL_ON      5
#define CMD_ALL_OFF     6

void gpio_ctrl_init(void);
void gpio_ctrl_execute(int cmd_id);
