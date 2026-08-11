#ifndef MAIN_H
#define MAIN_H

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "esp_task_wdt.h"

#include "pressure.h"
#include "flow.h"

#define WAIT_TIME_SENSORS 5U

typedef struct
{
    int adc_raw;
    int adc_cal;
    int voltage;
    uint8_t data_buffer[2];
} battery_t;

battery_t battery;

pressure_sensor_t pressure_sensor_1;
pressure_sensor_t pressure_sensor_2;

flow_sensor_t flow_sensor;


bool adc1_chan0_calibrated = false;

#endif // MAIN_H