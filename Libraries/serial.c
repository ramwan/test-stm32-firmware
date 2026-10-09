#include "serial.h"

UART_HandleTypeDef *_huart;

bool write_completed = true;
uint8_t write_buf[MESSAGE_MAX_SIZE] = {0};

bool read_completed = false;
uint8_t read_buf[MESSAGE_MAX_SIZE] = {0};
uint8_t display_buf[MESSAGE_MAX_SIZE] = {0};

void serial_init(UART_HandleTypeDef *huart)
{
	_huart = huart;
	HAL_UARTEx_ReceiveToIdle_IT(huart, read_buf, MESSAGE_MAX_SIZE);
}

uint8_t *serial_read()
{
	if (!read_completed) return NULL;
	read_completed = false;
	return display_buf;
}

void serial_write(uint8_t *b, uint8_t len)
{
	// HAL_UART_Transmit_IT checks internally whether the previous write was completed,
	// but we can use this in the future to see if we're missing sends.
	if (!write_completed) return;

	memset(write_buf, 0, MESSAGE_MAX_SIZE);
	write_buf[0] = len;
	memcpy(&write_buf[1], b, len);

	HAL_UART_Transmit_IT(_huart, write_buf, len+1);
	write_completed = false;
}

/* This function will get called every half buffer as well as when the UART receiver
 * detects that the transmitter is idle. In the case of the buffer half filled call, the offset will
 * be the same as the previous call.
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
	memcpy(display_buf, read_buf, size);
	read_completed = true;
	memset(read_buf, 0, MESSAGE_MAX_SIZE);

	// Re-arm
	HAL_UARTEx_ReceiveToIdle_IT(huart, read_buf, MESSAGE_MAX_SIZE);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	__NOP();
}

 void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
 {
	 write_completed = true;
 }
