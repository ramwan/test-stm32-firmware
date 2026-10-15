#ifndef RING_BUFFERS_H_
#define RING_BUFFERS_H_

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "settings.h"

#define PLAN_BUFFER    0
#define SEGMENT_BUFFER 1

typedef uint8_t ring_buffer_idx_t;
#define PLAN_BLOCK_BUFFER_SIZE 36
#define SEGMENT_BUFFER_SIZE 48

////////////////////////////////////////////////////////////////////////////////////////////////

// This struct stores a linear movement of a g-code block motion with its critical "nominal" values
// are as specified in the source g-code.
typedef struct {
  // Fields used by the bresenham algorithm for tracing the line
  // NOTE: Used by stepper algorithm to execute the block correctly. Do not alter these values.
  uint8_t direction_bits;    // The direction bit set for this block (refers to *_DIRECTION_BIT in config.h)
  uint32_t steps[N_AXIS];    // Step count along each axis
  uint32_t step_event_count; // The maximum step axis count and number of steps required to complete this block.

  // Fields used by the motion planner to manage acceleration
  float entry_speed_square;         // The current planned entry speed at block junction in (mm/min)^2
  float exit_speed_square;           // Corresponds to the next planned block's entry speed.
  float max_entry_speed_square;     // Maximum allowable entry speed based on the minimum of junction limit and
                                    //   neighboring nominal speeds with overrides in (mm/min)^2
  float max_junction_speed_square;  // Junction entry speed limit based on direction vectors in (mm/min)^2
  float nominal_speed_square;       // Axis-limit adjusted nominal speed for this block in (mm/min)^2
  float acceleration;               // Axis-limit adjusted line acceleration in (mm/min^2)
  float millimeters;                // The remaining distance for this block to be executed in (mm)
} plan_block_t;

// Simple circular buffer implementation. Should mirror the implementation in `motors.h`.
typedef struct {
    plan_block_t buf[PLAN_BLOCK_BUFFER_SIZE];
    uint8_t size, read_idx, write_idx;
} plan_buf_t;
extern plan_buf_t plan_buffer;
// Optimisation for tracking which blocks in the buffer have been fully planned and won't
// be changed anymore.
extern uint8_t block_buffer_planned;

void plan_buffer_init();

////////////////////////////////////////////////////////////////////////////////////////////////

// Primary stepper segment ring buffer. Contains small, short line segments for the stepper
// algorithm to execute, which are "checked-out" incrementally from the first block in the
// planner buffer. Once "checked-out", the steps in the segments buffer cannot be modified by
// the planner, where the remaining planner block steps still can.
typedef struct {
  uint16_t n_step;                // Number of step events to be executed for this segment
  uint16_t cycles_per_pulse;       // Step distance traveled per ISR tick, aka step rate.
  int16_t  prescaler;             // A prescaler is required to adjust for slow timing.
  uint16_t cycles_per_duty_cycle; //
  bool new_pl_block;

  // Bresenham algorithm execution data.
  uint8_t direction_bits;
  uint32_t steps[N_AXIS];
  uint32_t step_event_count;
} segment_t;

typedef struct {
  segment_t buf[SEGMENT_BUFFER_SIZE];
  uint8_t size, read_idx, write_idx;
} segment_buf_t;
extern segment_buf_t segment_buffer;

void segment_buffer_init();

////////////////////////////////////////////////////////////////////////////////////////////////
// Common buffer API

// Returns a valid pointer if there's still space. Otherwise returns NULL.
void *buffer_write_entry(uint8_t which_buf);
// Returns a valid pointer if there's an entry to read. Otherwise returns NULL.
void *buffer_get_entry(uint8_t which_buf);
void *buffer_peak_entry(uint8_t which_buf);

// Given an index, perform an operation on it without modifying the buffer values.
// The buffer_*_index operations return an index value to a filled buffer entry rather than
// an empty one.
ring_buffer_idx_t buffer_increment_index(uint8_t which_buf, ring_buffer_idx_t idx);
ring_buffer_idx_t buffer_decrement_index(uint8_t which_buf, ring_buffer_idx_t idx);

ring_buffer_idx_t buffer_latest_filled_entry(uint8_t which_buf);
ring_buffer_idx_t buffer_earliest_filled_entry(uint8_t which_buf);
bool              buffer_is_valid_entry(uint8_t which_buf, ring_buffer_idx_t idx);
void    buffer_clear(uint8_t which_buf);

#endif /* RING_BUFFERS_H_ */
