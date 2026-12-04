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

// Adjustable print parameters //
extern float junction_deviation;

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
#ifndef _TEST_
void plan_buffer_line_timed(float target[N_AXIS], float feed_rate, bool rapid_move);
#endif
void plan_buffer_line(float target[N_AXIS], float feed_rate, bool rapid_move);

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

#endif /* PLANNER_H_ */
