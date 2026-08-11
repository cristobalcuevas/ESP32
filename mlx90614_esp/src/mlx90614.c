#include <math.h>
#include <stdint.h>
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "mlx90614.h"

#define I2C_MASTER_TX_BUF_DISABLE 0 /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE 0 /*!< I2C master doesn't need buffer */
#define WRITE_BIT I2C_MASTER_WRITE  /*!< I2C master write */
#define READ_BIT I2C_MASTER_READ    /*!< I2C master read */
#define ACK_CHECK_EN 0x1            /*!< I2C master will check ack from slave*/
#define ACK_CHECK_DIS 0x0           /*!< I2C master will not check ack from slave */
#define ACK_VAL 0x0                 /*!< I2C ack value */
#define NACK_VAL 0x1                /*!< I2C nack value */

uint8_t sda;
uint8_t scl;
static const char *TAG = "MLX90614";

void MLX90614_SMBusInit(uint8_t sda_gpio, uint8_t scl_gpio, int freq)
{
    sda = sda_gpio;
    scl = scl_gpio;
    i2c_config_t MLX90614_config = {
        .mode = I2C_MODE_MASTER,             /*!< I2C mode */
        .sda_io_num = sda_gpio,              /*!< GPIO number for I2C sda signal */
        .sda_pullup_en = GPIO_PULLUP_ENABLE, /*!< Internal GPIO pull mode for I2C sda signal*/
        .scl_io_num = scl_gpio,              /*!< GPIO number for I2C scl signal */
        .scl_pullup_en = GPIO_PULLUP_ENABLE, /*!< Internal GPIO pull mode for I2C scl signal*/
        .master.clk_speed = freq             /*!< I2C clock frequency for master mode, (no higher than 1MHz for now) */
    };
    i2c_param_config(I2C_NUM_0, &MLX90614_config);
    i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

int MLX90614_SMBusRead(uint8_t slaveAddr, uint8_t reg_addr, uint16_t *data)
{

    uint8_t chip_addr;
    uint8_t data_addr;
    uint8_t pec;
    uint16_t *p;

    p = data;
    chip_addr = (slaveAddr << 1);
    data_addr = reg_addr;
    pec = chip_addr;
    uint8_t recived_data[3] = {0, 0, 0};

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, chip_addr | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, data_addr, ACK_CHECK_EN);
    i2c_master_start(cmd);
    chip_addr = chip_addr | 0x01;
    i2c_master_write_byte(cmd, chip_addr | READ_BIT, ACK_CHECK_EN);
    i2c_master_read(cmd, recived_data, 2, ACK_VAL);
    i2c_master_read_byte(cmd, recived_data + 2, NACK_VAL);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    if (ret == ESP_OK)
    {
        pec = Calculate_PEC(0, pec);
        pec = Calculate_PEC(pec, data_addr);
        pec = Calculate_PEC(pec, chip_addr);
        pec = Calculate_PEC(pec, recived_data[0]);
        pec = Calculate_PEC(pec, recived_data[1]);
    }
    else if (ret == ESP_ERR_TIMEOUT)
    {
        ESP_LOGW(TAG, "Bus is busy");
    }
    else
    {
        ESP_LOGW(TAG, "Read failed");
    }
    if (pec != recived_data[2])
    {
        return -2;
    }

    *p = (uint16_t)recived_data[1] * 256 + (uint16_t)recived_data[0];
    return 0;
}

int MLX90614_SMBusWrite(uint8_t slaveAddr, uint8_t writeAddress, uint16_t data)
{
    uint8_t chip_addr;
    uint8_t send_data[4] = {0, 0, 0, 0};
    static uint16_t dataCheck;
    uint8_t pec;

    chip_addr = (slaveAddr << 1);
    send_data[0] = writeAddress;
    send_data[1] = data & 0x00FF;
    send_data[2] = data >> 8;

    pec = Calculate_PEC(0, chip_addr);
    pec = Calculate_PEC(pec, send_data[0]);
    pec = Calculate_PEC(pec, send_data[1]);
    pec = Calculate_PEC(pec, send_data[2]);

    send_data[3] = pec;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, chip_addr | WRITE_BIT, ACK_CHECK_EN);
    for (int i = 0; i < 3; i++)
    {
        i2c_master_write_byte(cmd, send_data[i], ACK_CHECK_EN);
    }
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Write OK");
    }
    else if (ret == ESP_ERR_TIMEOUT)
    {
        ESP_LOGW(TAG, "Bus is busy");
    }
    else
    {
        ESP_LOGW(TAG, "Write Failed");
    }

    MLX90614_SMBusRead(slaveAddr, writeAddress, &dataCheck);

    if (dataCheck != data)
    {
        return -3;
    }

    return 0;
}

int MLX90614_SendCommand(uint8_t slaveAddr, uint8_t command)
{
    uint8_t chip_addr;
    int ack = 0;
    uint8_t send_data[2] = {0, 0};
    uint8_t pec;

    if (command != 0x60 && command != 0x61)
    {
        return -5;
    }

    chip_addr = (slaveAddr << 1);
    send_data[0] = command;

    pec = Calculate_PEC(0, chip_addr);
    pec = Calculate_PEC(pec, send_data[0]);

    send_data[1] = pec;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, chip_addr | WRITE_BIT, ACK_CHECK_EN);
    for (int i = 0; i < 2; i++)
    {
        i2c_master_write_byte(cmd, send_data[i], ACK_CHECK_EN);
    }
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Write OK");
    }
    else if (ret == ESP_ERR_TIMEOUT)
    {
        ESP_LOGW(TAG, "Bus is busy");
    }
    else
    {
        ESP_LOGW(TAG, "Write Failed");
    }

    return 0;
}

uint8_t Calculate_PEC(uint8_t initPEC, uint8_t newData)
{
    uint8_t data;
    uint8_t bitCheck;

    data = initPEC ^ newData;

    for (int i = 0; i < 8; i++)
    {
        bitCheck = data & 0x80;
        data = data << 1;

        if (bitCheck != 0)
        {
            data = data ^ 0x07;
        }
    }
    return data;
}

int MLX90614_DumpEE(uint8_t slaveAddr, uint16_t *eeData)
{
    int error = 0;
    char address = 0x20;
    uint16_t *p = eeData;

    while (address < 0x40 && error == 0)
    {
        error = MLX90614_SMBusRead(slaveAddr, address, p);
        address = address + 1;
        p = p + 1;
    }

    return error;
}

int MLX90614_GetTa(uint8_t slaveAddr, float *ta)
{
    int error = 0;
    uint16_t data = 0;

    error = MLX90614_SMBusRead(slaveAddr, 0x06, &data);

    if (data > 0x7FFF)
    {
        return -4;
    }

    *ta = (float)data * 0.02f - 273.15;

    return error;
}

int MLX90614_GetTo(uint8_t slaveAddr, float *to)
{
    int error = 0;
    uint16_t data = 0;

    error = MLX90614_SMBusRead(slaveAddr, 0x07, &data);

    if (data > 0x7FFF)
    {
        return -4;
    }

    if (error == 0)
    {
        *to = (float)data * 0.02f - 273.15;
    }

    return error;
}

int MLX90614_GetTo2(uint8_t slaveAddr, float *to2)
{
    int error = 0;
    uint16_t data = 0;

    error = MLX90614_SMBusRead(slaveAddr, 0x08, &data);

    if (data > 0x7FFF)
    {
        return -4;
    }

    if (error == 0)
    {
        *to2 = (float)data * 0.02 - 273.15;
    }

    return error;
}

int MLX90614_GetIRdata1(uint8_t slaveAddr, uint16_t *ir1)
{
    int error = 0;
    uint16_t data = 0;

    error = MLX90614_SMBusRead(slaveAddr, 0x04, &data);

    if (error == 0)
    {
        *ir1 = data;
    }

    return error;
}

int MLX90614_GetIRdata2(uint8_t slaveAddr, uint16_t *ir2)
{
    int error = 0;
    uint16_t data = 0;

    error = MLX90614_SMBusRead(slaveAddr, 0x05, &data);

    if (error == 0)
    {
        *ir2 = data;
    }

    return error;
}

int MLX90614_GetEmissivity(uint8_t slaveAddr, float *emissivity)
{
    int error = 0;
    uint16_t data = 0;
    error = MLX90614_SMBusRead(slaveAddr, 0x24, &data);

    *emissivity = (float)data / 0xFFFF;
    return error;
}

int MLX90614_SetEmissivity(uint8_t slaveAddr, float value)
{
    int error = 0;
    uint16_t data;
    uint16_t curE;
    uint16_t newE = 0;
    float temp = 0;

    if (value > 1.0 || value < 0.05)
    {
        return -6;
    }

    temp = value * 65535 + 0.5;
    newE = temp;

    error = MLX90614_SMBusRead(slaveAddr, 0x24, &curE);

    if (error == 0)
    {
        error = MLX90614_SMBusRead(slaveAddr, 0x2F, &data);

        if (error == 0)
        {
            temp = curE * data;
            temp = temp / newE + 0.5;
            data = temp;

            if (data > 0x7FFF)
            {
                return -6;
            }

            error = MLX90614_SendCommand(slaveAddr, 0x60);

            if (error == 0)
            {
                error = MLX90614_SMBusWrite(slaveAddr, 0x24, 0x0000);

                if (error == 0)
                {
                    error = MLX90614_SMBusWrite(slaveAddr, 0x24, newE);

                    if (error == 0)
                    {
                        error = MLX90614_SMBusWrite(slaveAddr, 0x2F, 0x0000);
                        if (error == 0)
                        {
                            error = MLX90614_SMBusWrite(slaveAddr, 0x2F, data);

                            if (error == 0)
                            {
                                error = MLX90614_SendCommand(slaveAddr, 0x61);
                            }
                        }
                    }
                }
            }
        }
    }

    return error;
}

int MLX90614_GetFIR(uint8_t slaveAddr, uint8_t *fir)
{
    int error = 0;
    uint16_t data = 0;
    error = MLX90614_SMBusRead(slaveAddr, 0x25, &data);

    data = data >> 8;
    data = data & 0x0007;

    *fir = data;

    return error;
}

int MLX90614_SetFIR(uint8_t slaveAddr, uint8_t value)
{
    int error = 0;
    uint16_t data = 0;
    uint16_t val = value & 0x0007;

    error = MLX90614_SMBusRead(slaveAddr, 0x25, &data);

    if (error == 0 && val > 0x0003)
    {
        val = val << 8;
        data = data & 0xF8FF;
        data = data + val;
        error = MLX90614_SMBusWrite(slaveAddr, 0x25, 0);
        if (error == 0)
        {
            error = MLX90614_SMBusWrite(slaveAddr, 0x25, data);
        }
    }

    return error;
}

int MLX90614_GetIIR(uint8_t slaveAddr, uint8_t *iir)
{
    int error = 0;
    uint16_t data = 0;
    error = MLX90614_SMBusRead(slaveAddr, 0x25, &data);

    data = data & 0x0007;

    *iir = data;

    return error;
}

int MLX90614_SetIIR(uint8_t slaveAddr, uint8_t value)
{
    int error = 0;
    uint16_t data = 0;
    uint8_t val = value & 0x0007;

    error = MLX90614_SMBusRead(slaveAddr, 0x25, &data);

    if (error == 0)
    {
        data = data & 0xFFF8;
        data = data + val;
        error = MLX90614_SMBusWrite(slaveAddr, 0x25, 0);
        if (error == 0)
        {
            error = MLX90614_SMBusWrite(slaveAddr, 0x25, data);
        }
    }

    return error;
}

float MLX90614_TemperatureInFahrenheit(float temperature)
{
    return temperature * 1.8f + 32.0;
}

int16_t MLX90614_ConvertIRdata(uint16_t ir)
{
    int16_t ir2c = ir;

    if (ir > 0x7FFF)
    {
        ir2c = 0x8000 - ir2c;
    }

    return ir2c;
}
