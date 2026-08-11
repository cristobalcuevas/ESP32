#include <stdio.h>
#include <assert.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "lora.h"

#define TIME_TO_WAIT 5 // Segundos
#define SIZE_BUFFER 30
#define TAG "sender"

char buffer[SIZE_BUFFER];
uint32_t count = 0;

void task_tx(void* pvParameter)
{
   while (true)
   {
      snprintf(buffer, SIZE_BUFFER, " Hola Pucon %ld", count++);
      lora_send_packet((uint8_t *)buffer, SIZE_BUFFER);
      ESP_LOGI(TAG, "Paquete enviado");
      vTaskDelay(TIME_TO_WAIT * pdMS_TO_TICKS(1000));
   }
}

void app_main()
{
   lora_init();
   lora_set_frequency(915E6);
   lora_set_tx_power(17);
   lora_set_spreading_factor(12);
   lora_set_bandwidth(125E3);
   lora_set_coding_rate(5);
   lora_set_sync_word(0x32);
   lora_enable_crc();
   lora_dump_registers();
   BaseType_t res = xTaskCreate(&task_tx, "task_tx", 2048, NULL, 5, NULL);
   assert(res == pdTRUE);
}