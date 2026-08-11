#include <stdio.h>
#include "esp_spiffs.h"
#include "esp_log.h"
#include "esp_err.h"

#define TAG "SPIFFS"

void app_main(void)
{
    ESP_LOGI(TAG, "Initializing...");

    esp_vfs_spiffs_conf_t config = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true,
    };
    esp_err_t ret = esp_vfs_spiffs_register(&config);

    if (ret != ESP_OK)
    {
        if (ret == ESP_FAIL)
        {
            ESP_LOGE(TAG, "Failed to mount or format filesystem");
        }
        else if (ret == ESP_ERR_NOT_FOUND)
        {
            ESP_LOGE(TAG, "Failed to find SPIFFS partition");
        }
        else
        {
            ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
    }

    size_t total = 0, used = 0;
    ret = esp_spiffs_info(NULL, &total, &used);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to get SPIFFS partition information (%s)", esp_err_to_name(ret));
    }

    ESP_LOGI(TAG, "Partition size: total: %d, used: %d", total, used);

    FILE *file = fopen("/spiffs/texto.txt", "r");
    if (file == NULL)
    {
        ESP_LOGE(TAG, "File does not exist!");
    }
    else
    {
        char line[256];
        while (fgets(line, sizeof(line), file) != NULL)
        {
            printf(line);
        }
        fclose(file);
    }
    esp_vfs_spiffs_unregister(NULL);
}