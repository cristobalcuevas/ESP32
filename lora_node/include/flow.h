#ifndef FLOW_H
#define FLOW_H

#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#define PCNT_HIGH_LIMIT 10000
#define PCNT_LOW_LIMIT -10000
#define PCNT_PIN_A GPIO_NUM_2 // GPIO_NUM_2
#define PULSES_PER_LITER 450

typedef struct
{
    float rate;
    uint16_t rate_int;
    uint8_t data_buffer[2];
} flow_sensor_t;

/**
 * @brief Init pulse counter module.
 *
 * The function install pulse counter unit, config filter and channel.
 * 
 * @param gpio_pin pin to read
 * @return Handle of pulse counter unit
 */
pcnt_unit_handle_t pcnt_inits(gpio_num_t gpio_pin);

/**
 * @brief Transmits a message
 *
 * @param unit PCNT unit handle
 * @param edata PCNT watch event data
 * @param user_ctx
 * @return `true` if enabled, `false` if disabled
 */
bool pcnt_on_reach(pcnt_unit_handle_t unit, const pcnt_watch_event_data_t *edata, void *user_ctx);

#endif // FLOW_H