#ifndef __MESSAGE_TYPES_H
#define __MESSAGE_TYPES_H

#include <stdint.h>

#define MESSAGE_CLASS_UNKNOWN 0
#define MESSAGE_CLASS_STATUS  1
#define MESSAGE_CLASS_ACTION   2

#define MESSAGE_HEADER_SIZE 1

#define MESSAGE_TYPE_UNKNOWN               0
#define MESSAGE_TYPE_PING                  1
#define MESSAGE_TYPE_PING_REPLY            2
#define MESSAGE_TYPE_GCODE_LINE            3
#define MESSAGE_TYPE_GCODE_LINE_REPLY      4
#define MESSAGE_TYPE_READY_FOR_GCODE       5
#define MESSAGE_TYPE_READY_FOR_GCODE_REPLY 6
#define MESSAGE_TYPE_POSITION              7
#define MESSAGE_TYPE_POSITION_REPLY        8
#define MESSAGE_TYPE_ENDSTOP_STATUS        9
#define MESSAGE_TYPE_ENDSTOP_STATUS_REPLY  10
#define MESSAGE_TYPE_TOP                   11

typedef struct {
    uint8_t header;
    uint8_t cls;
    char *buf;
} message_t;

#endif // __MESSAGE_TYPES_H
