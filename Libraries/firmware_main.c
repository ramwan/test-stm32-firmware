#include "firmware_main.h"

void loop(UART_HandleTypeDef *huart2)
{
	message_from_bytes();
	uint8_t b[MESSAGE_MAX_SIZE];
	bytes_from_message(b);

	serial_init(huart2);
	serial_read();
	serial_write(b, MESSAGE_MAX_SIZE);
	// HAL_TIM_PWM_Start(htim, Channel)
}
