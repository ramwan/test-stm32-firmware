#include "gcode.h"

parser_state_t gc_state;
parser_block_t gc_block;
uint8_t axis_command;

void gc_init()
{
	memset(&gc_state, 0, sizeof(parser_state_t));
	memset(&gc_block, 0, sizeof(gc_block));
	axis_command = AXIS_COMMAND_NONE;
}

Gcode_Status_TypeDef gc_parse_line(char *line)
{
	return STATUS_OK;
}
