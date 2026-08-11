#include "main.h"
#include "axp192.h"
#include "strings.h"
#include "stdint.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_idf_version.h"
#include "esp_system.h"
#include "inttypes.h"
#include "esp_flash.h"
#include "esp_err.h"
#include "spi_flash_mmap.h"
#include "nvs_flash.h"
#include "main.h"
#include "neo6.h"

void vTask_show_data(void *pvParameters)
{
       while (1)
       {
              ESP_LOGI("AXP192", "Ubat: %d", axp192_get_battery_voltage());
              ESP_LOGI("AXP192", "Icharge: %d", axp192_get_battery_charge_current());
              ESP_LOGI("AXP192", "Ibat: %d", axp192_get_battery_discharge_current());
              vTaskDelay(pdMS_TO_TICKS(2000));
       }
}
void read_gps_task()
{
       uint8_t *data = (uint8_t *)malloc(BUF_SIZE);
       while (1)
       {
              ESP_LOGI("GPS", "Read data");
              // Read data from UART
              int len = uart_read_bytes(UART_NUM1, data, BUF_SIZE, pdMS_TO_TICKS(20));
              // Write data back to UART
              uart_write_bytes(UART_NUM0, (const char *)data, len);
              vTaskDelay(pdMS_TO_TICKS(2000));
       }
}
void write_gps_task()
{
       uint8_t *data = (uint8_t *)malloc(BUF_SIZE);
       while (1)
       {
              ESP_LOGI("GPS", "Write data");
              // Read data from UART
              int len = uart_read_bytes(UART_NUM0, data, BUF_SIZE, pdMS_TO_TICKS(20));
              // Write data back to UART
              uart_write_bytes(UART_NUM1, (const char *)data, len);
              vTaskDelay(pdMS_TO_TICKS(2000));
       }
}
void app_main(void)
{
       /* Print chip information */
       esp_chip_info_t chip_info;
       esp_chip_info(&chip_info);
       printf("Este es un ESP32 con %d nucleos, WiFi%s%s, ", chip_info.cores,
              (chip_info.features & CHIP_FEATURE_BT) ? "/BT" : "",
              (chip_info.features & CHIP_FEATURE_BLE) ? "/BLE" : "");
       printf("silicon revision %d\n", chip_info.revision);
       axp192_i2c_master_init();
       /* Enable voltage on LDO3 for NEO6 GPS module */
       axp192_set_ldo2_voltage(3300);
       axp192_set_ldo2_state(axp192_on);
       ESP_LOGI("AXP192", "LDO2 Voltage: %d", axp192_get_ldo2_voltage());

       /* Enable voltage on DCDC1 for display */
       axp192_set_dcdc1_voltage(2500);
       axp192_set_dcdc1_state(axp192_on);
       ESP_LOGI("AXP192", "DCDC1 Voltage: %d", axp192_get_dcdc1_voltage());
       /* Enable voltage on LDO2 for SX1276 LORA module */
       axp192_set_ldo2_state(axp192_on);
       /* NVS is required for storing LoRa data */
       ESP_ERROR_CHECK(nvs_flash_init());
       axp192_set_pwron_wakeup_function_state(axp192_on);
       /* Required for Axp192_GetBatteryDischargeCurrent */
       axp192_set_adc_state(Axp192_BatteryCurrentAdc, axp192_on);
       /* Reuired for Axp192_GetBatteryCharge */
       axp192_set_coulomb_switch_control_state(axp192_on);
       uart_init();
       xTaskCreate(&vTask_show_data, "vTask_show_data", 2048, NULL, 1, NULL);
       xTaskCreate(read_gps_task, "read_gps_task", 2048, NULL, 10, NULL);
       xTaskCreate(write_gps_task, "write_gps_task", 2048, NULL, 10, NULL);
}