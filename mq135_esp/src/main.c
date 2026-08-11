#include "main.h"

const static char *TAG = "ADC";

void app_main(void)
{
    

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH,
        .atten = ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, ADC_CHANNEL, &config));

    adc_cali_handle_t adc1_cali_chan0_handle = NULL;

    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT,
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&cali_config, &adc1_cali_chan0_handle));

        float Ro = mq_calibration();
        ESP_LOGI(TAG, "R0 = %f kOhm", Ro);
        float res = mq_resistance_calculation(adc_raw);
        ESP_LOGI(TAG, "RL: %f \n", res);

    while (1)
    {
        // ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan0_handle, adc_raw, &voltage));
        // ESP_LOGI(TAG, "ADC%d Channel[%d] Raw Data: %4d Voltage: %4d mV", ADC_UNIT + 1, ADC_CHANNEL, adc_raw, voltage);

        ESP_LOGI(TAG, "CARBON DIOXIDE:  %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_CARBON_DIOXIDE, LINEAR_CURVES));
        ESP_LOGI(TAG, "CARBON MONOXIDE: %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_CARBON_MONOXIDE, LINEAR_CURVES));
        ESP_LOGI(TAG, "ALCOHOL:         %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_ALCOHOL, LINEAR_CURVES));
        ESP_LOGI(TAG, "AMMONIUM:        %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_AMMONIUM, LINEAR_CURVES));
        ESP_LOGI(TAG, "TOLUENE:         %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_TOLUENE, LINEAR_CURVES));
        ESP_LOGI(TAG, "ACETONE:         %d ppm", mq_get_gas_percentage(mq_read() / Ro, GAS_ACETONE, LINEAR_CURVES));
        ESP_LOGI(TAG, "-----------------------");
    }
    ESP_ERROR_CHECK(adc_oneshot_del_unit(adc_handle));
}

float mq_resistance_calculation()
{
    ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_CHANNEL, &adc_raw));
    return (((4096.0 / adc_raw) - 1.0) * (float)RL_VALUE_MQ135);
}

float mq_calibration()
{
    int i;
    float rs_air = 0, r0;

    for (i = 0; i < CALIBARAION_SAMPLE_TIMES; i++)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_CHANNEL, &adc_raw));
        rs_air += mq_resistance_calculation(adc_raw);
        vTaskDelay(pdMS_TO_TICKS(CALIBRATION_SAMPLE_INTERVAL));
    }
    rs_air = rs_air / CALIBARAION_SAMPLE_TIMES;

    r0 = rs_air / RO_CLEAN_AIR_FACTOR_MQ135; // r0 according to the chart in the datasheet

    return r0;
}

float mq_read()
{
    int i;
    float rs = 0;

    for (i = 0; i < READ_SAMPLE_TIMES; i++)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, ADC_CHANNEL, &adc_raw));
        rs += mq_resistance_calculation(adc_raw);
        vTaskDelay(pdMS_TO_TICKS(READ_SAMPLE_INTERVAL));
    }

    rs = rs / READ_SAMPLE_TIMES;

    return rs;
}

int mq_get_gas_percentage(float rs_ro_ratio, gas_id_t gas_id, accuracy_t accuracy)
{
    if (accuracy == 0)
    {
        if (gas_id == GAS_CARBON_DIOXIDE)
        {
            return (pow(10, ((-2.890 * (log10(rs_ro_ratio))) + 2.055)));
        }
        else if (gas_id == GAS_CARBON_MONOXIDE)
        {
            return (pow(10, ((-3.891 * (log10(rs_ro_ratio))) + 2.750)));
        }
        else if (gas_id == GAS_ALCOHOL)
        {
            return (pow(10, ((-3.181 * (log10(rs_ro_ratio))) + 1.895)));
        }
        else if (gas_id == GAS_AMMONIUM)
        {
            return (pow(10, ((-2.469 * (log10(rs_ro_ratio))) + 2.005)));
        }
        else if (gas_id == GAS_TOLUENE)
        {
            return (pow(10, ((-3.479 * (log10(rs_ro_ratio))) + 1.658)));
        }
        else if (gas_id == GAS_ACETONE)
        {
            return (pow(10, ((-3.452 * (log10(rs_ro_ratio))) + 1.542)));
        }
    }

    else if (accuracy == 1)
    {
        if (gas_id == GAS_CARBON_DIOXIDE)
        {
            return (pow(10, ((-2.890 * (log10(rs_ro_ratio))) + 2.055)));
        }
        else if (gas_id == GAS_CARBON_MONOXIDE)
        {
            return (pow(10, (1.457 * pow((log10(rs_ro_ratio)), 2) - 4.725 * (log10(rs_ro_ratio)) + 2.855)));
        }
        else if (gas_id == GAS_ALCOHOL)
        {
            return (pow(10, ((-3.181 * (log10(rs_ro_ratio))) + 1.895)));
        }
        else if (gas_id == GAS_AMMONIUM)
        {
            return (pow(10, ((-2.469 * (log10(rs_ro_ratio))) + 2.005)));
        }
        else if (gas_id == GAS_TOLUENE)
        {
            return (pow(10, ((-3.479 * (log10(rs_ro_ratio))) + 1.658)));
        }
        else if (gas_id == GAS_ACETONE)
        {
            return (pow(10, (-1.004 * pow((log10(rs_ro_ratio)), 2) - 3.525 * (log10(rs_ro_ratio)) + 1.553)));
        }
    }
    return 0;
}
