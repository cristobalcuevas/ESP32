#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "mlx90614.h"

static const char *TAG = "TEST";

#define MLX90614_DEFAULT_ADDRESS 0x5A
#define MLX90614_SDA_GPIO GPIO_NUM_21
#define MLX90614_SCL_GPIO GPIO_NUM_22

void app_main()
{
    MLX90614_SMBusInit(MLX90614_SDA_GPIO, MLX90614_SCL_GPIO, 50000); // sda scl and 50kHz

    float temp_object = 0;
    float temp_ambient = 0;
    while (true)
    {
        // printf("test-data-log:%lf \r\n", temp);
        MLX90614_GetTo(MLX90614_DEFAULT_ADDRESS, &temp_object);
        MLX90614_GetTa(MLX90614_DEFAULT_ADDRESS, &temp_ambient);
        ESP_LOGI(TAG, "Object: %.2lf °C Ambient: %.2lf °C", temp_object, temp_ambient);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}