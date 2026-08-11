# Descripción
Proyecto para conectar nodos (Heltec Wireless Stick basado en ESP32-D0 y SX1276) a The Things Network y enviar distintos tipos de mediciones.

Basado en el componente ttn-esp32 [ttn-esp32](https://github.com/manuelbl/ttn-esp32) de manuelbl


## Notas

En platformio ejecutar `pio run -t menuconfig` para abrir la configuración de la placa. En este menu ir a la opción `Serial flasher config` y luego en el menu `Flash SPI speed` seleccionar la velocidad de SPI que corresponde a su modelo de placa, de otro modo esta configurado por defecto 40 MHz y si no es compatible dara error.

Problemas con leer mas de un canal de la misma unidad de un adc en modo one shot