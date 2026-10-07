#include "firmware_main.h"

void loop(UART_HandleTypeDef *huart2)
{
	uint8_t reply_size = 0;
	uint8_t *msg = serial_read();
	if (msg == NULL) { return; }

	message_from_bytes(msg);
	switch(read_message.cls)
	{
	case MESSAGE_CLASS_STATUS:
		reply_size = handle_status_message();
		if (msg == NULL) return;
		serial_write((uint8_t*)&message_bytes, reply_size);
	case MESSAGE_CLASS_ACTION:
		// TODO
	case MESSAGE_CLASS_RESET:
		handle_reset_message();
	default:
	}
	// NVIC_SystemReset();
	// serial_write(b, MESSAGE_MAX_SIZE);
	// HAL_TIM_PWM_Start(htim, Channel)
}
