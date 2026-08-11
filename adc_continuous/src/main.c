#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_continuous.h"

#define ADC_UNIT ADC_UNIT_1
#define ADC_CHANNEL_NUM 2
#define ADC_BUF_SIZE 1024
#define ADC_FRAME_SIZE 256
#define ADC_MAX_STORE_BUF_SIZE 1024
#define ADC_SAMPLE_FREQ_HZ 20000
#define ADC_CONV_MODE ADC_CONV_SINGLE_UNIT_1
#define ADC_OUTPUT_FORMAT ADC_DIGI_OUTPUT_FORMAT_TYPE1

static adc_continuous_handle_t handle = NULL;

static TaskHandle_t s_task_handle;

static bool IRAM_ATTR s_conv_done_cb(adc_continuous_handle_t handle, const adc_continuous_evt_data_t *edata, void *user_data)
{
    BaseType_t mustYield = pdFALSE;
    vTaskNotifyGiveFromISR(s_task_handle, &mustYield);
    return (mustYield == pdTRUE);
}

void app_main(void)
{
    esp_err_t ret;
    uint8_t result[ADC_FRAME_SIZE] = {0};
    uint32_t out_length = 0;

    s_task_handle = xTaskGetCurrentTaskHandle();

    adc_continuous_handle_cfg_t adc_config = {
        .max_store_buf_size = ADC_BUF_SIZE,
        .conv_frame_size = ADC_FRAME_SIZE,
    };
    ESP_ERROR_CHECK(adc_continuous_new_handle(&adc_config, &handle));

    adc_continuous_config_t dig_cfg = {
        .sample_freq_hz = ADC_SAMPLE_FREQ_HZ,
        .pattern_num = ADC_CHANNEL_NUM,
        .conv_mode = ADC_CONV_MODE,
        .format = ADC_OUTPUT_FORMAT,
    };

    adc_digi_pattern_config_t pattern[] = {
        {.atten = ADC_ATTEN_DB_0, .channel = ADC_CHANNEL_1, .unit = ADC_UNIT, .bit_width = SOC_ADC_DIGI_MAX_BITWIDTH},
        {.atten = ADC_ATTEN_DB_0, .channel = ADC_CHANNEL_4, .unit = ADC_UNIT, .bit_width = SOC_ADC_DIGI_MAX_BITWIDTH},
    };

    dig_cfg.adc_pattern = pattern;
    ESP_ERROR_CHECK(adc_continuous_config(handle, &dig_cfg));

    adc_continuous_evt_cbs_t cbs = {
        .on_conv_done = s_conv_done_cb,
    };

    ESP_ERROR_CHECK(adc_continuous_register_event_callbacks(handle, &cbs, NULL));

    ESP_ERROR_CHECK(adc_continuous_start(handle));
    while (true)
    {

        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        while (true)
        {
            ret = adc_continuous_read(handle, result, ADC_FRAME_SIZE, &out_length, 0);

            if (ret == ESP_OK)
            {
                for (int i = 0; i < out_length; i += SOC_ADC_DIGI_RESULT_BYTES)
                {
                    adc_digi_output_data_t *digi_output = (adc_digi_output_data_t *)&result[i];
                    uint32_t chan_num = digi_output->type1.channel;
                    uint32_t data = digi_output->type1.data;
                    printf("Channel: %lu Value: %lu \n", chan_num, data);
                }
                vTaskDelay(1);
            }
        }
    }
    ESP_ERROR_CHECK(adc_continuous_stop(handle));
    ESP_ERROR_CHECK(adc_continuous_deinit(handle));
}