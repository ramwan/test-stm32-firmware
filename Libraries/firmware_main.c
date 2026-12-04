#include "firmware_main.h"

uint8_t reply_size = 0;
uint8_t *msg = NULL;

void loop()
{
	if (plan_buffer.size > 0 || segment_buffer.size > 0)
	{
		state_set_cycle();
		prep_stepper_buffer(state_motion_locked_out());
		st_wake_up();
	}

	reply_size = 0;
	msg = serial_read();
	if (msg == NULL) { return; }

	message_from_bytes(msg);
	switch(read_message.cls)
	{
	case MESSAGE_CLASS_STATUS:
		reply_size = handle_status_message();
		if (msg == NULL) return;
		serial_write((uint8_t*)&message_bytes, reply_size);
		break;
	case MESSAGE_CLASS_ACTION:
		reply_size = handle_action_message();
		if (msg == NULL) return;
		serial_write((uint8_t*)&message_bytes, reply_size);
		break;
	case MESSAGE_CLASS_RESET:
		handle_reset_message();
		break;
	default:
	}
}
