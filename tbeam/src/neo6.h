#ifndef NEO6_NEO6_H_
#define NEO6_NEO6_H_

#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <stdlib.h>

#define ECHO_TEST_TXD (12)
#define ECHO_TEST_RXD (34)

#define BUF_SIZE (1024)
#define UART_NUM0 UART_NUM_0
#define UART_NUM1 UART_NUM_1

void uart_init(void);

#endif /* NEO6_NEO6_H_ */