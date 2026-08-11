#ifndef PRESSURE_H
#define PRESSURE_H

#include "esp_log.h"
#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

#define P1_ADC_CHANNEL ADC_CHANNEL_4 // GPIO 32

#define P2_ADC_CHANNEL ADC_CHANNEL_5 // GPIO 12

#define ADC_ATTEN ADC_ATTEN_DB_12
#define ADC_BITWIDTH ADC_BITWIDTH_DEFAULT

typedef struct
{
    int adc_raw;
    int voltage;
    float value;
    uint8_t data_buffer[2];
} pressure_sensor_t;

adc_oneshot_unit_handle_t adc_init(adc_unit_t adc_unit, adc_channel_t adc_channel ,adc_atten_t adc_atten, adc_bitwidth_t adc_bitwidth);
adc_cali_handle_t adc_calibration_init(adc_unit_t adc_unit, adc_atten_t adc_atten, adc_bitwidth_t adc_bitwidth);

#endif // PRESSURE_H