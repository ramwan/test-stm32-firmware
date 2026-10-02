#include "utils.h"

void update_statistics(statistics_t *st, float new_time)
{
	if (new_time > st->max_call_time) st->max_call_time = new_time;
	st->average_call_time = ((st->average_call_time * st->call_count) + new_time) / (st->call_count + 1);
	st->call_count++;
}
