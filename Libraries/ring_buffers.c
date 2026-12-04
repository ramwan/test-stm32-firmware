#include "ring_buffers.h"

plan_buf_t plan_buffer;
segment_buf_t segment_buffer;

void plan_buffer_init()
{
    memset(&plan_buffer, 0, sizeof(plan_buffer));
}

void segment_buffer_init()
{
    memset(&segment_buffer, 0, sizeof(segment_buffer));
}

void *buffer_write_entry(uint8_t which_buf)
{
    plan_block_t *plan_ret; segment_t *seg_ret;
    switch (which_buf)
    {
        case PLAN_BUFFER:
            if (plan_buffer.size >= PLAN_BLOCK_BUFFER_SIZE) { return NULL; }
            plan_ret = &plan_buffer.buf[plan_buffer.write_idx++];
            if (plan_buffer.write_idx >= PLAN_BLOCK_BUFFER_SIZE) plan_buffer.write_idx = 0;
            plan_buffer.size++;
            memset(plan_ret, 0, sizeof(plan_block_t));
            return plan_ret;
        case SEGMENT_BUFFER:
            if (segment_buffer.size >= SEGMENT_BUFFER_SIZE) { return NULL; }
            seg_ret = &segment_buffer.buf[segment_buffer.write_idx++];
            if (segment_buffer.write_idx >= SEGMENT_BUFFER_SIZE) segment_buffer.write_idx = 0;
            segment_buffer.size++;
            memset(seg_ret, 0, sizeof(segment_t));
            return seg_ret;
    }
    return NULL;
}

void *buffer_get_entry(uint8_t which_buf)
{
    plan_block_t *plan_ret; segment_t *seg_ret;
    switch (which_buf)
    {
        case PLAN_BUFFER:
            if (plan_buffer.size == 0) { return NULL; }
            plan_ret = &plan_buffer.buf[plan_buffer.read_idx++];
            if (plan_buffer.read_idx >= PLAN_BLOCK_BUFFER_SIZE) plan_buffer.read_idx = 0;
            plan_buffer.size--;
            return plan_ret;
        case SEGMENT_BUFFER:
            if (segment_buffer.size == 0) { return NULL; }
            seg_ret = &segment_buffer.buf[segment_buffer.read_idx++];
            if (segment_buffer.read_idx >= SEGMENT_BUFFER_SIZE) segment_buffer.read_idx = 0;
            segment_buffer.size--;
            return seg_ret;
    }
    return NULL;
}

void *buffer_peak_entry(uint8_t which_buf)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            if (plan_buffer.size == 0) { return NULL; }
            return (void*)&plan_buffer.buf[plan_buffer.read_idx];
        case SEGMENT_BUFFER:
            if (segment_buffer.size == 0) { return NULL; }
            return (void*)&segment_buffer.buf[segment_buffer.read_idx];
    }
    return NULL;
}

ring_buffer_idx_t buffer_increment_index(uint8_t which_buf, ring_buffer_idx_t idx)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            if (idx+1 >= plan_buffer.write_idx)
            {
                if (plan_buffer.write_idx <= plan_buffer.read_idx)
                {
                    if (idx+1 >= PLAN_BLOCK_BUFFER_SIZE) return 0;
                    return idx+1;
                }
                return plan_buffer.read_idx;
            }
            return idx+1;
        case SEGMENT_BUFFER:
            if (idx+1 >= segment_buffer.write_idx)
            {
                if (segment_buffer.write_idx <= segment_buffer.read_idx)
                {
                    if (idx+1 >= SEGMENT_BUFFER_SIZE) return 0;
                    return idx+1;
                }
                return segment_buffer.read_idx;
            }
            return idx+1;
    }
    return -1;
}

ring_buffer_idx_t buffer_decrement_index(uint8_t which_buf, ring_buffer_idx_t idx)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            if (plan_buffer.size == 1) return idx;
            if (idx == plan_buffer.read_idx)
            {
                if (plan_buffer.size == PLAN_BLOCK_BUFFER_SIZE)
                {
                    if (plan_buffer.read_idx - 1 < 0) return PLAN_BLOCK_BUFFER_SIZE-1; // Return end index.
                    return plan_buffer.read_idx-1;
                }
                return buffer_decrement_index(PLAN_BUFFER, plan_buffer.write_idx);
            }
            if (idx-1 < 0) return PLAN_BLOCK_BUFFER_SIZE-1;
            return idx-1;
        case SEGMENT_BUFFER:
            if (segment_buffer.size == 1) return idx;
            if (idx == segment_buffer.read_idx)
            {
                if (segment_buffer.size == SEGMENT_BUFFER_SIZE)
                {
                    if (segment_buffer.read_idx - 1 < 0) return SEGMENT_BUFFER_SIZE-1; // Return end index.
                    return segment_buffer.read_idx-1;
                }
                return buffer_decrement_index(SEGMENT_BUFFER, segment_buffer.write_idx);
            }
            if (idx-1 < 0) return SEGMENT_BUFFER_SIZE;
            return idx-1;
    }
    return idx-1;
}

ring_buffer_idx_t buffer_latest_filled_entry(uint8_t which_buf)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            return buffer_decrement_index(PLAN_BUFFER, plan_buffer.write_idx);
        case SEGMENT_BUFFER:
            return buffer_decrement_index(SEGMENT_BUFFER, segment_buffer.write_idx);
    }
    return -1;
}

ring_buffer_idx_t buffer_earliest_filled_entry(uint8_t which_buf)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            return plan_buffer.read_idx;
        case SEGMENT_BUFFER:
            return segment_buffer.read_idx;
    }
    return -1;
}

bool buffer_is_valid_entry(uint8_t which_buf, ring_buffer_idx_t idx)
{
	ring_buffer_idx_t max_size, read_idx, write_idx, size;
	switch (which_buf)
	{
	case PLAN_BUFFER:
		max_size = PLAN_BLOCK_BUFFER_SIZE;
		read_idx = plan_buffer.read_idx;
		write_idx = plan_buffer.write_idx;
		size = plan_buffer.size;
		break;
	case SEGMENT_BUFFER:
		max_size = SEGMENT_BUFFER_SIZE;
		read_idx = segment_buffer.read_idx;
		write_idx = segment_buffer.write_idx;
		size = segment_buffer.size;
		break;
	}

	if (idx < 0 || max_size <= idx)
		return false;
	if (size == max_size)
		return true;

	if (read_idx < write_idx)
	{
		if (read_idx <= idx && idx < write_idx) return true;
	} else if (read_idx > write_idx)
	{
		if (read_idx <= idx || idx < write_idx) return true;
	}
	return false;
}

void buffer_clear(uint8_t which_buf)
{
    switch (which_buf)
    {
        case PLAN_BUFFER:
            plan_buffer_init(); break;
        case SEGMENT_BUFFER:
            segment_buffer_init(); break;
    }
    return;
}
