#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <math.h>
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

#define ADC_UNIT ADC_UNIT_2
#define ADC_CHANNEL ADC_CHANNEL_4
#define ADC_ATTEN ADC_ATTEN_DB_12
#define ADC_BITWIDTH ADC_BITWIDTH_DEFAULT

//MQ135 SENSOR
#define         RL_VALUE_MQ135                 (1) //load resistance in kilo ohms
#define         RO_CLEAN_AIR_FACTOR_MQ135      (3.59)  //RO_CLEAR_AIR_FACTOR=(Sensor resistance in clean air)/RO,
                                                    //which is derived from the chart in datasheet
#define         CALIBARAION_SAMPLE_TIMES     (50)
#define         CALIBRATION_SAMPLE_INTERVAL  (500)
#define         READ_SAMPLE_INTERVAL         (50)    //define how many samples you are going to take in normal operation
#define         READ_SAMPLE_TIMES            (5)     //define the time interal(in milisecond) between each samples in 
                                                     //normal operation


typedef enum {
    GAS_CARBON_DIOXIDE,
    GAS_CARBON_MONOXIDE,
    GAS_ALCOHOL,
    GAS_AMMONIUM,
    GAS_TOLUENE,
    GAS_ACETONE
} gas_id_t;

typedef enum {
    LINEAR_CURVES,
    NON_LINEAR_CURVES
} accuracy_t;

adc_oneshot_unit_handle_t adc_handle = NULL;

static int adc_raw = 0;
static int voltage = 0;

float mq_resistance_calculation();
float mq_calibration();
float mq_read();
int mq_get_gas_percentage(float rs_ro_ratio, gas_id_t gas_id, accuracy_t accuracy);

#endif // MAIN_H