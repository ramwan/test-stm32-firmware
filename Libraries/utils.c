#include "utils.h"

void update_statistics(statistics_t *st, uint32_t new_cycles)
{
	if (new_cycles > st->max_call_cycles) st->max_call_cycles = new_cycles;
	st->average_call_cycles = ((st->average_call_cycles * (float)st->call_count) + (float)new_cycles) / ((float)st->call_count + 1);
	st->call_count++;
}
