#ifndef PLANNER_H_
#define PLANNER_H_

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ring_buffers.h"
#include "settings.h"
#include "utils.h"

typedef uint8_t Plan_StatusTypeDef;

#define PLAN_BUFFER_NOOP       255
#define PLAN_BUFFER_SUCCESS    0
#define PLAN_BUFFER_FULL       1
#define PLAN_BUFFER_TARGET_OOB 2

extern float junction_deviation;

// Define planner variables
typedef struct {
  int32_t position_steps[N_AXIS];    // The planner position of the tool in absolute steps. Kept separate
                                     // from g-code position for movements requiring multiple line motions,
                                     // i.e. arcs, canned cycles, and backlash compensation.
  float previous_unit_vec[N_AXIS];   // Unit vector of previous path line segment
  float previous_nominal_speed_square;  // Nominal speed of previous path line segment
} planner_t;
extern planner_t pl;

void planner_init();

// The given feed_rate should be given after any conversions for inverse or regular mode.
// If rapid_move is true, feed_rate is overridden to maximum axis feed rates.
//
// The flow for queueing gcode lines is to first call `plan_buffer_line` and then `planner_recalculate`.
// If the gcode is streamed then you may call `planner_recalculate` after each new buffer block but if it's
// batched then you can call `planner_recalculate` after the whole batch has been queued.
Plan_StatusTypeDef plan_buffer_line(float target[N_AXIS], float feed_rate, bool rapid_move);
// Planner recalculate should be called every time `plan_buffer_line` succeeds.
// Returns whether the stepper module should update its own parameters.
bool planner_recalculate();

///////////////////////////////////////////////////////////////////

// We use this scalar to ensure that the printer moves at least one step each segment.
// The minimum segment movement distance is found by dividing by steps per mm.
#define REQ_MM_INCREMENT_SCALAR 1.25
#define DT_SEGMENT (1.0/(ACCELERATION_TICKS_PER_SECOND*60.0)) // min/segment

#define RAMP_DECEL 0
#define RAMP_ACCEL 1
#define RAMP_CRUISE 2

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

// Stepper ISR data struct. Contains the running data for the main stepper ISR.
typedef struct {
  // Used by the bresenham line algorithm
  uint32_t counter_x,        // Counter variables for the bresenham line tracer
           counter_y,
           counter_z;

  uint8_t execute_step;     // Flags step execution for each interrupt.
  uint8_t step_pulse_time;  // Step pulse reset time after step rise
  uint8_t step_outbits;     // The next stepping-bits to be output
  uint8_t dir_outbits;

  uint16_t step_count;      // Steps remaining in line segment motion
  segment_t *exec_segment;  // Pointer to the segment being executed
} stepper_t;
extern stepper_t st;

// Pointer to the current planner block being turned into segments.
extern plan_block_t *pl_block;
extern st_prep_t prep;
extern stepper_t st;

void stepper_prep_init();
void do_prep_stepper_buffer(bool motion_locked_out);

#endif /* PLANNER_H_ */
