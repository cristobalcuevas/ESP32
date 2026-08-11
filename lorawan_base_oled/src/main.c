#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include "nvs_flash.h"

#include "ttn.h"
#include "u8g2.h"
#include "u8g2_esp32_hal.h"

const char *appEui = "0000000000000000";
const char *devEui = "70B3D57ED00686E5";
const char *appKey = "DED711E1364D0E24B5579B1CAAF65ECB";

static const char *TAG_TTN = "ttn";
static const char *TAG_OLED = "oled";

u8g2_t u8g2;

// Pins and other resources
#define TTN_SPI_HOST SPI2_HOST
#define TTN_SPI_DMA_CHAN SPI_DMA_DISABLED
#define TTN_PIN_SPI_SCLK 5
#define TTN_PIN_SPI_MOSI 27
#define TTN_PIN_SPI_MISO 19
#define TTN_PIN_NSS 18
#define TTN_PIN_RXTX TTN_NOT_CONNECTED
#define TTN_PIN_RST 23
#define TTN_PIN_DIO0 26
#define TTN_PIN_DIO1 35

// Pins for oled screen I2C0
#define PIN_SDA GPIO_NUM_21
#define PIN_SCL GPIO_NUM_22
#define PIN_RST GPIO_NUM_NC

#define TX_INTERVAL 30

static uint8_t msgData[] = "Hello, world";

void send_messages(void *pvParameter)
{
    while (1)
    {
        ESP_LOGI(TAG_TTN, "Enviando mensaje");
        u8g2_DrawStr(&u8g2, 0, 16, (char *)"Enviando mensaje");
        u8g2_SendBuffer(&u8g2);
        ttn_response_code_t res = ttn_transmit_message(msgData, sizeof(msgData) - 1, 1, false);
        u8g2_DrawStr(&u8g2, 0, 24, (char *)msgData);
        u8g2_SendBuffer(&u8g2);

        if (res == TTN_SUCCESSFUL_TRANSMISSION)
        {
            ESP_LOGI(TAG_TTN, "Mensaje enviado");
            u8g2_DrawStr(&u8g2, 0, 32, (char *)"Mensaje enviado");
            u8g2_SendBuffer(&u8g2);
        }
        else
        {
            ESP_LOGI(TAG_TTN, "Fallo al enviar el mensaje");
        }
        vTaskDelay(TX_INTERVAL * pdMS_TO_TICKS(1000));
    }
}

void message_received(const uint8_t *message, size_t length, ttn_port_t port)
{
    printf("Message of %d bytes received on port %d:", length, port);
    for (int i = 0; i < length; i++)
        printf(" %02x", message[i]);
    printf("\n");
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
    u8g2_SetFont(&u8g2, u8g2_font_4x6_tr);
    while (1)
    {
        u8g2_ClearBuffer(&u8g2);
        u8g2_DrawStr(&u8g2, 0, 8, "LoRaWAN APP V0.0.1");
        u8g2_SendBuffer(&u8g2);
    }
}

void app_main(void)
{
    xTaskCreate(&oled_screen, "oled sceen show messages", 1024 * 4, NULL, 2, NULL);
    ESP_LOGI(TAG_OLED, "Tarea OLED creada");

    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
    ESP_ERROR_CHECK(nvs_flash_init());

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

    ESP_LOGI(TAG_TTN, "Uniendose");
    if (ttn_join())
    {
        ESP_LOGI(TAG_TTN, "Unido");
        xTaskCreate(send_messages, "send messages to ttn", 1024 * 4, NULL, 1, NULL);
    }
    else
    {
        ESP_LOGI(TAG_TTN, "Fallo al unirse");
    }
}