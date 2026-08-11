#include "main.h"
#include "ttn.h"

const char *appEui = "0000000000000000";
const char *devEui = "70B3D57ED00686E5";
const char *appKey = "DED711E1364D0E24B5579B1CAAF65ECB";

TaskHandle_t xsendMessagesTask = NULL;
TaskHandle_t xgetPressureTask = NULL;
TaskHandle_t xgetFlowTask = NULL;

// Pins and other resources for TTN
#define TTN_SPI_HOST SPI2_HOST
#define TTN_SPI_DMA_CHAN SPI_DMA_DISABLED
#define TTN_PIN_SPI_SCLK GPIO_NUM_5
#define TTN_PIN_SPI_MOSI GPIO_NUM_27
#define TTN_PIN_SPI_MISO GPIO_NUM_19
#define TTN_PIN_NSS GPIO_NUM_18
#define TTN_PIN_RXTX TTN_NOT_CONNECTED
#define TTN_PIN_RST GPIO_NUM_14
#define TTN_PIN_DIO0 GPIO_NUM_26
#define TTN_PIN_DIO1 GPIO_NUM_35

const unsigned TX_INTERVAL_TTN = 120; // Seconds --> 2 minutos

uint8_t main_buffer[10];

const char *TAG_TTN = "ttn";

void print_rf_setting(const char *window, const ttn_rf_settings_t settings)
{
    if (settings.spreading_factor == TTN_SF_NONE)
    {
        ESP_LOGI(TAG_TTN, "%s: no usado.", window);
    }
    else if (settings.spreading_factor == TTN_FSK)
    {
        ESP_LOGI(TAG_TTN, "%s: FSK, BW %d kHz, %ld.%ld MHz", window, settings.bandwidth * 125, settings.frequency / 1000000, (settings.frequency % 1000000 + 50000) / 100000);
    }
    else
    {
        ESP_LOGI(TAG_TTN, "%s: SF%2d, BW %d kHz, %ld.%ld MHz", window, settings.spreading_factor + 5, settings.bandwidth * 125, settings.frequency / 1000000, (settings.frequency % 1000000 + 50000) / 100000);
    }
}

void send_messages(void *pvParameter)
{
    ttn_rf_settings_t tx_settings = ttn_tx_settings();
    while (true)
    {
        print_rf_setting("tx", tx_settings);
        // ESP_LOGW(TAG_TTN, "buffer[0]: 0x%02x buffer[1]: 0x%02x buffer[2]: 0x%02x buffer[3]: 0x%02x", main_buffer[0], main_buffer[1], main_buffer[2], main_buffer[3]);
        ESP_LOGI(TAG_TTN, "sending message");
        ttn_response_code_t res = ttn_transmit_message(main_buffer, sizeof(main_buffer), 2, false);
        if (res == TTN_SUCCESSFUL_TRANSMISSION)
        {
            ESP_LOGI(TAG_TTN, "message sent");
            gpio_set_level(GPIO_NUM_25, 0);
            vTaskDelay(pdMS_TO_TICKS(1000));
            gpio_set_level(GPIO_NUM_25, 1);
            vTaskDelay(pdMS_TO_TICKS(1000));
            gpio_set_level(GPIO_NUM_25, 0);
        }
        else
        {
            ESP_LOGI(TAG_TTN, "transmission failed");
        }
        ESP_LOGI(TAG_TTN, "RSSI: %d dBm", ttn_rssi());
        vTaskDelay(TX_INTERVAL_TTN * pdMS_TO_TICKS(1000));
    }
}

void message_received(const uint8_t *message, size_t length, ttn_port_t port)
{
    ESP_LOGI(TAG_TTN, "message of %d bytes received on port %d:", length, port);
    for (int i = 0; i < length; i++)
    {
        ESP_LOGI(TAG_TTN, " %02x", message[i]);
    }
}

void get_pressure(void *pvParameter)
{
    ESP_LOGI("pressure", "Get pressure initialized.");

    adc_oneshot_unit_handle_t adc1_handle = adc_init(ADC_UNIT_1, ADC_CHANNEL_4, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT);
    adc_oneshot_unit_handle_t adc2_handle = adc_init(ADC_UNIT_2, ADC_CHANNEL_5, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT);

    adc_cali_handle_t adc1_cali_chan4_handle = adc_calibration_init(ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT);
    adc_cali_handle_t adc2_cali_chan5_handle = adc_calibration_init(ADC_UNIT_2, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT);

    while (true)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, ADC_CHANNEL_4, &pressure_sensor_1.adc_raw));
        ESP_ERROR_CHECK(adc_oneshot_read(adc2_handle, ADC_CHANNEL_5, &pressure_sensor_2.adc_raw));

        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan4_handle, pressure_sensor_1.adc_raw, &pressure_sensor_1.voltage));
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc2_cali_chan5_handle, pressure_sensor_2.adc_raw, &pressure_sensor_2.voltage));

        pressure_sensor_1.value = ((pressure_sensor_1.voltage / 1000.0) - 0.483) * 250.0;
        pressure_sensor_2.value = ((pressure_sensor_2.voltage / 1000.0) - 0.483) * 250.0;

        pressure_sensor_1.data_buffer[0] = (pressure_sensor_1.voltage >> 8) & 0xFF;
        pressure_sensor_1.data_buffer[1] = (pressure_sensor_1.voltage) & 0xFF;
        memcpy(main_buffer + 0, pressure_sensor_1.data_buffer, 2);

        pressure_sensor_2.data_buffer[0] = (pressure_sensor_2.voltage >> 8) & 0xFF;
        pressure_sensor_2.data_buffer[1] = (pressure_sensor_2.voltage) & 0xFF;
        memcpy(main_buffer + 2, pressure_sensor_2.data_buffer, 2);

        ESP_LOGI("pressure", "ADC%d channel[%d] raw data: %4d voltaje: %4d mV %.2f kPa", ADC_UNIT_1 + 1, ADC_CHANNEL_4, pressure_sensor_1.adc_raw, pressure_sensor_1.voltage, pressure_sensor_1.value);
        ESP_LOGI("pressure", "ADC%d channel[%d] raw data: %4d voltaje: %4d mV %.2f kPa", ADC_UNIT_2 + 1, ADC_CHANNEL_5, pressure_sensor_2.adc_raw, pressure_sensor_2.voltage, pressure_sensor_2.value);
        vTaskDelay(WAIT_TIME_SENSORS * pdMS_TO_TICKS(1000));
        esp_task_wdt_reset();
    }
    ESP_ERROR_CHECK(adc_oneshot_del_unit(adc1_handle));
    ESP_ERROR_CHECK(adc_oneshot_del_unit(adc2_handle));
    vTaskDelete(NULL);
}

void get_flow(void *pvParameter)
{
    ESP_LOGI("flow", "Get flow initialized");
    QueueHandle_t queue = xQueueCreate(10, sizeof(int));

    pcnt_unit_handle_t pcnt_unit_a = pcnt_inits(PCNT_PIN_A);

    pcnt_event_callbacks_t cbs = {
        .on_reach = pcnt_on_reach,
    };
    ESP_ERROR_CHECK(pcnt_unit_register_event_callbacks(pcnt_unit_a, &cbs, queue));

    int pulse_count_a = 0, current_count_a = 0;
    int event_count = 0;

    while (true)
    {
        if (xQueueReceive(queue, &event_count, WAIT_TIME_SENSORS * pdMS_TO_TICKS(1000)))
        {
            ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit_a, &current_count_a));
            ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit_a));

            pulse_count_a += current_count_a;

            flow_sensor.rate = ((float)current_count_a / PULSES_PER_LITER) * 60.0;
            flow_sensor.rate_int = flow_sensor.rate * 100;

            flow_sensor.data_buffer[0] = (flow_sensor.rate_int >> 8) & 0xFF;
            flow_sensor.data_buffer[1] = flow_sensor.rate_int & 0xFF;

            memcpy(main_buffer + 4, flow_sensor.data_buffer, 2);

            ESP_LOGI("flow A", "%.2f L/min", flow_sensor.rate);

        }
    }
    pcnt_unit_stop(pcnt_unit_a);
    pcnt_unit_disable(pcnt_unit_a);
    pcnt_del_unit(pcnt_unit_a);
    vTaskDelete(NULL);
}

void app_main(void)
{
    gpio_reset_pin(GPIO_NUM_25);
    gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);

    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
    ESP_ERROR_CHECK(nvs_flash_init());

    ESP_LOGI(TAG_TTN, "config spi");
    spi_bus_config_t spi_bus_config = {
        .miso_io_num = TTN_PIN_SPI_MISO,
        .mosi_io_num = TTN_PIN_SPI_MOSI,
        .sclk_io_num = TTN_PIN_SPI_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(TTN_SPI_HOST, &spi_bus_config, TTN_SPI_DMA_CHAN));

    ttn_init();
    ttn_configure_pins(TTN_SPI_HOST, TTN_PIN_NSS, TTN_PIN_RXTX, TTN_PIN_RST, TTN_PIN_DIO0, TTN_PIN_DIO1);
    ttn_provision(devEui, appEui, appKey);
    ttn_on_message(message_received);

    ESP_LOGW(TAG_TTN, "joining");
    xTaskCreate(&get_pressure, "get pressure of water", 1024 * 4, NULL, 5, &xgetPressureTask);
    xTaskCreate(&get_flow, "get flow of water", 1024 * 2, NULL, 6, &xgetFlowTask);
    if (ttn_join())
    {
        ESP_LOGI(TAG_TTN, "joined");

        xTaskCreate(send_messages, "send messages to lorawan", 1024 * 4, NULL, 3, &xsendMessagesTask);
    }
    else
    {
        ESP_LOGE(TAG_TTN, "join failed");
    }
}