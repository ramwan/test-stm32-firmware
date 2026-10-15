#include "planner.h"

float junction_deviation = DEFAULT_JUNCTION_DEVIATION;

planner_t pl;
planner_statistics_t planner_stats;

void planner_init()
{
    memset(&pl, 0, sizeof(planner_t));
    memset(&planner_stats, 0, sizeof(planner_statistics_t));
    block_buffer_planned = 0;
    plan_buffer_init();
}

/*                            PLANNER SPEED DEFINITION
                                     +--------+   <- current->nominal_speed
                                    /          \
         current->entry_speed ->   +            \
                                   |             + <- next->entry_speed (aka exit speed)
                                   +-------------+
                                       time -->

  Recalculates the motion plan according to the following basic guidelines:

    1. Go over every feasible block sequentially in reverse order and calculate the junction speeds
        (i.e. current->entry_speed) such that:
      a. No junction speed exceeds the pre-computed maximum junction speed limit or nominal speeds of
         neighboring blocks.
      b. A block entry speed cannot exceed one reverse-computed from its exit speed (next->entry_speed)
         with a maximum allowable deceleration over the block travel distance.
      c. The last (or newest appended) block is planned from a complete stop (an exit speed of zero).
    2. Go over every block in chronological (forward) order and dial down junction speed values if
      a. The exit speed exceeds the one forward-computed from its entry speed with the maximum allowable
         acceleration over the block travel distance.

  When these stages are complete, the planner will have maximized the velocity profiles throughout the all
  of the planner blocks, where every block is operating at its maximum allowable acceleration limits. In
  other words, for all of the blocks in the planner, the plan is optimal and no further speed improvements
  are possible. If a new block is added to the buffer, the plan is recomputed according to the said
  guidelines for a new optimal plan.

  To increase computational efficiency of these guidelines, a set of planner block pointers have been
  created to indicate stop-compute points for when the planner guidelines cannot logically make any further
  changes or improvements to the plan when in normal operation and new blocks are streamed and added to the
  planner buffer. For example, if a subset of sequential blocks in the planner have been planned and are
  bracketed by junction velocities at their maximums (or by the first planner block as well), no new block
  added to the planner buffer will alter the velocity profiles within them. So we no longer have to compute
  them. Or, if a set of sequential blocks from the first block in the planner (or a optimal stop-compute
  point) are all accelerating, they are all optimal and can not be altered by a new block added to the
  planner buffer, as this will only further increase the plan speed to chronological blocks until a maximum
  junction velocity is reached. However, if the operational conditions of the plan changes from infrequently
  used feed holds or feedrate overrides, the stop-compute pointers will be reset and the entire plan is
  recomputed as stated in the general guidelines.

  Planner buffer index mapping:
  - block_buffer_tail: Points to the beginning of the planner buffer. First to be executed or being executed.
  - block_buffer_head: Points to the buffer block after the last block in the buffer. Used to indicate whether
      the buffer is full or empty. As described for standard ring buffers, this block is always empty.
  - next_buffer_head: Points to next planner buffer block after the buffer head block. When equal to the
      buffer tail, this indicates the buffer is full.
  - block_buffer_planned: Points to the first buffer block after the last optimally planned block for normal
      streaming operating conditions. Use for planning optimizations by avoiding recomputing parts of the
      planner buffer that don't change with the addition of a new block, as describe above. In addition,
      this block can never be less than block_buffer_tail and will always be pushed forward and maintain
      this requirement when encountered by the plan_discard_current_block() routine during a cycle.

  NOTE: Since the planner only computes on what's in the planner buffer, some motions with lots of short
  line segments, like G2/3 arcs or complex curves, may seem to move slow. This is because there simply isn't
  enough combined distance traveled in the entire buffer to accelerate up to the nominal speed and then
  decelerate to a complete stop at the end of the buffer, as stated by the guidelines. If this happens and
  becomes an annoyance, there are a few simple solutions: (1) Maximize the machine acceleration. The planner
  will be able to compute higher velocity profiles within the same combined distance. (2) Maximize line
  motion(s) distance per block to a desired tolerance. The more combined distance the planner has to use,
  the faster it can go. (3) Maximize the planner buffer size. This also will increase the combined distance
  for the planner to compute over. It also increases the number of computations the planner has to perform
  to compute an optimal plan, so select carefully. The Arduino 328p memory is already maxed out, but future
  ARM versions should have enough memory and speed for look-ahead blocks numbering up to a hundred or more.
*/
#ifndef _TEST_
void plan_buffer_line_timed(float target[N_AXIS], float feed_rate, bool rapid_move)
{
	uint32_t total;
	uint32_t start = DWT->CYCCNT;
	plan_buffer_line(target, feed_rate, rapid_move);
	uint32_t end = DWT->CYCCNT;
	if (end < start) { total = (UINT_MAX - start) + end; }
	else { total = end - start; }

	update_statistics(&planner_stats.plan_stats, total);
}
#endif
void plan_buffer_line(float target[N_AXIS], float feed_rate, bool rapid_move)
{
    // Validate that all target values are less than the maximum bounds.
    if (target[X_AXIS] > MOTOR_MAX_X_MM || target[Y_AXIS] > MOTOR_MAX_Y_MM || target[Z_AXIS] > MOTOR_MAX_Z_MM
    	|| target[R_AXIS] > MOTOR_MAX_R_MM)
    {
        return;
    }

    plan_block_t *block = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    if (block == NULL) { return; }

    // Reset the block.
    block->step_event_count = 0;
    block->millimeters = 0;
    block->direction_bits = 0;
    block->acceleration = SOME_LARGE_VALUE; // To be scaled down later.

    // Compute and store initial move distance data.
    // TODO: After this for-loop, we don't touch the stepper algorithm data. Might be a good idea
    // to try to keep these types of things completely separate from the planner for portability.
    int32_t target_steps[N_AXIS];
    float unit_vec[N_AXIS], delta_mm;
    uint8_t idx; // `for` loop initialiser

    for (idx=0; idx<N_AXIS; idx++)
    {
        // Calculate target position in absolute steps, number of steps for each axis, and determine max step events.
        // Also, compute individual axes distance for move and prep unit vector calculations.
        // NOTE: Computes true distance from converted step values.
        target_steps[idx] = (int32_t)roundf(target[idx]*STEPS_PER_MM);
        int32_t steps_to_take = target_steps[idx] - pl.position_steps[idx];
        block->steps[idx] = abs(steps_to_take);
        block->step_event_count = max(block->step_event_count, block->steps[idx]);
        delta_mm = (float)(steps_to_take)/STEPS_PER_MM;
        unit_vec[idx] = delta_mm; // Store unit vector numerator. Denominator computed later.

        // Set direction bits. Bit enabled always means direction is negative.
        // TODO direction bit masking??
        if (delta_mm < 0 )
        {
            bit_true(block->direction_bits, bit(idx));
        }

        // Incrementally compute total move distance by Euclidean norm. First add square of each term.
        block->millimeters += delta_mm*delta_mm;
    }
    // EXPENSIVE CALL
    block->millimeters = sqrtf(block->millimeters); // Complete millimeters calculation with sqrt()

    // Bail if this is a zero-length block. Highly unlikely to occur.
    if (block->step_event_count == 0) { return; }

    // Adjust feed_rate value to mm/min depending on type of rate input (normal, inverse time, or rapids)
    if (rapid_move) { feed_rate = SOME_LARGE_VALUE; } // Scaled down to absolute max/rapids rate later
    if (feed_rate < MOTOR_MIN_SPEED_MM_SEC) { feed_rate = MOTOR_MIN_SPEED_MM_SEC; } // Prevents step generation round-off condition.

    // Calculate the unit vector of the line move and the block maximum feed rate and acceleration scaled
    // down such that no individual axes maximum values are exceeded with respect to the line direction.
    // NOTE: This calculation assumes all axes are orthogonal (Cartesian) and works with ABC-axes,
    // if they are also orthogonal/independent. Operates on the absolute value of the unit vector.
    float inverse_unit_vec_value;
    float inverse_millimeters = 1.0/block->millimeters;  // Inverse millimeters to remove multiple float divides
    float junction_cos_theta = 0;
    for (idx=0; idx<N_AXIS; idx++)
    {
        if (unit_vec[idx] != 0)
        {  // Avoid divide by zero.
            unit_vec[idx] *= inverse_millimeters;  // Complete unit vector calculation
            inverse_unit_vec_value = fabsf(1.0/unit_vec[idx]); // Inverse to remove multiple float divides.

            // Check and limit feed rate against max individual axis velocities and accelerations
            feed_rate = fminf(feed_rate, MOTOR_MAX_SPEED_MM_SEC*inverse_unit_vec_value);
            block->acceleration = fminf(block->acceleration,MOTOR_MAX_ACCEL_MM_SEC2*inverse_unit_vec_value);

            // Incrementally compute cosine of angle between previous and current path. Cos(theta) of the junction
            // between the current move and the previous move is simply the dot product of the two unit vectors,
            // where prev_unit_vec is negative. Used later to compute maximum junction speed.
            junction_cos_theta -= pl.previous_unit_vec[idx] * unit_vec[idx];
        }
    }

    // TODO: Need to check this method handling zero junction speeds when starting from rest.
    // Not size == 0 as we've added a block by this point.
    if (plan_buffer.size == 1)
    {
        // Initialize block entry speed as zero. Assume it will be starting from rest. Planner will correct this later.
        block->entry_speed_square = 0.0;
        block->max_junction_speed_square = 0.0; // Starting from rest. Enforce start from zero velocity.
    } else
    {
        /*
            Compute maximum allowable entry speed at junction by centripetal acceleration approximation.
            Let a circle be tangent to both previous and current path line segments, where the junction
            deviation is defined as the distance from the junction to the closest edge of the circle,
            colinear with the circle center. The circular segment joining the two paths represents the
            path of centripetal acceleration. Solve for max velocity based on max acceleration about the
            radius of the circle, defined indirectly by junction deviation. This may be also viewed as
            path width or max_jerk in the previous Grbl version. This approach does not actually deviate
            from path, but used as a robust way to compute cornering speeds, as it takes into account the
            nonlinearities of both the junction angle and junction velocity.

            NOTE: If the junction deviation value is finite, Grbl executes the motions in an exact path
            mode (G61). If the junction deviation value is zero, Grbl will execute the motion in an exact
            stop mode (G61.1) manner. In the future, if continuous mode (G64) is desired, the math here
            is exactly the same. Instead of motioning all the way to junction point, the machine will
            just follow the arc circle defined here. The Arduino doesn't have the CPU cycles to perform
            a continuous mode path, but ARM-based microcontrollers most certainly do.

            NOTE: The max junction speed is a fixed value, since machine acceleration limits cannot be
            changed dynamically during operation nor can the line move geometry. This must be kept in
            memory in the event of a feedrate override changing the nominal speeds of blocks, which can
            change the overall maximum entry speed conditions of all blocks.
        */
        // NOTE: Computed without any expensive trig, sin() or acos(), by trig half angle identity of cos(theta).
        if (junction_cos_theta > 0.999999)
        {
            //  For a 0 degree acute junction, just set minimum junction speed.
            block->max_junction_speed_square = MINIMUM_JUNCTION_SPEED*MINIMUM_JUNCTION_SPEED;
        } else
        {
            junction_cos_theta = fmaxf(junction_cos_theta,-0.999999); // Check for numerical round-off to avoid divide by zero.
            float sin_theta_d2 = sqrtf(0.5*(1.0-junction_cos_theta)); // Trig half angle identity. Always positive.

            // The calculation is:
            // sin(theta/2) = r / (r + junc_dev)
            // Therefore: r = (junc_dev * sin(theta/2)) / (1 - sin(theta/2))
            // a_c = v^2 / r

            // TODO: Technically, the acceleration used in calculation needs to be limited by the minimum of the
            // two junctions. However, this shouldn't be a significant problem except in extreme circumstances.
            block->max_junction_speed_square = fmaxf(MINIMUM_JUNCTION_SPEED*MINIMUM_JUNCTION_SPEED,
                                        (block->acceleration * junction_deviation * sin_theta_d2)/(1.0-sin_theta_d2) );

        }
    }

    // Store block nominal speed
    block->nominal_speed_square = feed_rate*feed_rate; // (mm/min). Always > 0

    // Compute the junction maximum entry based on the minimum of the junction speed and neighboring nominal speeds.
    block->max_entry_speed_square = fminf(block->max_junction_speed_square,
                                    fminf(block->nominal_speed_square,pl.previous_nominal_speed_square));

    // Update previous path unit_vector and nominal speed (squared)
    memcpy(pl.previous_unit_vec, unit_vec, sizeof(unit_vec)); // pl.previous_unit_vec[] = unit_vec[]
    pl.previous_nominal_speed_square = block->nominal_speed_square;

    // Update planner position
    memcpy(pl.position_steps, target_steps, sizeof(target_steps)); // pl.position[] = target_steps[]

    return;
}

// Optimisation variable so we can loop through less of the plan block buffer.
uint8_t block_buffer_planned;

bool planner_recalculate()
{
    // Bail. Can't do anything with one only one plan-able block but make sure to move the `block_buffer_planned`
    // index along.
    if (plan_buffer.size == 1)
    {
        block_buffer_planned = buffer_earliest_filled_entry(PLAN_BUFFER);
        return false;
    }

    return planner_recalculate_reverse_pass() | planner_recalculate_forward_pass();
}

bool planner_recalculate_reverse_pass()
{
	bool should_update_st = false;

    // Reverse Pass: Coarsely maximize all possible deceleration curves back-planning from the last
    // block in buffer. Cease planning when the last optimal planned or tail pointer is reached.
    // NOTE: Forward pass will later refine and correct the reverse pass to create an optimal plan.
    float entry_speed_square;
    ring_buffer_idx_t block_index = buffer_latest_filled_entry(PLAN_BUFFER);
    plan_block_t *next;
    plan_block_t *current = &plan_buffer.buf[block_index];

    // Calculate maximum entry speed for last block in buffer, where the exit speed is always zero.
    current->entry_speed_square = fmin(current->max_entry_speed_square, 2*current->acceleration*current->millimeters);

    block_index = buffer_decrement_index(PLAN_BUFFER, block_index);
    if (block_index == block_buffer_planned)
    {   // Only two plannable blocks in buffer. Reverse pass complete.
        // Check if the first block is the tail. If so, notify stepper to update its current parameters.
        if (block_index == plan_buffer.read_idx)
        {
            should_update_st = true;
        }
    } else
    {   // Three or more plan-able blocks.
    	// The `block_buffer_planned` variable could be stale if a block has been picked.
    	if (!buffer_is_valid_entry(PLAN_BUFFER, block_buffer_planned))
    	{
    		block_buffer_planned = buffer_earliest_filled_entry(PLAN_BUFFER);
    	}

        while (block_index != block_buffer_planned)
        {
            next = current;
            current = &plan_buffer.buf[block_index];

            // Check if current block is the tail block(=planned block). If so, update current stepper parameters.
            if (block_index == plan_buffer.read_idx)
            {
                should_update_st = true;
            }

            // Compute maximum entry speed decelerating over the current block from its exit speed.
            entry_speed_square = next->entry_speed_square + 2*current->acceleration*current->millimeters;
            current->entry_speed_square = fmin(entry_speed_square, current->max_entry_speed_square);

            block_index = buffer_decrement_index(PLAN_BUFFER, block_index);
        }
    }

    return should_update_st;
}

bool planner_recalculate_forward_pass()
{
	bool should_update_st = false;

    // Reverse Pass: Coarsely maximize all possible deceleration curves back-planning from the last
    // block in buffer. Cease planning when the last optimal planned or tail pointer is reached.
    // NOTE: Forward pass will later refine and correct the reverse pass to create an optimal plan.
    float entry_speed_square;
    plan_block_t *next;
    plan_block_t *current;

    // Forward Pass: Forward plan the acceleration curve from the planned pointer onward.
    // Also scans for optimal plan breakpoints and appropriately updates the planned pointer.
    next = &plan_buffer.buf[block_buffer_planned]; // Begin at buffer start
    ring_buffer_idx_t block_index = buffer_increment_index(PLAN_BUFFER, block_buffer_planned);
    ring_buffer_idx_t last_filled_entry = buffer_latest_filled_entry(PLAN_BUFFER);
    while (block_index != last_filled_entry)
    {
        current = next;
        next = &plan_buffer.buf[block_index];

        // Any acceleration detected in the forward pass automatically moves the optimal planned
        // pointer forward, since everything before this is all optimal. In other words, nothing
        // can improve the plan from the buffer tail to the planned pointer by logic.
        if (current->entry_speed_square < next->entry_speed_square)
        {
            entry_speed_square = current->entry_speed_square + 2*current->acceleration*current->millimeters;
            // If true, current block is full-acceleration and we can move the planned pointer forward.
            if (entry_speed_square < next->entry_speed_square)
            {
                next->entry_speed_square = entry_speed_square; // Always <= max_entry_speed_sqr. Backward pass sets this.
                block_buffer_planned = block_index; // Set optimal plan pointer.
            }
        }

        // Any block set at its maximum entry speed also creates an optimal plan up to this
        // point in the buffer. When the plan is bracketed by either the beginning of the
        // buffer and a maximum entry speed or two maximum entry speeds, every block in between
        // cannot logically be further improved. Hence, we don't have to recompute them anymore.
        if (next->entry_speed_square == next->max_entry_speed_square)
        {
            block_buffer_planned = block_index;
        }
        current->exit_speed_square = next->entry_speed_square;
        block_index = buffer_increment_index(PLAN_BUFFER, block_index);
    }

    current = next;
    next = &plan_buffer.buf[block_index];
    current->exit_speed_square = next->entry_speed_square;

    return should_update_st;
}
