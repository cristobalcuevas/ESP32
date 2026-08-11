#include "lora.h"

static const char *TAG = "lora";

static spi_device_handle_t __spi;

static int __implicit;

/**
 * Write a value to a register.
 * @param reg The register to write.
 * @param val Value to write.
 */
void lora_write_reg(lora_reg_t reg, uint8_t val)
{
   ESP_LOGV(TAG, "Write %#02x to %#02x register", val, reg);
   uint8_t out[2] = {0x80 | reg, val};
   uint8_t in[2];

   spi_transaction_t t = {
       .flags = 0,
       .length = 8 * sizeof(out),
       .tx_buffer = out,
       .rx_buffer = in,
   };

   gpio_set_level(CONFIG_CS_GPIO, 0);
   spi_device_transmit(__spi, &t);
   gpio_set_level(CONFIG_CS_GPIO, 1);
}
/**
 * Read the current value of a register.
 * @param reg The register to read.
 * @return Value of the register.
 */
uint8_t lora_read_reg(uint8_t reg)
{
   ESP_LOGV(TAG, "Read from %#02x register", reg);
   uint8_t out[2] = {reg, 0xff};
   uint8_t in[2];

   spi_transaction_t t = {
       .flags = 0,
       .length = 8 * sizeof(out),
       .tx_buffer = out,
       .rx_buffer = in,
   };

   gpio_set_level(CONFIG_CS_GPIO, 0);
   spi_device_transmit(__spi, &t);
   gpio_set_level(CONFIG_CS_GPIO, 1);
   return in[1];
}
/**
 * Clears the IRQ flags.
 */
void lora_clear_irq(void)
{
   ESP_LOGV(TAG, "Clear all IRQ");
   lora_write_reg(LORA_REG_IRQ_FLAGS, 0xff);
}
/**
 * Sets the LoRa mode.
 *
 * @param mode The LoRa mode.
 */
void lora_set_mode(lora_reg_op_mode_t mode)
{
   ESP_LOGV(TAG, "Set mode num: %i", mode);
   lora_clear_irq();
   lora_write_reg(LORA_REG_OP_MODE, LORA_OP_MODE_LONG_RANGE_MODE | mode);
}
/**
 * Perform physical reset on the Lora chip
 */
void lora_reset(void)
{
   ESP_LOGD(TAG, "Reset module");
   gpio_set_level(CONFIG_RST_GPIO, 0);
   vTaskDelay(pdMS_TO_TICKS(1));
   gpio_set_level(CONFIG_RST_GPIO, 1);
   vTaskDelay(pdMS_TO_TICKS(10));
}
/**
 * Configure explicit header mode.
 * Packet size will be included in the frame.
 */
void lora_explicit_header_mode(void)
{
   lora_write_reg(LORA_REG_MODEM_CONFIG_1, lora_read_reg(LORA_REG_MODEM_CONFIG_1) & 0xfe);
}
/**
 * Configure implicit header mode.
 * All packets will have a predefined size.
 * @param size Size of the packets.
 */
void lora_implicit_header_mode(int size)
{
   lora_write_reg(LORA_REG_MODEM_CONFIG_1, lora_read_reg(LORA_REG_MODEM_CONFIG_1) | 0x01);
   lora_write_reg(LORA_REG_PAYLOAD_LENGTH, size);
}
/**
 * Configure power level for transmission
 * @param level 2-17, from least to most power
 */
void lora_set_tx_power(uint8_t level)
{
   ESP_LOGD(TAG, "Set TX power level: %i", level);
   // RF9x module uses PA_BOOST pin
   if (level < 2)
      level = 2;
   else if (level > 17)
      level = 17;
   lora_write_reg(LORA_REG_PA_CONFIG, LORA_PA_CONFIG_PA_SELECT_PA_BOOST | (level - 2));
}
/**
 * Set carrier frequency.
 * @param frequency Frequency in Hz
 */
void lora_set_frequency(uint64_t frequency)
{
   ESP_LOGD(TAG, "Set frequency to: %lli", frequency);
   uint64_t frf = ((uint64_t)frequency << 19) / 32000000;

   lora_write_reg(LORA_REG_FRF_MSB, (uint8_t)(frf >> 16));
   lora_write_reg(LORA_REG_FRF_MID, (uint8_t)(frf >> 8));
   lora_write_reg(LORA_REG_FRF_LSB, (uint8_t)(frf >> 0));
}
/**
 * Set spreading factor.
 * @param sf 6-12, Spreading factor to use.
 */
void lora_set_spreading_factor(uint8_t sf)
{
   if (sf < 6)
      sf = 6;
   else if (sf > 12)
      sf = 12;

   if (sf == 6)
   {
      lora_write_reg(LORA_REG_DETECTION_OPTIMIZE, 0xc5);
      lora_write_reg(LORA_REG_DETECTION_THRESHOLD, 0x0c);
   }
   else
   {
      lora_write_reg(LORA_REG_DETECTION_OPTIMIZE, 0xc3);
      lora_write_reg(LORA_REG_DETECTION_THRESHOLD, 0x0a);
   }

   lora_write_reg(LORA_REG_MODEM_CONFIG_2, (lora_read_reg(LORA_REG_MODEM_CONFIG_2) & 0x0f) | ((sf << 4) & 0xf0));
}
/**
 * Set bandwidth (bit rate)
 * @param sbw Bandwidth in Hz (up to 500000)
 */
void lora_set_bandwidth(uint64_t sbw)
{
   int bw;

   if (sbw <= 7.8E3)
      bw = 0;
   else if (sbw <= 10.4E3)
      bw = 1;
   else if (sbw <= 15.6E3)
      bw = 2;
   else if (sbw <= 20.8E3)
      bw = 3;
   else if (sbw <= 31.25E3)
      bw = 4;
   else if (sbw <= 41.7E3)
      bw = 5;
   else if (sbw <= 62.5E3)
      bw = 6;
   else if (sbw <= 125E3)
      bw = 7;
   else if (sbw <= 250E3)
      bw = 8;
   else
      bw = 9;
   lora_write_reg(LORA_REG_MODEM_CONFIG_1, (lora_read_reg(LORA_REG_MODEM_CONFIG_1) & 0x0f) | (bw << 4));
}
/**
 * Set coding rate
 * @param denominator 5-8, Denominator for the coding rate 4/x
 */
void lora_set_coding_rate(uint8_t denominator)
{
   if (denominator < 5)
      denominator = 5;
   else if (denominator > 8)
      denominator = 8;

   int cr = denominator - 4;
   lora_write_reg(LORA_REG_MODEM_CONFIG_1, (lora_read_reg(LORA_REG_MODEM_CONFIG_1) & 0xf1) | (cr << 1));
}
/**
 * Sets the preamble length.
 * @param length Preamble length in symbols.
 */
void lora_set_preamble_length(uint16_t length)
{
   ESP_LOGD(TAG, "Set preamble length: %i", length);
   lora_write_reg(LORA_REG_PREAMBLE_MSB, (uint8_t)(length >> 8));
   lora_write_reg(LORA_REG_PREAMBLE_LSB, (uint8_t)(length >> 0));
}
/**
 * Change radio sync word.
 * @param word Sync word to use.
 */
void lora_set_sync_word(uint8_t word)
{
   ESP_LOGI(TAG, "Set Network ID: %#02x", word);
   lora_write_reg(LORA_REG_SYNC_WORD, word);
}
/**
 * Enable appending/verifying packet CRC.
 */
void lora_enable_crc(void)
{
   ESP_LOGD(TAG, "Enable CRC in payload");
   lora_write_reg(LORA_REG_MODEM_CONFIG_2, lora_read_reg(LORA_REG_MODEM_CONFIG_2) | LORA_MODEM_CONFIG2_RX_PAYLOAD_CRC_ON);
}
/**
 * Disable appending/verifying packet CRC.
 */
void lora_disable_crc(void)
{
   lora_write_reg(LORA_REG_MODEM_CONFIG_2, lora_read_reg(LORA_REG_MODEM_CONFIG_2) & LORA_MODEM_CONFIG2_RX_PAYLOAD_CRC_OFF);
}
/**
 * Perform hardware initialization.
 */
esp_err_t lora_init(void)
{
   ESP_LOGI(TAG, "Initialize LoRa module");
   esp_err_t err = ESP_OK;

   /*
    * Configure CPU hardware to communicate with the radio chip
    */
   gpio_pad_select_gpio(CONFIG_RST_GPIO);
   gpio_set_direction(CONFIG_RST_GPIO, GPIO_MODE_OUTPUT);
   gpio_pad_select_gpio(CONFIG_CS_GPIO);
   gpio_set_direction(CONFIG_CS_GPIO, GPIO_MODE_OUTPUT);

   spi_bus_config_t bus = {
       .miso_io_num = CONFIG_MISO_GPIO,
       .mosi_io_num = CONFIG_MOSI_GPIO,
       .sclk_io_num = CONFIG_SCK_GPIO,
       .quadwp_io_num = -1,
       .quadhd_io_num = -1,
       .max_transfer_sz = 0,
   };
   err = spi_bus_initialize(VSPI_HOST, &bus, 0);
   ESP_ERROR_CHECK(err);

   spi_device_interface_config_t dev = {
       .clock_speed_hz = 9000000,
       .mode = 0,
       .spics_io_num = -1,
       .queue_size = 1,
       .flags = 0,
       .pre_cb = NULL,
   };
   err = spi_bus_add_device(VSPI_HOST, &dev, &__spi);
   ESP_ERROR_CHECK(err);

   /*
    * Perform hardware reset.
    */
   lora_reset();
   lora_set_mode(LORA_OP_MODE_SLEEP);
   /*
    * Check version.
    */
   uint8_t i = 0;
   while (i++ < CONFIG_LORA_INIT_TIMEOUT)
   {
      uint8_t version = lora_read_reg(LORA_REG_VERSION);
      if (version == 0x12)
         break;
      vTaskDelay(2);
   }

   if (i >= CONFIG_LORA_INIT_TIMEOUT + 1)
      return ESP_ERR_TIMEOUT; // at the end of the loop above, the max value i can reach is TIMEOUT_RESET + 1

   /*
    * Default configuration.
    */
   lora_write_reg(LORA_REG_FIFO_RX_BASE_ADDR, 0);
   lora_write_reg(LORA_REG_FIFO_TX_BASE_ADDR, 0);
   lora_write_reg(LORA_REG_LNA, lora_read_reg(LORA_REG_LNA) | LORA_LNA_BOOST_HF);
   lora_write_reg(LORA_REG_MODEM_CONFIG_3, LORA_MODEM_CONFIG3_AGC_AUTO_ON);
   lora_set_tx_power(CONFIG_LORA_TX_POWER);
   lora_set_frequency(CONFIG_LORA_FREQ);
   lora_set_preamble_length(CONFIG_LORA_PREAMBLE_LEN);
   lora_set_sync_word(CONFIG_LORA_SYNC_WORD);
   lora_set_spreading_factor(CONFIG_LORA_SPREADING_FACTOR);
   lora_set_coding_rate(CONFIG_LORA_CODING_RATE);
   lora_enable_crc();

   lora_set_mode(LORA_OP_MODE_STDBY);
   return err;
}
/**
 * Sets the LoRa module to transmit mode.
 */
void lora_begin_tx(void)
{
   lora_set_mode(LORA_OP_MODE_STDBY);
   lora_write_reg(LORA_REG_FIFO_ADDR_PTR, 0);
}
/**
 * Send a packet.
 * @param buf Data to be sent
 * @param size Size of data.
 */
esp_err_t lora_write_tx(uint8_t *buf, uint8_t size)
{
   if (size == 0 || (uint16_t)((lora_read_reg(LORA_REG_FIFO_ADDR_PTR) + size)) > 0xff)
      return ESP_ERR_INVALID_SIZE;

   for (int i = 0; i < size; i++)
      lora_write_reg(LORA_REG_FIFO, *buf++);

   return ESP_OK;
}
/**
 * Ends a transmission.
 * @returns ESP_OK if the operation was successful, ESP_FAIL otherwise.
 */
esp_err_t lora_end_tx(void)
{
   uint8_t len = lora_read_reg(LORA_REG_FIFO_ADDR_PTR);
   if (len == 0)
      return ESP_ERR_INVALID_SIZE;

   lora_write_reg(LORA_REG_PAYLOAD_LENGTH, len);

   lora_set_mode(LORA_OP_MODE_TX);
   uint8_t read;
   do
   {
      read = lora_read_reg(LORA_REG_IRQ_FLAGS);
      vTaskDelay(2);
   } while ((read & LORA_IRQ_FLAGS_TX_DONE) == 0);

   ESP_LOGI(TAG, "Transmit payload with length: %i", len);
   lora_write_reg(LORA_REG_IRQ_FLAGS, LORA_IRQ_FLAGS_TX_DONE);

   return ESP_OK;
}
/**
 * Starts the LoRa module in receive mode.
 * @returns ESP_OK if the operation was successful, ESP_FAIL otherwise.
 */
esp_err_t lora_begin_rx(uint8_t *len)
{
   *len = 0;
   uint8_t read;

   lora_set_mode(LORA_OP_MODE_RX_SINGLE);

   while (true)
   {
      read = lora_read_reg(LORA_REG_IRQ_FLAGS);

      if ((read & LORA_IRQ_FLAGS_RX_DONE))
         break;

      if (read & LORA_IRQ_FLAGS_RX_TIMEOUT)
         return ESP_ERR_TIMEOUT;

      vTaskDelay(2);
   }

   if (lora_read_reg(LORA_REG_IRQ_FLAGS) & LORA_IRQ_FLAGS_PAYLOAD_CRC_ERROR)
      return ESP_ERR_INVALID_CRC;

   if (__implicit)
      *len = lora_read_reg(LORA_REG_PAYLOAD_LENGTH);
   else
      *len = lora_read_reg(LORA_REG_RX_NB_BYTES);

   ESP_LOGI(TAG, "Recieved payload with length: %i", *len);
   lora_write_reg(LORA_REG_FIFO_ADDR_PTR, lora_read_reg(LORA_REG_FIFO_RX_CURRENT_ADDR));
   return ESP_OK;
}
/**
 * Reads data from the LoRa module's RX FIFO.
 *
 * @param buf A pointer to the buffer to store the data.
 * @param size The number of bytes to read.
 *
 * @returns ESP_OK if the read was successful, ESP_ERR_INVALID_SIZE if the
 *          size is invalid, or ESP_FAIL if the read failed.
 */
esp_err_t lora_read_rx(uint8_t *buf, uint8_t size)
{
   lora_write_reg(LORA_REG_FIFO_ADDR_PTR, lora_read_reg(LORA_REG_FIFO_RX_CURRENT_ADDR));

   if (size == 0 || (uint16_t)((lora_read_reg(LORA_REG_FIFO_ADDR_PTR) + size)) > 0xff)
      return ESP_ERR_INVALID_SIZE;

   for (int i = 0; i < size; i++)
      *buf++ = lora_read_reg(LORA_REG_FIFO);

   return ESP_OK;
}
/**
 * End of income.
 */
void lora_end_rx(void)
{
   lora_set_mode(LORA_OP_MODE_STDBY);
}
/**
 * Returns non-zero if there is data to read (packet received).
 */
int lora_received(void)
{
   if (lora_read_reg(LORA_REG_IRQ_FLAGS) & LORA_IRQ_FLAGS_RX_DONE)
      return 1;
   return 0;
}
/**
 * Return last packet's RSSI.
 */
int16_t lora_packet_rssi(void)
{
   return (lora_read_reg(LORA_REG_PKT_RSSI_VALUE) - (CONFIG_LORA_FREQ < 868E6 ? 164 : 157));
}
/**
 * Return last packet's SNR (signal to noise ratio).
 */
float lora_packet_snr(void)
{
   return ((int8_t)lora_read_reg(LORA_REG_PKT_SNR_VALUE)) * 0.25;
}
/**
 * Shutdown hardware.
 */
void lora_close(void)
{
   lora_set_mode(LORA_OP_MODE_SLEEP);
   //   close(__spi);  FIXME: end hardware features after lora_close
   //   close(__cs);
   //   close(__rst);
   //   __spi = -1;
   //   __cs = -1;
   //   __rst = -1;
}

void lora_dump_registers(void)
{
   int i;
   printf("00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n");
   for (i = 0; i < 0x40; i++)
   {
      printf("%02X ", lora_read_reg(i));
      if ((i & 0x0f) == 0x0f)
         printf("\n");
   }
   printf("\n");
}
/**
 * Waits for a CAD to be detected.
 */
void lora_waiting_cad(void)
{
   uint8_t read;

   lora_set_mode(LORA_OP_MODE_CAD);
   for (;;)
   {
      read = lora_read_reg(LORA_REG_IRQ_FLAGS);

      if (read & LORA_IRQ_FLAGS_CAD_DONE)
      {
         if (read & LORA_IRQ_FLAGS_CAD_DETECTED)
            break;
         lora_set_mode(LORA_OP_MODE_CAD);
      }

      vTaskDelay(2);
   }
   ESP_LOGD(TAG, "CAD detected");
}
/**
 * Test a CAD to be detected.
 */
bool lora_is_cad_detected(void)
{
   lora_set_mode(LORA_OP_MODE_CAD);

   uint8_t read;

   for (;;)
   {
      read = lora_read_reg(LORA_REG_IRQ_FLAGS);
      if (read & LORA_IRQ_FLAGS_CAD_DONE)
      {
         if (read & LORA_IRQ_FLAGS_CAD_DETECTED)
         {
            ESP_LOGD(TAG, "CAD detected");
            return true;
         }
         return false;
      }
   }
}
/**
 * Starts the LoRa module in receive mode after CAD detection.
 *
 * @returns ESP_OK if the operation was successful, ESP_FAIL otherwise.
 */
esp_err_t lora_waiting_cad_rx(uint8_t *len)
{
   lora_waiting_cad();
   return lora_begin_rx(len);
}