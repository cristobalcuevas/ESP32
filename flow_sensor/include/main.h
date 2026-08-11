#ifndef MAIN_H
#define MAIN_H

#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PCNT_HIGH_LIMIT 10000
#define PCNT_LOW_LIMIT -10000
#define EC11_GPIO_A 2
#define EC11_GPIO_B -1
#define PULSES_PER_LITER 450
#define WAIT_TIME_FLOW 1000

const static char *TAG = "FLOW";

void get_flow(void *pvParameter);
static bool pcnt_on_reach(pcnt_unit_handle_t unit, const pcnt_watch_event_data_t *edata, void *user_ctx);
static pcnt_unit_handle_t pcnt_init(void);

#endif // MAIN_H