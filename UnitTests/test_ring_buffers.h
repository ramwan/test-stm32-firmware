#include <stdio.h>
#include <unity.h>

#include "ring_buffers.h"

void print_buf()
{
    printf("capacity(%d) size(%d) read_idx(%d) write_idx(%d)\n", PLAN_BLOCK_BUFFER_SIZE, plan_buffer.size, plan_buffer.read_idx, plan_buffer.write_idx);
}

/*
 * ENSURE ANY EDITS TO THE TESTS ARE REFLECTED ACROSS ALL THE BUFFER TYPES.
 */

void test_ring_buffers()
{
    uint8_t idx;
    plan_buffer_init();

    plan_block_t *ret = (plan_block_t*)buffer_peak_entry(PLAN_BUFFER);
    TEST_ASSERT_EQUAL(0, plan_buffer.size);
    TEST_ASSERT_EQUAL(0, plan_buffer.read_idx);
    TEST_ASSERT_NULL(ret);

    buffer_write_entry(PLAN_BUFFER);
    buffer_write_entry(PLAN_BUFFER);
    TEST_ASSERT_EQUAL(2, plan_buffer.size);

    buffer_peak_entry(PLAN_BUFFER);
    TEST_ASSERT_EQUAL(2, plan_buffer.size);
    TEST_ASSERT_EQUAL(0, plan_buffer.read_idx);

    // Completely fill the buffer.
    for(int i=0; i < PLAN_BLOCK_BUFFER_SIZE-2; i++)
    {
        ret = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    }
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE, plan_buffer.size);
    TEST_ASSERT_EQUAL(0, plan_buffer.write_idx);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE-1, buffer_latest_filled_entry(PLAN_BUFFER));

    // Check that we can't add anything else to a full buffer.
    ret = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(0, plan_buffer.write_idx);

    // Get an entry.
    ret = (plan_block_t*)buffer_get_entry(PLAN_BUFFER);
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE - 1, plan_buffer.size);
    TEST_ASSERT_EQUAL(1, plan_buffer.read_idx);
    TEST_ASSERT_EQUAL(0, plan_buffer.write_idx);

    // Write 2 entries, first will succeed, second will fail.
    ret = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    TEST_ASSERT_NOT_NULL(ret);
    ret = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(1, plan_buffer.read_idx);
    TEST_ASSERT_EQUAL(1, plan_buffer.write_idx);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE, plan_buffer.size);

    // Read all the entries.
    for (int i=0; i < PLAN_BLOCK_BUFFER_SIZE; i++)
    {
        ret = (plan_block_t*)buffer_get_entry(PLAN_BUFFER);
    }
    TEST_ASSERT_NOT_NULL(ret);

    // Read an extra entry, should fail.
    ret = (plan_block_t*)buffer_get_entry(PLAN_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(1, plan_buffer.read_idx);
    TEST_ASSERT_EQUAL(1, plan_buffer.write_idx);
    TEST_ASSERT_EQUAL(0, plan_buffer.size);

    // Test buffer decrement.

    plan_buffer.read_idx = 1;
    plan_buffer.write_idx = 3;
    plan_buffer.size = 2;
    idx = buffer_decrement_index(PLAN_BUFFER, plan_buffer.read_idx);
    TEST_ASSERT_EQUAL(2, idx);

    plan_buffer.read_idx = 2;
    plan_buffer.write_idx = 1;
    plan_buffer.size = PLAN_BLOCK_BUFFER_SIZE-1;
    idx = buffer_decrement_index(PLAN_BUFFER, 0);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE-1, idx);
}

void test_segment_circle_buf()
{
    uint8_t idx;
    segment_buffer_init();

    segment_t *ret = (segment_t*)buffer_peak_entry(SEGMENT_BUFFER);
    TEST_ASSERT_EQUAL(0, segment_buffer.size);
    TEST_ASSERT_EQUAL(0, segment_buffer.read_idx);
    TEST_ASSERT_NULL(ret);

    buffer_write_entry(SEGMENT_BUFFER);
    buffer_write_entry(SEGMENT_BUFFER);
    TEST_ASSERT_EQUAL(2, segment_buffer.size);

    buffer_peak_entry(SEGMENT_BUFFER);
    TEST_ASSERT_EQUAL(2, segment_buffer.size);
    TEST_ASSERT_EQUAL(0, segment_buffer.read_idx);

    // Completely fill the buffer.
    for(int i=0; i < SEGMENT_BUFFER_SIZE-2; i++)
    {
        ret = (segment_t*)buffer_write_entry(SEGMENT_BUFFER);
    }
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL(SEGMENT_BUFFER_SIZE, segment_buffer.size);
    TEST_ASSERT_EQUAL(0, segment_buffer.write_idx);
    TEST_ASSERT_EQUAL(SEGMENT_BUFFER_SIZE-1, buffer_latest_filled_entry(SEGMENT_BUFFER));

    // Check that we can't add anything else to a full buffer.
    ret = (segment_t*)buffer_write_entry(SEGMENT_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(0, segment_buffer.write_idx);

    // Get an entry.
    ret = (segment_t*)buffer_get_entry(SEGMENT_BUFFER);
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL(SEGMENT_BUFFER_SIZE - 1, segment_buffer.size);
    TEST_ASSERT_EQUAL(1, segment_buffer.read_idx);
    TEST_ASSERT_EQUAL(0, segment_buffer.write_idx);

    // Write 2 entries, first will succeed, second will fail.
    ret = (segment_t*)buffer_write_entry(SEGMENT_BUFFER);
    TEST_ASSERT_NOT_NULL(ret);
    ret = (segment_t*)buffer_write_entry(SEGMENT_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(1, segment_buffer.read_idx);
    TEST_ASSERT_EQUAL(1, segment_buffer.write_idx);
    TEST_ASSERT_EQUAL(SEGMENT_BUFFER_SIZE, segment_buffer.size);

    // Read all the entries.
    for (int i=0; i < SEGMENT_BUFFER_SIZE; i++)
    {
        ret = (segment_t*)buffer_get_entry(SEGMENT_BUFFER);
    }
    TEST_ASSERT_NOT_NULL(ret);

    // Read an extra entry, should fail.
    ret = (segment_t*)buffer_get_entry(SEGMENT_BUFFER);
    TEST_ASSERT_NULL(ret);
    TEST_ASSERT_EQUAL(1, segment_buffer.read_idx);
    TEST_ASSERT_EQUAL(1, segment_buffer.write_idx);
    TEST_ASSERT_EQUAL(0, segment_buffer.size);

    // Test buffer decrement.

    segment_buffer.read_idx = 1;
    segment_buffer.write_idx = 3;
    segment_buffer.size = 2;
    idx = buffer_decrement_index(SEGMENT_BUFFER, segment_buffer.read_idx);
    TEST_ASSERT_EQUAL(2, idx);

    segment_buffer.read_idx = 2;
    segment_buffer.write_idx = 1;
    segment_buffer.size = SEGMENT_BUFFER_SIZE-1;
    idx = buffer_decrement_index(SEGMENT_BUFFER, 0);
    TEST_ASSERT_EQUAL(SEGMENT_BUFFER_SIZE-1, idx);
}
