
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "lwip/apps/sntp.h"
#include <time.h>
#include <sys/time.h>

const char *TAG = "sntp";

#define WIFI_SSID "CUEVAS VASQUEZ 2.4G"
#define WIFI_PASS "Dc18202505"

    time_t now = 0;
    struct tm timeinfo = {0};

typedef struct
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
} datetime_t;

void wifi_init_app_main(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());
}

void sntp_init_app_main(void)
{
    int retry = 0;
    const int retry_count = 10;
    ESP_LOGI(TAG, "Initializing SNTP");
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();


    while (timeinfo.tm_year < (2016 - 1900) && ++retry < retry_count)
    {
        ESP_LOGI(TAG, "Esperando la sincronización del tiempo... (%d/%d)", retry, retry_count);
        vTaskDelay(pdMS_TO_TICKS(2000));
        time(&now);
        localtime_r(&now, &timeinfo);
    }
}

void get_sntp_time(time_t *now, struct tm *timeinfo, datetime_t *datetime)
{
    time(now);
    setenv("TZ", "CLT3CLST,M9.1.6/24,M4.1.6/24", 1);
    tzset();
    localtime_r(now, timeinfo);
    datetime->year = timeinfo->tm_year + 1900;
    datetime->month = timeinfo->tm_mon + 1;
    datetime->day = timeinfo->tm_mday;
    datetime->hour = timeinfo->tm_hour;
    datetime->minute = timeinfo->tm_min;
    datetime->second = timeinfo->tm_sec;
}

static void vSNTP_get_time_task(void *pvParameter)
{
    datetime_t current_time;
    while (1)
    {
        get_sntp_time(&now, &timeinfo, &current_time);
        ESP_LOGI(TAG, "Fecha y hora actuales: %d-%02d-%02d %02d:%02d:%02d",
                 current_time.year, current_time.month, current_time.day,
                 current_time.hour - 1, current_time.minute, current_time.second);
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_app_main();

    sntp_init_app_main();

    xTaskCreate(&vSNTP_get_time_task, "vSNTP_get_time_task", 1024 * 2, NULL, 1, NULL);
}
