#ifndef __MESSAGE_TYPES_H
#define __MESSAGE_TYPES_H

#include <stdint.h>
#include <string.h>

#define MESSAGE_CLASS_UNKNOWN 0
#define MESSAGE_CLASS_STATUS  1
#define MESSAGE_CLASS_ACTION  2

#define MESSAGE_SIZE_BYTES  1
#define MESSAGE_HEADER_SIZE 1
#define MESSAGE_MAX_SIZE    128

#define MESSAGE_TYPE_UNKNOWN               0
#define MESSAGE_TYPE_PING                  1
#define MESSAGE_TYPE_PING_REPLY            2
#define MESSAGE_TYPE_GCODE_LINE            3
#define MESSAGE_TYPE_GCODE_LINE_REPLY      4
#define MESSAGE_TYPE_GCODE_CAPACITY        5
#define MESSAGE_TYPE_GCODE_CAPACITY_REPLY  6
#define MESSAGE_TYPE_POSITION              7
#define MESSAGE_TYPE_POSITION_REPLY        8
#define MESSAGE_TYPE_ENDSTOP               9
#define MESSAGE_TYPE_ENDSTOP_REPLY         10
#define MESSAGE_TYPE_TOP                   11

typedef struct {
    uint8_t header;
    uint8_t cls;
    uint8_t *buf;
} message_t;
extern message_t message;
extern uint8_t message_bytes[MESSAGE_MAX_SIZE];

void message_from_bytes();
// Returns the number of bytes filled into `message_bytes`.
uint8_t bytes_from_message(uint8_t *m);

///////////////////// MESSAGE TYPE STRUCTS ////////////////////////////////

typedef struct {
	uint8_t header;
} Msg_Ping;
extern Msg_Ping msg_ping;

typedef struct {
	uint8_t header;
} Msg_Ping_Reply;
extern Msg_Ping_Reply msg_ping_reply;
Msg_Ping_Reply *new_ping_reply_msg();

typedef struct {
	uint8_t header;
	uint8_t line_len;
	char *line;
} Msg_Gcode_Line;
extern Msg_Gcode_Line msg_gcode_line;

typedef struct {
	uint8_t header;
	uint8_t status;
} Msg_Gcode_Line_Reply;
extern Msg_Gcode_Line_Reply msg_gcode_line_reply;
Msg_Gcode_Line_Reply *new_gcode_line_reply_msg(uint8_t status);

typedef struct {
	uint8_t header;
} Msg_Gcode_Capacity;
extern Msg_Gcode_Capacity msg_gcode_capacity;

typedef struct {
	uint8_t header;
	uint8_t capacity;
} Msg_Gcode_Capacity_Reply;
extern Msg_Gcode_Capacity_Reply msg_gcode_capacity_reply;
Msg_Gcode_Capacity_Reply *new_gcode_capacity_reply_msg(uint8_t capacity);

typedef struct {
	uint8_t header;
} Msg_Position;
extern Msg_Position msg_position;

typedef struct {
	uint8_t header;
	float xyz[3];
} Msg_Position_Reply;
extern Msg_Position_Reply msg_position_reply;
Msg_Position_Reply *new_position_reply_msg(float x, float y, float z);

typedef struct {
	uint8_t header;
} Msg_Endstop;
extern Msg_Endstop msg_endstop;

typedef struct {
	uint8_t header;
	uint8_t xyz;
} Msg_Endstop_Reply;
extern Msg_Endstop_Reply msg_endstop_reply;
Msg_Endstop_Reply *new_endstop_reply_msg(uint8_t x, uint8_t y, uint8_t z);

#endif // __MESSAGE_TYPES_H
