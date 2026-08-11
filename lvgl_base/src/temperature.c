#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/temperature_sensor.h"
#include "esp_random.h"

#include "temperature.h"

static const char *TAG = "TEMP_SEN";

temperature_sensor_handle_t temp_handle = NULL;

void temp_init(void)
{
    ESP_LOGI(TAG, "Install temperature sensor, expected temp ranger range: 10~50 ℃");
    temperature_sensor_config_t temp_sensor_config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(10, 50);
    ESP_ERROR_CHECK(temperature_sensor_install(&temp_sensor_config, &temp_handle));
    ESP_LOGI(TAG, "Enable temperature sensor");
    ESP_ERROR_CHECK(temperature_sensor_enable(temp_handle));
}

void temp_read(temp_data_t *data)
{
    //ESP_ERROR_CHECK(temperature_sensor_get_celsius(temp_handle, &data->temp));
    data->temp = 5 + (esp_random() % (int)((50 - 5) * 100)) / 100.0;
}