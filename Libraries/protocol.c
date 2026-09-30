#include "protocol.h"

message_t message;
uint8_t message_bytes[MESSAGE_MAX_SIZE];

Msg_Ping                 msg_ping =                 { .header = MESSAGE_TYPE_PING };
Msg_Ping_Reply           msg_ping_reply =           { .header = MESSAGE_TYPE_PING_REPLY };
Msg_Gcode_Line           msg_gcode_line =           { .header = MESSAGE_TYPE_GCODE_LINE };
Msg_Gcode_Line_Reply     msg_gcode_line_reply =     { .header = MESSAGE_TYPE_GCODE_LINE_REPLY };
Msg_Gcode_Capacity       msg_gcode_capacity =       { .header = MESSAGE_TYPE_GCODE_CAPACITY };
Msg_Gcode_Capacity_Reply msg_gcode_capacity_reply = { .header = MESSAGE_TYPE_GCODE_CAPACITY_REPLY };
Msg_Position             msg_position =             { .header = MESSAGE_TYPE_POSITION };
Msg_Position_Reply       msg_position_reply =       { .header = MESSAGE_TYPE_POSITION_REPLY };
Msg_Endstop              msg_endstop =              { .header = MESSAGE_TYPE_ENDSTOP };
Msg_Endstop_Reply        msg_endstop_reply =        { .header = MESSAGE_TYPE_ENDSTOP_REPLY };

void message_from_bytes()
{
	message.header = message_bytes[MESSAGE_HEADER_SIZE];
	message.buf = &message_bytes[MESSAGE_HEADER_SIZE];

	switch (message.header)
	{
	case MESSAGE_TYPE_PING: case MESSAGE_TYPE_GCODE_CAPACITY:
	case MESSAGE_TYPE_POSITION: case MESSAGE_TYPE_ENDSTOP:
		message.cls = MESSAGE_CLASS_STATUS;
		break;
	case MESSAGE_TYPE_GCODE_LINE:
		message.cls = MESSAGE_CLASS_ACTION;
		break;
	default:
		message.cls = MESSAGE_CLASS_UNKNOWN;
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
	case MESSAGE_TYPE_GCODE_CAPACITY:
		memcpy(message_bytes, m, sizeof(Msg_Gcode_Capacity));
		return sizeof(Msg_Gcode_Capacity);
	case MESSAGE_TYPE_POSITION_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Position_Reply));
		return sizeof(Msg_Position_Reply);
	case MESSAGE_TYPE_ENDSTOP_REPLY:
		memcpy(message_bytes, m, sizeof(Msg_Endstop_Reply));
		return sizeof(Msg_Endstop_Reply);
	}

	return 0;
}
