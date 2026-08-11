#ifndef __LORA_H__
#define __LORA_H__

#include <string.h>
#include <stdint.h>
#include "lora.h"
#include "lora_reg.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "rom/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

#define CONFIG_CS_GPIO GPIO_NUM_18
#define CONFIG_RST_GPIO GPIO_NUM_14
#define CONFIG_MISO_GPIO GPIO_NUM_19
#define CONFIG_MOSI_GPIO GPIO_NUM_27
#define CONFIG_SCK_GPIO GPIO_NUM_5

#define CONFIG_LORA_FREQ 915E6
#define CONFIG_LORA_SYNC_WORD 0x32
#define CONFIG_LORA_PREAMBLE_LEN 255
#define CONFIG_LORA_TX_POWER 17
#define CONFIG_LORA_SPREADING_FACTOR 12
#define CONFIG_LORA_CODING_RATE 5
#define CONFIG_LORA_INIT_TIMEOUT 100
#define PA_OUTPUT_RFO_PIN 0
#define PA_OUTPUT_PA_BOOST_PIN 1

void lora_write_reg(lora_reg_t reg, uint8_t val);
uint8_t lora_read_reg(uint8_t reg);
void lora_clear_irq(void);
void lora_set_mode(lora_reg_op_mode_t mode);
void lora_reset(void);
void lora_explicit_header_mode(void);
void lora_implicit_header_mode(int size);
void lora_set_tx_power(uint8_t level);
void lora_set_frequency(uint64_t frequency);
void lora_set_spreading_factor(uint8_t sf);
void lora_set_bandwidth(uint64_t sbw);
void lora_set_coding_rate(uint8_t denominator);
void lora_set_preamble_length(uint16_t length);
void lora_set_sync_word(uint8_t word);
void lora_enable_crc(void);
void lora_disable_crc(void);
esp_err_t lora_init(void);
void lora_begin_tx(void);
esp_err_t lora_write_tx(uint8_t *buf, uint8_t size);
esp_err_t lora_end_tx(void);
esp_err_t lora_begin_rx(uint8_t *len);
esp_err_t lora_read_rx(uint8_t *buf, uint8_t size);
void lora_end_rx(void);
int lora_received(void);
int16_t lora_packet_rssi(void);
float lora_packet_snr(void);
void lora_close(void);
void lora_dump_registers(void);
void lora_waiting_cad(void);
bool lora_is_cad_detected(void);
esp_err_t lora_waiting_cad_rx(uint8_t *len);


#endif //__LORA_REG_H__