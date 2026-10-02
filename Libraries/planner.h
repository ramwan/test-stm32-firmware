#ifndef PLANNER_H_
#define PLANNER_H_

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef _TEST_
#include <stm32f3xx_hal.h>
#endif

#include "ring_buffers.h"
#include "settings.h"
#include "utils.h"

typedef uint8_t Plan_StatusTypeDef;

#define PLAN_BUFFER_SUCCESS    0
#define PLAN_BUFFER_FULL       1
#define PLAN_BUFFER_TARGET_OOB 2

// Adjustable print parameters //
extern float junction_deviation;
extern float dt_segment;

typedef struct {
	statistics_t plan_stats;
	statistics_t prep_stats;
} planner_statistics_t;
#ifndef _TEST_
extern planner_statistics_t planner_stats;
#endif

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
Plan_StatusTypeDef plan_buffer_line_timed(float target[N_AXIS], float feed_rate, bool rapid_move);
Plan_StatusTypeDef plan_buffer_line(float target[N_AXIS], float feed_rate, bool rapid_move);

// Planner recalculate should be called every time `plan_buffer_line` succeeds. It goes through the plan block
// buffer and aligns all the block entry and exit speeds when new blocks get added.
//
// Returns whether the stepper module should update its own parameters because the current planner block
// being executed has been updated.
bool planner_recalculate();
extern ring_buffer_idx_t block_buffer_planned;

// Internal helper functions called as part of `planner_recalculate`.
bool planner_recalculate_reverse_pass();
bool planner_recalculate_forward_pass();

///////////////////////////////////////////////////////////////////

// We use this scalar to ensure that the printer moves at least one step each segment.
// The minimum segment movement distance is found by dividing by steps per mm.
#define REQ_MM_INCREMENT_SCALAR (1.25 / STEPS_PER_MM)

#define RAMP_DECEL  0
#define RAMP_ACCEL  1
#define RAMP_CRUISE 2

// Segment preparation data struct. Contains all the necessary information to compute new segments
// based on the current executing planner block. This tracks the relevant speed/step data when splitting
// a single planner block into multiple segments.
typedef struct {
  uint8_t flag_partial_block;  // Flag indicating the last block completed. Time to load a new one.

  float steps_remaining;
  float step_per_mm;           // Current planner block step/millimeter conversion scalar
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

// Pointer to the current planner block being turned into segments.
extern plan_block_t *pl_block;
extern st_prep_t prep;

void stepper_prep_init();
void prep_stepper_buffer(bool motion_locked_out);

// The following few functions and return types are used internally within `prep_stepper_buffer` to help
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

#endif /* PLANNER_H_ */
