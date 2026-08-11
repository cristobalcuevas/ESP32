#include "axp192.h"

#define TAG "AXP192"
#define I2C_AXP192 0x34
#define SDA_AXP192 21
#define SCL_AXP192 22

void axp192_i2c_master_init(void)
{
  i2c_config_t i2c_config = {
      .mode = I2C_MODE_MASTER,
      .sda_io_num = SDA_AXP192,
      .scl_io_num = SCL_AXP192,
      .sda_pullup_en = GPIO_PULLUP_ENABLE,
      .scl_pullup_en = GPIO_PULLUP_ENABLE,
      .master.clk_speed = 1000000};
  ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &i2c_config));
  ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0));
}
void axp192_i2c_master_delete(void)
{
  ESP_ERROR_CHECK(i2c_driver_delete(I2C_NUM_0));
}
uint8_t i2c_read(uint8_t reg)
{
  uint8_t data[1];
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (I2C_AXP192 << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, reg, true);
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (I2C_AXP192 << 1) | I2C_MASTER_READ, true);
  i2c_master_read_byte(cmd, data, I2C_MASTER_LAST_NACK);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(10));
  i2c_cmd_link_delete(cmd);
  return data[0];
}
void i2c_write(uint8_t reg, uint8_t data)
{
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (I2C_AXP192 << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, reg, true);
  i2c_master_write_byte(cmd, data, true);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(10));
  i2c_cmd_link_delete(cmd);
}
void axp192_write_register_1bit(uint8_t register_adrdress, uint8_t bit, uint8_t value)
{
  uint8_t result = i2c_read(register_adrdress);

  if (value == 0)
  {
    result &= ~(1 << bit);
  }
  else if (value == 1)
  {
    result |= (1 << bit);
  }
  i2c_write(register_adrdress, result);
}
uint8_t axp192_read_register_1bit(uint8_t register_adrdress, uint8_t bit)
{
  uint8_t result = i2c_read(register_adrdress);
  return ((result >> bit) & 0x01);
}
void axp192_power_on(void)
{
  axp192_set_dcdc1_state(axp192_on);
  axp192_set_dcdc1_voltage(3600);
  ESP_LOGI(TAG, "DCDC1: %d", axp192_get_dcdc1_voltage());
  ESP_LOGI(TAG, "Battery Voltage: %d", axp192_get_battery_voltage());
  ESP_LOGI(TAG, "Battery Charge Current: %d", axp192_get_battery_charge_current());
  ESP_LOGI(TAG, "Battery Discharge Current: %d", axp192_get_battery_discharge_current());

  // Set LDO2 and LDO3 to 3.0V
  i2c_write(AXP192_LDO23_VOLTAGE, 0xcc);
  ESP_LOGI(TAG, "data(0x28)=%d", i2c_read(AXP192_LDO23_VOLTAGE));

  // Set ADC sample rate to 200hz
  i2c_write(AXP192_ADC_RATE_TS_PIN, 0xF2);
  uint8_t data = i2c_read(AXP192_ADC_RATE_TS_PIN);
  ESP_LOGI(TAG, "data(0x84)=%d", data);

  // Set ADC to All Enable
  i2c_write(AXP192_ADC_ENABLE_1, 0xff);
  data = i2c_read(AXP192_ADC_ENABLE_1);
  ESP_LOGI(TAG, "data(0x82)=%d", data);

  // Bat charge voltage to 4.2, Current 100MA
  i2c_write(AXP192_CHARGE_CONTROL_1, 0xc0);
  data = i2c_read(AXP192_CHARGE_CONTROL_1);
  ESP_LOGI(TAG, "data(0x33)=%d", data);

  // 128ms power on, 4s power off
  i2c_write(AXP192_PEK, 0x1C);

  // Set RTC voltage to 3.3V
  i2c_write(AXP192_GPIO0_LDOIO0_VOLTAGE, 0xF0);

  // Set GPIO0 to LDO
  i2c_write(AXP192_GPIO0_CONTROL, 0x02);

  // Disable vbus hold limit
  i2c_write(AXP192_VBUS_IPSOUT_CHANNEL, 0x80);

  // Set temperature protection
  i2c_write(AXP192_BATTERY_CHARGE_HIGH_TEMP, 0xfc);

  axp192_set_battery_charge(axp192_on);

  // Enable bat detection
  i2c_write(AXP192_SHUTDOWN_BATTERY_CHGLED_CONTROL, 0x46);

  // Set Power off voltage 3.0v
  data = i2c_read(AXP192_SHUTDOWN_VOLTAGE);
  ESP_LOGI(TAG, "data(0x31)=%d", data);
  data = (data & 0xF8) | (1 << 2);
  ESP_LOGI(TAG, "data(0x31)=%d", data);
  i2c_write(0x31, data);
}
// Enable Coulomb Counter
void axp192_enable_coulomb_counter(void)
{
  i2c_write(0xB8, 0x80);
}
// Disable Coulomb Counter
void axp192_disable_coulomb_counter(void)
{
  i2c_write(0xB8, 0x00);
}
// Stop Coulomb Counter
void axp192_stop_coulomb_counter(void)
{
  i2c_write(0xB8, 0xC0);
}
// Clear Coulomb Counter
void axp192_clear_coulomb_counter(void)
{
  i2c_write(0xB8, 0xA0);
}
void axp192_set_ldo2_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 2, state);
}
void axp192_set_ldo3_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 3, state);
}
void axp192_set_dcdc1_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 0, state);
}
void axp192_set_dcdc2_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 4, state);
}
void axp192_set_dcdc3_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 1, state);
}
void axp192_set_exten_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_DCDC13_LDO23_CONTROL, 6, state);
}
void axp192_set_ldo2_voltage(uint16_t millivolts)
{
  if (millivolts < 1800)
  {
    ESP_LOGE(__FUNCTION__, "Tension bajo el voltaje minimo");
  }
  else if (millivolts > 3300)
  {
    ESP_LOGE(__FUNCTION__, "Tension sobre el voltaje maximo");
  }
  else
  {
    uint8_t register_value = i2c_read(AXP192_LDO23_VOLTAGE);
    millivolts = ((millivolts - 1800) / 100) << 4;
    register_value |= millivolts;
    i2c_write(AXP192_LDO23_VOLTAGE, register_value);
  }
}
void axp192_set_ldo3_voltage(uint16_t millivolts)
{
  if (millivolts < 1800)
  {
    ESP_LOGE(__FUNCTION__, "Tension bajo el voltaje minimo");
  }
  else if (millivolts > 3300)
  {
    ESP_LOGE(__FUNCTION__, "Tension sobre el voltaje maximo");
  }
  else
  {
    uint8_t register_value = i2c_read(AXP192_LDO23_VOLTAGE);
    millivolts = ((millivolts - 1800) / 100);
    register_value |= millivolts;
    i2c_write(AXP192_LDO23_VOLTAGE, register_value);
  }
}
void axp192_set_dcdc1_voltage(uint16_t millivolts)
{
  if (millivolts < 700)
  {
    ESP_LOGE(__FUNCTION__, "Tension bajo el voltaje minimo");
  }
  else if (millivolts > 3500)
  {
    ESP_LOGE(__FUNCTION__, "Tension sobre el voltaje maximo");
  }
  else
  {
    millivolts = (millivolts - 700) / 25;
    i2c_write(AXP192_DCDC1_VOLTAGE, (uint8_t)millivolts);
  }
}
void axp192_set_dcdc2_voltage(uint16_t millivolts)
{
  if (millivolts < 700)
  {
    ESP_LOGE(__FUNCTION__, "Tension bajo el voltaje minimo");
  }
  else if (millivolts > 2275)
  {
    ESP_LOGE(__FUNCTION__, "Tension sobre el voltaje maximo");
  }
  else
  {
    millivolts = (millivolts - 700) / 25;
    i2c_write(AXP192_DCDC2_VOLTAGE, (uint8_t)millivolts);
  }
}
void axp192_set_dcdc3_voltage(uint16_t millivolts)
{
  if (millivolts < 700)
  {
    ESP_LOGE(__FUNCTION__, "Tension bajo el voltaje minimo");
  }
  else if (millivolts > 3500)
  {
    ESP_LOGE(__FUNCTION__, "Tension sobre el voltaje maximo");
  }
  else
  {
    millivolts = (millivolts - 700) / 25;
    i2c_write(AXP192_DCDC3_VOLTAGE, (uint8_t)millivolts);
  }
}
uint16_t axp192_get_ldo2_voltage(void)
{
    uint16_t voltage = 1800 + ((i2c_read(AXP192_LDO23_VOLTAGE) >> 4) * 100);
    return voltage;
}
uint16_t axp192_get_ldo3_voltage(void)
{
    uint16_t voltage = 1800 + (i2c_read(AXP192_LDO23_VOLTAGE) * 100);
    return voltage;
}
uint16_t axp192_get_dcdc1_voltage(void)
{
  uint16_t voltage = 700 + (i2c_read(AXP192_DCDC1_VOLTAGE) * 25);
  return voltage;
}
uint16_t axp192_get_dcdc2_voltage(void)
{
  uint16_t voltage = 700 + (i2c_read(AXP192_DCDC2_VOLTAGE) * 25);
  return voltage;
}
uint16_t axp192_get_dcdc3_voltage(void)
{
  uint16_t voltage = 700 + (i2c_read(AXP192_DCDC2_VOLTAGE) * 25);
  return voltage;
}
uint16_t axp192_get_battery_voltage(void)
{
  uint16_t result = (((uint16_t)i2c_read(AXP192_BATTERY_VOLTAGE_8)) << 4) | (i2c_read(AXP192_BATTERY_VOLTAGE_4) & 0x0F);
  /* Calculate physical value based on a resolution of 1.1mV per digit */
  result *= 11;
  result /= 10;
  return result;
}
uint16_t axp192_get_battery_charge_current(void)
{
  uint16_t result = (((uint16_t)i2c_read(AXP192_CHARGE_CURRENT_8)) << 5) | (i2c_read(AXP192_CHARGE_CURRENT_5) & 0x1F);
  /* Calculate physical value based on a resolution of 0.5mA per digit */
  return result /= 2;
}
uint16_t axp192_get_battery_discharge_current(void)
{
  uint16_t result = (((uint16_t)i2c_read(AXP192_DISCHARGE_CURRENT_8)) << 5) | (i2c_read(AXP192_DISCHARGE_CURRENT_5) & 0x1F);
  /* Calculate physical value based on a resolution of 0.5mA per digit */
  return result /= 2;
}
void axp192_shutdown(uint8_t value)
{
  axp192_write_register_1bit(AXP192_SHUTDOWN_BATTERY_CHGLED_CONTROL, 7, value);
}
uint8_t axp192_get_charge_function_state(void)
{
  return axp192_read_register_1bit(AXP192_CHARGE_CONTROL_1, 7);
}
uint8_t axp192_get_battery_direction(void)
{
  return axp192_read_register_1bit(AXP192_POWER_STATUS, 2);
}
uint8_t axp192_get_power_mode(void)
{
  return axp192_read_register_1bit(AXP192_CHARGE_STATUS, 1);
}
void axp192_EXTEN_switch_control(uint8_t value)
{
  axp192_write_register_1bit(AXP192_CHARGE_STATUS, 1, value);
}
void axp192_set_battery_charge(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_BATTERY_CHARGE_CONTROL, 7, state);
}
void axp192_set_coulomb_switch_control_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_COULOMB_COUNTER_CONTROL, 7, state);
}
void axp192_set_pwron_wakeup_function_state(Axp192_StateType state)
{
  axp192_write_register_1bit(AXP192_SHUTDOWN_VOLTAGE, 3, state);
}
uint8_t axp192_get_pwron_wakeup_function_state()
{
  return axp192_read_register_1bit(AXP192_SHUTDOWN_VOLTAGE, 3);
}
void axp192_set_adc_state(Axp192_AdcType adc, Axp192_StateType state)
{
  switch (adc)
  {
  case Axp192_BatteryVoltageAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 7, state);
    break;
  case Axp192_BatteryCurrentAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 6, state);
    break;
  case Axp192_AcInVoltageAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 5, state);
    break;
  case Axp192_AcInCurrentAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 4, state);
    break;
  case Axp192_VbusVoltageAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 3, state);
    break;
  case Axp192_VbusCurrentAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 2, state);
    break;
  case Axp192_ApsVoltageAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 1, state);
    break;
  case Axp192_TsPinAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_1, 0, state);
    break;
  case Axp192_InternalTemperatureMonitoringAdc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_2, 7, state);
    break;
  case Axp192_Gpio0Adc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_2, 3, state);
    break;
  case Axp192_Gpio1Adc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_2, 2, state);
    break;
  case Axp192_Gpio2Adc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_2, 1, state);
    break;
  case Axp192_Gpio3Adc:
    axp192_write_register_1bit(AXP192_ADC_ENABLE_2, 0, state);
    break;

  default:
    ESP_LOGE(__FUNCTION__, "Value of parameter \"adc\" out of range");
    break;
  }
}