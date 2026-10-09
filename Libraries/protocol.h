#ifndef MESSAGE_TYPES_H_
#define MESSAGE_TYPES_H_

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "stm32f3xx_hal.h"

#include "gcode.h"
#include "planner.h"
#include "ring_buffers.h"
#include "settings.h"
#include "state.h"
#include "stepper.h"

#define MESSAGE_CLASS_UNKNOWN 0
#define MESSAGE_CLASS_STATUS  1
#define MESSAGE_CLASS_ACTION  2
#define MESSAGE_CLASS_RESET   3

#define MESSAGE_SIZE_BYTES    1
#define MESSAGE_HEADER_SIZE   1
#define MESSAGE_BUF_START_IDX 2 // MESSAGE_SIZE_BYTES + MESSAGE_HEADER_SIZE

#define MESSAGE_TYPE_UNKNOWN               0
#define MESSAGE_TYPE_PING                  1
#define MESSAGE_TYPE_PING_REPLY            2
#define MESSAGE_TYPE_GCODE_LINE            3
#define MESSAGE_TYPE_GCODE_LINE_REPLY      4
#define MESSAGE_TYPE_GCODE_CAPACITY        5
#define MESSAGE_TYPE_GCODE_CAPACITY_REPLY  6
#define MESSAGE_TYPE_POSITION              7
#define MESSAGE_TYPE_POSITION_REPLY        8
#define MESSAGE_TYPE_ENDSTOP_STATUS        9
#define MESSAGE_TYPE_ENDSTOP_STATUS_REPLY  10
#define MESSAGE_TYPE_RESET                 11
#define MESSAGE_TYPE_STATISTICS            12
#define MESSAGE_TYPE_STATISTICS_REPLY      13
#define MESSAGE_TYPE_TOP                   14

typedef struct {
	uint8_t cls;
    uint8_t header;
    uint8_t *buf;
} message_t;
extern message_t read_message;
extern uint8_t message_bytes[MESSAGE_MAX_SIZE];

typedef struct {
	Gcode_StatusTypeDef gcode_ret;
} action_msg_return_t;
extern action_msg_return_t action_ret;

// This function sets the relevant cls in `read_message`. You may then
// cast `&read_message.header` to the message type indicated by the header
// value to access individual message struct fields.
void message_from_bytes(uint8_t *bytes);
// Returns the number of bytes filled into `message_bytes`.
// To use this function, fill in one of the message structs declared below
// and then pass it to this function.
uint8_t bytes_from_message(uint8_t *m);

//
uint8_t handle_status_message();
uint8_t handle_action_message();
void handle_reset_message();


///////////////////// MESSAGE TYPE STRUCTS ////////////////////////////////

typedef struct {
	uint8_t header;
} Msg_Ping;
extern Msg_Ping msg_ping;

typedef struct {
	uint8_t header;
} Msg_Ping_Reply;
extern Msg_Ping_Reply msg_ping_reply;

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

typedef struct {
	uint8_t header;
} Msg_Gcode_Capacity;
extern Msg_Gcode_Capacity msg_gcode_capacity;

typedef struct {
	uint8_t header;
	uint8_t capacity;
} Msg_Gcode_Capacity_Reply;
extern Msg_Gcode_Capacity_Reply msg_gcode_capacity_reply;

typedef struct {
	uint8_t header;
} Msg_Position;
extern Msg_Position msg_position;

typedef struct {
	uint8_t header;
	float x;
	float y;
	float z;
	float r;
} Msg_Position_Reply;
extern Msg_Position_Reply msg_position_reply;
#define MSG_POSITION_REPLY_SIZE 17

typedef struct {
	uint8_t header;
} Msg_Endstop_Status;
extern Msg_Endstop_Status msg_endstop_status;

typedef struct {
	uint8_t header;
	uint8_t xyz;
} Msg_Endstop_Status_Reply;
extern Msg_Endstop_Status_Reply msg_endstop_status_reply;

typedef struct {
	uint8_t header;
} Msg_Reset;
extern Msg_Reset msg_reset;

typedef struct {
	uint8_t header;
} Msg_Statistics;
extern Msg_Statistics msg_statistics;

typedef struct {
	uint8_t  header;
	float    gcode_parser_average_cycles;
	uint32_t gcode_parser_max_cycles;
	uint32_t gcode_call_count;
} Msg_Statistics_Reply;
extern Msg_Statistics_Reply msg_statistics_reply;
#define MSG_STATISTICS_REPLY_SIZE 13

#endif // MESSAGE_TYPES_H_
