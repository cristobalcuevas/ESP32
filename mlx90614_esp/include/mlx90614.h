#ifndef _MLX614_H_
#define _MLX614_H_

void MLX90614_SMBusInit(uint8_t sda_gpio, uint8_t scl_gpio, int freq);
int MLX90614_SMBusRead(uint8_t slaveAddr, uint8_t readAddress, uint16_t *data);
int MLX90614_SMBusWrite(uint8_t slaveAddr, uint8_t writeAddress, uint16_t data);
int MLX90614_SendCommand(uint8_t slaveAddr, uint8_t command);
uint8_t Calculate_PEC(uint8_t, uint8_t);
int MLX90614_DumpEE(uint8_t slaveAddr, uint16_t *eeData);
int MLX90614_GetTa(uint8_t slaveAddr, float *ta);
int MLX90614_GetTo(uint8_t slaveAddr, float *to);
int MLX90614_GetTo2(uint8_t slaveAddr, float *to2);
int MLX90614_GetIRdata1(uint8_t slaveAddr, uint16_t *ir1);
int MLX90614_GetIRdata2(uint8_t slaveAddr, uint16_t *ir2);
int MLX90614_GetEmissivity(uint8_t slaveAddr, float *emissivity);
int MLX90614_SetEmissivity(uint8_t slaveAddr, float value);
int MLX90614_GetFIR(uint8_t slaveAddr, uint8_t *fir);
int MLX90614_SetFIR(uint8_t slaveAddr, uint8_t value);
int MLX90614_GetIIR(uint8_t slaveAddr, uint8_t *iir);
int MLX90614_SetIIR(uint8_t slaveAddr, uint8_t value);
float MLX90614_TemperatureInFahrenheit(float temperature);
int16_t MLX90614_ConvertIRdata(uint16_t ir);

#endif // _MLX614_H_