#include "protocol.h"

message_t read_message;
uint8_t message_bytes[MESSAGE_MAX_SIZE];
action_msg_return_t action_ret;

Msg_Ping                  msg_ping =                 { .header = MESSAGE_TYPE_PING };
Msg_Ping_Reply            msg_ping_reply =           { .header = MESSAGE_TYPE_PING_REPLY };
Msg_Gcode_Line            msg_gcode_line =           { .header = MESSAGE_TYPE_GCODE_LINE };
Msg_Gcode_Line_Reply      msg_gcode_line_reply =     { .header = MESSAGE_TYPE_GCODE_LINE_REPLY };
Msg_Gcode_Capacity        msg_gcode_capacity =       { .header = MESSAGE_TYPE_GCODE_CAPACITY };
Msg_Gcode_Capacity_Reply  msg_gcode_capacity_reply = { .header = MESSAGE_TYPE_GCODE_CAPACITY_REPLY };
Msg_Position              msg_position =             { .header = MESSAGE_TYPE_POSITION };
Msg_Position_Reply        msg_position_reply =       { .header = MESSAGE_TYPE_POSITION_REPLY };
Msg_Endstop_Status        msg_endstop_status =       { .header = MESSAGE_TYPE_ENDSTOP_STATUS };
Msg_Endstop_Status_Reply  msg_endstop_status_reply = { .header = MESSAGE_TYPE_ENDSTOP_STATUS_REPLY };
Msg_Reset                 msg_reset =                { .header = MESSAGE_TYPE_RESET };
Msg_Statistics            msg_statistics =           { .header = MESSAGE_TYPE_STATISTICS };
Msg_Statistics_Reply      msg_statistics_reply =     { .header = MESSAGE_TYPE_STATISTICS_REPLY };

void message_from_bytes(uint8_t *bytes)
{
	read_message.header = bytes[MESSAGE_SIZE_BYTES];
	read_message.buf = &bytes[MESSAGE_BUF_START_IDX];

	switch (read_message.header)
	{
	case MESSAGE_TYPE_PING: case MESSAGE_TYPE_GCODE_CAPACITY:
	case MESSAGE_TYPE_POSITION: case MESSAGE_TYPE_ENDSTOP_STATUS:
	case MESSAGE_TYPE_STATISTICS:
		read_message.cls = MESSAGE_CLASS_STATUS;
		break;
	case MESSAGE_TYPE_GCODE_LINE:
		read_message.cls = MESSAGE_CLASS_ACTION;
		break;
	case MESSAGE_TYPE_RESET:
		read_message.cls = MESSAGE_CLASS_RESET;
		break;
	default:
		read_message.cls = MESSAGE_CLASS_UNKNOWN;
	}
}

uint8_t bytes_from_message(uint8_t *m)
{
	memset(message_bytes, 0, MESSAGE_MAX_SIZE);
	uint8_t mtype = m[0];
	if (mtype >= MESSAGE_TYPE_TOP) return 0;

	switch (mtype)
	{
	case MESSAGE_TYPE_PING_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Ping_Reply));
		return sizeof(Msg_Ping_Reply);
	case MESSAGE_TYPE_GCODE_LINE_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Gcode_Line_Reply));
		return sizeof(Msg_Gcode_Line_Reply);
	case MESSAGE_TYPE_GCODE_CAPACITY_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Gcode_Capacity_Reply));
		return sizeof(Msg_Gcode_Capacity_Reply);
	case MESSAGE_TYPE_POSITION_REPLY:
		message_bytes[0] = m[0];
		memcpy(&message_bytes[1], &((Msg_Position_Reply*)m)->x, sizeof(float));
		memcpy(&message_bytes[5], &((Msg_Position_Reply*)m)->y, sizeof(float));
		memcpy(&message_bytes[9], &((Msg_Position_Reply*)m)->z, sizeof(float));
		memcpy(&message_bytes[13], &((Msg_Position_Reply*)m)->r, sizeof(float));
		return MSG_POSITION_REPLY_SIZE;
	case MESSAGE_TYPE_ENDSTOP_STATUS_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Endstop_Status_Reply));
		return sizeof(Msg_Endstop_Status_Reply);
	case MESSAGE_TYPE_STATISTICS_REPLY:
		message_bytes[0] = m[0];
		memcpy(&message_bytes[1], &((Msg_Statistics_Reply*)m)->gcode_parser_average_cycles, sizeof(float));
		memcpy(&message_bytes[5], &((Msg_Statistics_Reply*)m)->gcode_parser_max_cycles, sizeof(uint32_t));
		memcpy(&message_bytes[9], &((Msg_Statistics_Reply*)m)->gcode_call_count, sizeof(uint32_t));
		return MSG_STATISTICS_REPLY_SIZE;
	}

	return 0;
}

uint8_t handle_status_message()
{
	switch (read_message.header)
	{
	case MESSAGE_TYPE_PING:
		return bytes_from_message((uint8_t*)&msg_ping_reply);
	case MESSAGE_TYPE_GCODE_CAPACITY:
		msg_gcode_capacity_reply.capacity = PLAN_BLOCK_BUFFER_SIZE - plan_buffer.size;
		return bytes_from_message((uint8_t*)&msg_gcode_capacity_reply);
	case MESSAGE_TYPE_POSITION:
		msg_position_reply.x = state.position_steps[X_AXIS];
		msg_position_reply.y = state.position_steps[Y_AXIS];
		msg_position_reply.z = state.position_steps[Z_AXIS];
		msg_position_reply.r = state.r;
		return bytes_from_message((uint8_t*)&msg_position_reply);
	case MESSAGE_TYPE_ENDSTOP_STATUS:
		return bytes_from_message((uint8_t*)&msg_endstop_status_reply);
	case MESSAGE_TYPE_STATISTICS:
		msg_statistics_reply.gcode_parser_average_cycles = gc_stats.average_call_cycles;
		msg_statistics_reply.gcode_parser_max_cycles = gc_stats.max_call_cycles;
		msg_statistics_reply.gcode_call_count = gc_stats.call_count;
		return bytes_from_message((uint8_t*)&msg_statistics_reply);
	}
	return 0;
}

uint8_t handle_action_message()
{
	memset(&action_ret, 0, sizeof(action_ret));

	switch (read_message.header)
	{
	case MESSAGE_TYPE_GCODE_LINE:
		action_ret.gcode_ret = gc_parse_line_timed((char*)read_message.buf);
		msg_gcode_line_reply.status = action_ret.gcode_ret;

		plan_buffer_line_timed(gc_state.position, gc_state.f, gc_state.modal.motion == MOTION_MODE_SEEK);
		if (planner_recalculate())
		{
			st_update_plan_block_parameters();
		}

		return bytes_from_message((uint8_t*)&msg_gcode_line_reply);
	}
	return 0;
}

void handle_reset_message()
{
	__disable_irq();
	NVIC_SystemReset();
	for(;;) {}
}
