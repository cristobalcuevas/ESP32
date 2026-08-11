#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pms5003.h"

void app_main()
{
    pms5003_config_t pms0 = {
            .rxd_pin = GPIO_NUM_3,
            .txd_pin = GPIO_NUM_1,
            .uart_instance = UART_NUM_0,
            .uart_buffer_size = 128
    };
    pms5003_setup(&pms0);

    while(true)
    {
        pms5003_measurement_t reading;
        pms5003_make_measurement(&pms0, &reading);
        pms5003_print_measurement(&reading);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}