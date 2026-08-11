#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

#define ADC_UNIT ADC_UNIT_1
#define ADC_CHANNEL ADC_CHANNEL_4
#define ADC_ATTEN ADC_ATTEN_DB_12
#define ADC_BITWIDTH ADC_BITWIDTH_DEFAULT
#define WAIT_TIME_PRESSURE 1000

const static char *TAG = "ADC";

static int adc_raw = 0;
static int voltage = 0;
static float pressure = 0;

bool adc1_chan0_calibrated = false;

#endif // MAIN_H