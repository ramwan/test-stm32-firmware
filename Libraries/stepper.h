#ifndef STEPPER_H_
#define STEPPER_H_

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "stm32f3xx_hal.h"

#include "ring_buffers.h"
#include "state.h"

// We use this scalar to ensure that the printer moves at least one step each segment.
// The minimum segment movement distance is found by dividing by steps per mm.
#define REQ_MM_INCREMENT_SCALAR (1.25 / STEPS_PER_MM)

#define RAMP_DECEL  0
#define RAMP_ACCEL  1
#define RAMP_CRUISE 2

extern float dt_segment;

// Stepper data struct. Contains the running data for the main stepper routines..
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

  uint32_t step_count;      // Steps remaining in line segment motion
  segment_t *exec_segment;  // Pointer to the segment being executed
} stepper_t;
extern stepper_t st;

//////////////////////////////////////////////////////////////////////////////////////////

// Segment preparation data struct. Contains all the necessary information to compute new segments
// based on the current executing planner block.
typedef struct {
  uint8_t flag_block_complete;  // Flag indicating the last block completed. Time to load a new one.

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

/////////////////////////////////////////////////////////////////////////////////////////////

/* `prep_stepper_buffer` is the main function which should be called repeatedly from the main loop.
 * It will turn the gcode planner blocks into discrete time segments (with constant pulse timing) so
 * that the MCU timer can generate pulses to drive the stepper motors.
 *
 * The expected call stack for these functions is:
 * - prep_stepper_buffer
 *   - prep_pl_block
 *   - prep_stepper_block_profile
 *   - prep_segment_data
 */

void st_init();
void prep_stepper_buffer(bool motion_locked_out);

// The following two functions and return types are used internally within `prep_stepper_buffer` to help
// break up the large chunk of work.
// A helper function which gets the current planner block needing to be executed in preparation
// for stepper motion planning.
bool prep_pl_block(bool motion_locked_out);
typedef struct {
	float mm_remaining;
	float dt;
} stepper_block_profile_prep_t;
stepper_block_profile_prep_t prep_stepper_block_profile();

typedef struct {
	segment_t *prep_segment;
	float steps_remaining;
	bool gen_segment;
} prep_segment_data_return_t;
prep_segment_data_return_t prep_segment_data(stepper_block_profile_prep_t profile_prep_vals, bool motion_locked_out);

// This function should be called when a planner block that's currently being executed is updated with a new plan.
void st_update_plan_block_parameters();
void st_wake_up();
void st_go_idle();
void st_set_pins();

#endif /* STEPPER_H_ */
