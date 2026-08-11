#include "pressure.h"

const char *TAG_PRESSURE = "pressure";

static bool adc1_initialized = false;
static bool adc2_initialized = false;

adc_oneshot_unit_handle_t adc_init(adc_unit_t adc_unit, adc_channel_t adc_channel, adc_atten_t adc_atten, adc_bitwidth_t adc_bitwidth)
{
    static adc_oneshot_unit_handle_t adc1_handle = NULL;
    static adc_oneshot_unit_handle_t adc2_handle = NULL;
    adc_oneshot_unit_handle_t adc_handle = NULL;

    if (adc_unit == ADC_UNIT_1)
    {
        if (!adc1_initialized)
        {
            ESP_LOGI(TAG_PRESSURE, "install adc unit 1");
            adc_oneshot_unit_init_cfg_t init_config = {
                .unit_id = adc_unit,
                .ulp_mode = ADC_ULP_MODE_DISABLE,
            };
            ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc1_handle));
            adc1_initialized = true;
        }
        adc_handle = adc1_handle;
    }
    else if (adc_unit == ADC_UNIT_2)
    {
        if (!adc2_initialized)
        {
            ESP_LOGI(TAG_PRESSURE, "install adc unit 2");
            adc_oneshot_unit_init_cfg_t init_config = {
                .unit_id = adc_unit,
                .ulp_mode = ADC_ULP_MODE_DISABLE,
            };
            ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &adc2_handle));
            adc2_initialized = true;
        }
        adc_handle = adc2_handle;
    }

    ESP_LOGI(TAG_PRESSURE, "config adc unit");
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = adc_bitwidth,
        .atten = adc_atten,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, adc_channel, &config));

    return adc_handle;
}

adc_cali_handle_t adc_calibration_init(adc_unit_t adc_unit, adc_atten_t adc_atten, adc_bitwidth_t adc_bitwidth)
{
    adc_cali_handle_t adc_cali_handle = NULL;

    ESP_LOGI(TAG_PRESSURE, "calibration scheme version is Line Fitting");
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = adc_unit,
        .atten = adc_atten,
        .bitwidth = adc_bitwidth,
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&cali_config, &adc_cali_handle));

    return adc_cali_handle;
}