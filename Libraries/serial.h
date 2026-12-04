#ifndef SERIAL_H_
#define SERIAL_H_

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <stm32f3xx_hal.h>

#include "settings.h"

/*
USART_ISR
- bit TC
- bit RXNE

USART_ICR
- bit TCCF

USART_RDR
USART_TDR

DMA_IFCR
- CGIF6
*/

extern uint8_t write_buf[MESSAGE_MAX_SIZE];

extern bool read_completed;
extern uint8_t read_buf[MESSAGE_MAX_SIZE];
extern uint8_t display_buf[MESSAGE_MAX_SIZE];

void serial_init(UART_HandleTypeDef *huart);
// If a message arrived and wasn't handled before the next one comes in, the previous message will
// be overwritten.
// Returns a pointer to the buffer to be read.
uint8_t *serial_read();
// Only one message can be buffered at a time. If multiple messages are trying to be sent at once, the first
// one that arrives will win and the rest will be silently dropped.
void serial_write(uint8_t *b, uint8_t len);

#endif // SERIAL_H_
