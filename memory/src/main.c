#include <stdio.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#define TAG "Memory"

void app_main()
{

    int DRam = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    int IRam = heap_caps_get_free_size(MALLOC_CAP_32BIT) - heap_caps_get_free_size(MALLOC_CAP_8BIT);
    int free = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    int  stack = uxTaskGetStackHighWaterMark(NULL);
    int internal = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    int external = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);

    ESP_LOGI(TAG, "DRAM =\t %d", DRam);
    ESP_LOGI(TAG, "IRam =\t %d", IRam);
    ESP_LOGI(TAG, "free =\t %d", free);
    ESP_LOGI(TAG, "stack =\t %d", stack);
    ESP_LOGI(TAG, "internal =\t %d", internal);
    ESP_LOGI(TAG, "external =\t %d", external);

}