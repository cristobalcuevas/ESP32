#include <driver/i2c.h>
#include "driver/gpio.h"
#include "vl53l0x.h"

void app_main()
{
    vl53l0x_t *vl53l0x;

    vl53l0x = vl53l0x_config(I2C_NUM_1, GPIO_NUM_22, GPIO_NUM_21, -1, 0x29, 0);
    vl53l0x_init(vl53l0x);
    while(true)
    {
        uint16_t result;
        
        result = vl53l0x_readRangeSingleMillimeters(vl53l0x);

        printf("Result %.2f cm\n", (float)result / 10.0);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    vl53l0x_end(vl53l0x);
}