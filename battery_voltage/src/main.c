#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "driver/gpio.h"

const static char *TAG = "battery";

#define ADC_UNIT ADC_UNIT_1
#define ADC_CHANNEL ADC_CHANNEL_1 // GPIO 37
#define ADC_ATTEN ADC_ATTEN_DB_12
#define ADC_BITWIDTH ADC_BITWIDTH_DEFAULT

typedef struct
{
    int adc_raw;
    int adc_cal;
    int voltage;
} battery_t;

battery_t battery;

adc_cali_handle_t adc_calibration_init(void)
{
    adc_cali_handle_t adc_cali_handle = NULL;
    esp_err_t ret = ESP_FAIL;
    bool calibrated = false;

    if (!calibrated)
    {
        ESP_LOGI(TAG, "calibration scheme version is %s", "Line Fitting");
        adc_cali_line_fitting_config_t cali_config = {
            .unit_id = ADC_UNIT,
            .atten = ADC_ATTEN,
            .bitwidth = ADC_BITWIDTH,
        };
        ret = adc_cali_create_scheme_line_fitting(&cali_config, &adc_cali_handle);
        ESP_ERROR_CHECK(ret);
        if (ret == ESP_OK)
        {
            calibrated = true;
        }
    }
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Calibration Success");
    }
    else if (ret == ESP_ERR_NOT_SUPPORTED || !calibrated)
    {
        ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
    }
    else
    {
        ESP_LOGE(TAG, "Invalid arg or no memory");
    }
    return adc_cali_handle;
}

adc_oneshot_unit_handle_t adc_init(void)
{
    adc_oneshot_unit_handle_t adc_handle = NULL;

    ESP_LOGI(TAG, "install adc unit");
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc_handle));

    ESP_LOGI(TAG, "config adc unit");
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH,
        .atten = ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, ADC_CHANNEL, &config));

    return adc_handle;
}

void app_main(void)
{
    gpio_set_direction(GPIO_NUM_21, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_21, 0);

    adc_oneshot_unit_handle_t adc_handle = adc_init();
    adc_cali_handle_t adc1_cali_chan0_handle = adc_calibration_init();

    gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
    uint8_t led_state = 0;

    while (1)
    {

        gpio_set_level(GPIO_NUM_25, led_state);
        led_state = !led_state;

        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_CHANNEL, &battery.adc_raw));
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan0_handle, battery.adc_raw, &battery.adc_cal));

        battery.voltage = (int)((battery.adc_cal * (100 + 220)) / 100);

        ESP_LOGI(TAG, "ADC%d channel[%d] adc raw: %4d adc cal: %4d voltage: %4d mV", ADC_UNIT + 1, ADC_CHANNEL, battery.adc_raw, battery.adc_cal, battery.voltage);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
