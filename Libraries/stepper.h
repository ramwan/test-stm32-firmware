#ifndef STEPPER_H_
#define STEPPER_H_

#include <stdint.h>

#include "ring_buffers.h"

// Stepper ISR data struct. Contains the running data for the main stepper ISR.
typedef struct {
  // Used by the bresenham line algorithm
  uint32_t counter_x,        // Counter variables for the bresenham line tracer
           counter_y,
           counter_z,
		   counter_r;

  uint8_t execute_step;     // Flags step execution for each interrupt.
  uint8_t step_pulse_time;  // Step pulse reset time after step rise
  uint8_t step_outbits;     // The next stepping-bits to be output
  uint8_t dir_outbits;

  uint16_t step_count;      // Steps remaining in line segment motion
  segment_t *exec_segment;  // Pointer to the segment being executed
} stepper_t;
extern stepper_t st;

// Segment preparation data struct. Contains all the necessary information to compute new segments
// based on the current executing planner block.
typedef struct {
  uint8_t flag_partial_block;  // Flag indicating the last block completed. Time to load a new one.

  float steps_remaining;
  float step_per_mm;           // Current planner block step/millimeter conversion scalar
  float req_mm_increment;
  float dt_remainder;

  uint8_t ramp_type;      // Current segment ramp state
  float mm_complete;      // End of velocity profile from end of current planner block in (mm).
                          // NOTE: This value must coincide with a step(no mantissa) when converted.
  float current_speed;    // Current speed at the end of the segment buffer (mm/min)
  float maximum_speed;    // Maximum speed of executing block. Not always nominal speed. (mm/min)
  float exit_speed;       // Exit speed of executing block (mm/min)
  float accelerate_until; // Acceleration ramp end measured from end of block (mm)
  float decelerate_after; // Deceleration ramp start measured from end of block (mm)
} st_prep_t;
extern st_prep_t prep;

// Helper variable defined in "planner.h" which tracks the current plan block from which
// segments are generated from.
extern plan_block_t *pl_block;

void st_init();
void st_update_plan_block_parameters();
void st_prep_buffer();
void st_wake_up();
void st_go_idle();

#endif /* STEPPER_H_ */
