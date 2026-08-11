#include "main.h"

void get_flow(void *pvParameter)
{
    QueueHandle_t queue = xQueueCreate(10, sizeof(int));
    pcnt_unit_handle_t pcnt_unit = pcnt_init();

    pcnt_event_callbacks_t cbs = {
        .on_reach = pcnt_on_reach,
    };
    ESP_ERROR_CHECK(pcnt_unit_register_event_callbacks(pcnt_unit, &cbs, queue));

    ESP_ERROR_CHECK(pcnt_unit_enable(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(pcnt_unit));

    int pulse_count = 0;
    int current_count = 0;

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(WAIT_TIME_FLOW));

        ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit, &current_count));
        ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));

        pulse_count += current_count;

        float flow_rate = ((float)current_count / PULSES_PER_LITER) * 60.0; // L/min

        ESP_LOGI(TAG, "Pulses in last second: %d", current_count);
        ESP_LOGI(TAG, "Flow rate: %.2f L/min", flow_rate);
    }
}

void app_main(void)
{
    xTaskCreate(&get_flow, "get flow", 1024 * 2, NULL, 2, NULL);
}

static bool pcnt_on_reach(pcnt_unit_handle_t unit, const pcnt_watch_event_data_t *edata, void *user_ctx)
{
    BaseType_t high_task_wakeup;
    QueueHandle_t queue = (QueueHandle_t)user_ctx;
    xQueueSendFromISR(queue, &(edata->watch_point_value), &high_task_wakeup);

    return true;
}

static pcnt_unit_handle_t pcnt_init(void)
{
    ESP_LOGI(TAG, "install pcnt unit");
    pcnt_unit_config_t unit_config = {
        .high_limit = PCNT_HIGH_LIMIT,
        .low_limit = PCNT_LOW_LIMIT,
    };
    pcnt_unit_handle_t pcnt_unit = NULL;
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &pcnt_unit));

    pcnt_glitch_filter_config_t filter_config = {
        .max_glitch_ns = 10000,
    };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config));

    pcnt_chan_config_t chan_a_config = {
        .edge_gpio_num = EC11_GPIO_A,
        .level_gpio_num = EC11_GPIO_B,
    };
    pcnt_channel_handle_t pcnt_chan_a = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_a_config, &pcnt_chan_a));

    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_chan_a, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD));
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(pcnt_unit, PCNT_HIGH_LIMIT));

    return pcnt_unit;
}