#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "lvgl.h"
#include "lv_conf.h"

#include "lvgl_conf.h"
#include "main.h"
#include "pin_config.h"
#include "temperature.h"
#include "imu.h"
#include "ui.h"
// #include "lvgl_demo_ui.h"

QueueHandle_t sensor_data_queue;

void lvgl_task(void *pvParameters)
{
    while (1)
    {
        lv_task_handler();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void ui_task(void *pvParameters)
{
    sensor_data_t sensor_data;

    while (1)
    {
        if (xQueueReceive(sensor_data_queue, &sensor_data, pdMS_TO_TICKS(100)) == pdPASS)
        {
            ui_update(&sensor_data);
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void temp_task(void *pvParameters)
{
    temp_data_t temp_values;
    while (1)
    {

        temp_read(&temp_values);
        if (xQueueSend(sensor_data_queue, &temp_values, pdMS_TO_TICKS(10)) != pdPASS)
        {
            printf("Error: Cola llena, datos de temperatura no enviados\n");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void imu_task(void *pvParameters)
{
    imu_data_t imu_values;

    while (1)
    {
        imu_read(&imu_values);

        if (xQueueSend(sensor_data_queue, &imu_values, pdMS_TO_TICKS(10)) != pdPASS)
        {
            printf("Error: Cola llena, datos no enviados\n");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    configure_gpio();
    lvgl_setup();
    create_display_timers();
    initialize_screen();
    temp_init();

    sensor_data_queue = xQueueCreate(20, sizeof(sensor_data_t));
    if (sensor_data_queue == NULL) {
        printf("Error: No se pudo crear la cola\n");
        return;
    }

    xTaskCreatePinnedToCore(lvgl_task, "LVGL Task", LVGL_TASK_STACK_SIZE, NULL, LVGL_TASK_PRIORITY, NULL, 0);
    xTaskCreatePinnedToCore(ui_task, "UI Task", 4096, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(temp_task, "Temp Task", 4096, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(imu_task, "IMU Task", 4096, NULL, 1, NULL, 1);
}