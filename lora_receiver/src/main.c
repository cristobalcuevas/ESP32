#include <stdio.h>
#include <assert.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lora.h"
#include "u8g2.h"
#include "u8g2_esp32_hal.h"
#include "esp_log.h"

#define TAG "receiver"
#define TAG_OLED "oled"

#define SIZE_BUFFER 30

// Pins for oled screen I2C0
#define PIN_SDA GPIO_NUM_21
#define PIN_SCL GPIO_NUM_22
#define PIN_RST GPIO_NUM_NC

u8g2_t u8g2;

void task_rx(void *pvParameter)
{
   uint8_t buf[255];
   uint8_t len;
   esp_err_t err = lora_begin_rx(&len);
      //lora_set_mode(LORA_OP_MODE_RX_CONTINUOUS);
   while (true)
   {
      while (err == ESP_OK)
      {
         lora_read_rx(buf, len);
         ESP_LOGI(TAG, "Received: %s", buf);
      }
      vTaskDelay(pdMS_TO_TICKS(4000));
   }
   lora_end_rx();
   vTaskDelete(NULL);
}

void oled_screen(void *pvParameter)
{
   u8g2_esp32_hal_t u8g2_esp32_hal = {
       .sda = PIN_SDA,
       .scl = PIN_SCL,
       .reset = PIN_RST,
   };
   u8g2_esp32_hal_init(u8g2_esp32_hal);
   ESP_LOGI(TAG_OLED, "HAL I2C pantalla OLED inicializado.");

   u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, u8g2_esp32_i2c_byte_cb, u8g2_esp32_gpio_and_delay_cb);

   u8x8_SetI2CAddress(&u8g2.u8x8, 0x78);
   u8g2_InitDisplay(&u8g2);
   u8g2_SetPowerSave(&u8g2, 0);
   ESP_LOGI(TAG_OLED, "Pantalla OLED inicializada.");
   u8g2_SetBitmapMode(&u8g2, 1);
   u8g2_SetFontMode(&u8g2, 1);
   u8g2_SetFont(&u8g2, u8g2_font_6x10_tr);
   while (1)
   {
      u8g2_ClearBuffer(&u8g2);
      u8g2_DrawStr(&u8g2, 0, 10, "Hola Mundo");
      u8g2_SendBuffer(&u8g2);
      vTaskDelay(pdMS_TO_TICKS(500));
   }
   vTaskDelete(NULL);
}

void app_main()
{

   ESP_ERROR_CHECK(lora_init());

   BaseType_t res;
   res = xTaskCreate(&oled_screen, "oled sceen show messages", 1024 * 4, NULL, 1, NULL);
   assert(res == pdTRUE);

   res = xTaskCreate(&task_rx, "task_rx", 1024 * 4, NULL, 2, NULL);
   assert(res == pdTRUE);
}