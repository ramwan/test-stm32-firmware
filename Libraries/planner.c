#include "planner.h"

float junction_deviation = DEFAULT_JUNCTION_DEVIATION;
float dt_segment = (1.0 / DEFAULT_ACCELERATION_TICKS_PER_SECOND); // (sec/segment)

planner_t pl;
planner_statistics_t planner_stats;
plan_block_t *pl_block;
st_prep_t prep;

void planner_init()
{
    memset(&pl, 0, sizeof(planner_t));
    memset(&planner_stats, 0, sizeof(planner_statistics_t));
    block_buffer_planned = 0;
    plan_buffer_init();
    stepper_prep_init();
}

void stepper_prep_init()
{
    memset(&prep, 0, sizeof(prep));
    pl_block = NULL;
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
Plan_StatusTypeDef plan_buffer_line_timed(float target[N_AXIS], float feed_rate, bool rapid_move)
{
	uint32_t total;
	uint32_t start = DWT->CYCCNT;
	Plan_StatusTypeDef ret = plan_buffer_line(target, feed_rate, rapid_move);
	uint32_t end = DWT->CYCCNT;
	if (end < start) { total = (UINT_MAX - start) + end; }
	else { total = end - start; }

	update_statistics(&planner_stats.plan_stats, total);
	return ret;
}
#endif
Plan_StatusTypeDef plan_buffer_line(float target[N_AXIS], float feed_rate, bool rapid_move)
{
    // Validate that all target values are less than the maximum bounds.
    if (target[X_AXIS] > MOTOR_MAX_X_MM || target[Y_AXIS] > MOTOR_MAX_Y_MM || target[Z_AXIS] > MOTOR_MAX_Z_MM)
    {
        return PLAN_BUFFER_TARGET_OOB;
    }

    plan_block_t *block = (plan_block_t*)buffer_write_entry(PLAN_BUFFER);
    if (block == NULL) { return PLAN_BUFFER_FULL; }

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
            block->direction_bits |= (1 << idx);
        }

        // Incrementally compute total move distance by Euclidean norm. First add square of each term.
        block->millimeters += delta_mm*delta_mm;
    }
    // EXPENSIVE CALL
    block->millimeters = sqrtf(block->millimeters); // Complete millimeters calculation with sqrt()

    // Bail if this is a zero-length block. Highly unlikely to occur.
    if (block->step_event_count == 0) { return PLAN_BUFFER_SUCCESS; }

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

    return PLAN_BUFFER_SUCCESS;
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

bool prep_pl_block(bool motion_locked_out)
{
	// Check if we need to fill the buffer.
	// Determine if we need to load a new planner block or if the block has been replanned.
	bool new_pl_block = false;
	if (pl_block == NULL)
	{
		pl_block = (plan_block_t*)buffer_peak_entry(PLAN_BUFFER); // Query planner for a queued block
		// No planner blocks. Exit.
		if (pl_block == NULL) { return false; }
		// Empty block with no movement, skip it.
		if (pl_block->step_event_count == 0)
		{
			buffer_get_entry(PLAN_BUFFER);
			pl_block = NULL;
			return false;
		}
		new_pl_block = true;

		// Check if the segment buffer completed the last planner block. If so, load the Bresenham
		// data for the block. If not, we are still mid-block and the velocity profile was updated.
		if (prep.flag_partial_block)
		{
			prep.flag_partial_block = false; // Reset flag
			// Retain everything rather than resetting it as in the other branch below.
		} else
		{
			// Initialize segment buffer data for generating the segments.
			prep.steps_remaining = (float)pl_block->step_event_count;
			prep.step_per_mm = prep.steps_remaining/pl_block->millimeters;

			prep.dt_remainder = 0.0; // Reset for new planner block

			if (motion_locked_out)
			{
				// Override planner block entry speed and enforce deceleration during feed hold.
				prep.current_speed = prep.exit_speed;
				pl_block->entry_speed_square = prep.exit_speed*prep.exit_speed;
			} else
			{
				prep.current_speed = sqrtf(pl_block->entry_speed_square);
			}
		}

		// Compute the velocity profile of a new planner block based on its entry and exit
		// speeds, or recompute the profile of a partially-completed planner block if the
		// planner has updated it. For a commanded forced-deceleration, such as from a feed
		// hold, override the planner velocities and decelerate to the target exit speed.
		prep.mm_complete = 0.0; // Default velocity profile complete at 0.0mm from end of block.
		float inv_2_accel = 0.5/pl_block->acceleration;
		if (motion_locked_out) // [Forced Deceleration to Zero Velocity]
		{
			// Compute velocity profile parameters for a feed hold in-progress. This profile overrides
			// the planner block profile, enforcing a deceleration to zero speed.
			prep.ramp_type = RAMP_DECEL;
			// Compute decelerate distance relative to end of block.
			float decel_dist = pl_block->millimeters - inv_2_accel*pl_block->entry_speed_square;
			if (decel_dist < 0.0)
			{
				// Deceleration through entire planner block. End of feed hold is not in this block.
				prep.exit_speed = sqrtf(pl_block->entry_speed_square-2*pl_block->acceleration*pl_block->millimeters);
			} else
			{
				prep.mm_complete = decel_dist; // End of feed hold.
				prep.exit_speed = 0.0;
			}
		} else // [Normal Operation]
		{
			// Compute or recompute velocity profile parameters of the prepped planner block.
			prep.ramp_type = RAMP_ACCEL; // Initialize as acceleration ramp.
			prep.accelerate_until = pl_block->millimeters;
			prep.exit_speed = sqrtf(pl_block->exit_speed_square);
			float exit_speed_sqr = pl_block->exit_speed_square;
			float intersect_distance = 0.5*(pl_block->millimeters+inv_2_accel*(pl_block->entry_speed_square-exit_speed_sqr));
			if (intersect_distance > 0.0) {
				if (intersect_distance < pl_block->millimeters) { // Either trapezoid or triangle types
					// NOTE: For acceleration-cruise and cruise-only types, following calculation will be 0.0.
					prep.decelerate_after = inv_2_accel*(pl_block->nominal_speed_square-exit_speed_sqr);
					if (prep.decelerate_after < intersect_distance)
					{ // Trapezoid type
						prep.maximum_speed = sqrtf(pl_block->nominal_speed_square);
						if (pl_block->entry_speed_square == pl_block->nominal_speed_square)
						{
							// Cruise-deceleration or cruise-only type.
							prep.ramp_type = RAMP_CRUISE;
						} else
						{
							// Full-trapezoid or acceleration-cruise types
							prep.accelerate_until -= inv_2_accel*(pl_block->nominal_speed_square-pl_block->entry_speed_square);
						}
					} else
					{ // Triangle type
						prep.accelerate_until = intersect_distance;
						prep.decelerate_after = intersect_distance;
						prep.maximum_speed = sqrtf(2.0*pl_block->acceleration*intersect_distance+exit_speed_sqr);
					}
				} else
				{ // Deceleration-only type
					prep.ramp_type = RAMP_DECEL;
					// prep.decelerate_after = pl_block->millimeters;
					prep.maximum_speed = prep.current_speed;
				}
			} else
			{ // Acceleration-only type
				prep.accelerate_until = 0.0;
				// prep.decelerate_after = 0.0;
				prep.maximum_speed = prep.exit_speed;
			}
		}
	}
	return new_pl_block;
}

stepper_block_profile_prep_t prep_stepper_block_profile()
{
	/*------------------------------------------------------------------------------------
		Compute the average velocity of this new segment by determining the total distance
	traveled over the segment time `dt_segment`. We need the average velocity because the pwm
	signal is generated for a time period rather than being recalculated every single tick.
		The following code first attempts to create a full segment based on the current ramp
	conditions. If the segment time is incomplete when terminating at a ramp state change,
	the code will continue to loop through the progressing ramp states to fill the remaining
	segment execution time. However, if an incomplete segment terminates at the end of the
	velocity profile, the segment is considered completed despite having a truncated execution
	time less than `dt_segment`.
		The velocity profile is always assumed to progress through the ramp sequence:
	acceleration ramp, cruising state, and deceleration ramp. Each ramp's travel distance
	may range from zero to the length of the block. Velocity profiles can end either at
	the end of planner block (typical) or mid-block at the end of a forced deceleration,
	such as from a feed hold.
	*/
	float dt_max = dt_segment; // Maximum segment time
	float dt = 0.0; // Initialize segment time
	float time_var = dt_max; // Time worker variable - remaining time in segment.
	float mm_var; // mm-Distance worker variable - remaining distance in segment.
	float speed_var; // Speed worker variable - denotes the speed of the segment.
	float mm_remaining = pl_block->millimeters; // New segment distance from end of block.
	float minimum_mm = mm_remaining - REQ_MM_INCREMENT_SCALAR; // Guarantee at least one step.
	if (minimum_mm < 0.0) { minimum_mm = 0.0; }

	do {
		switch (prep.ramp_type) {
			case RAMP_ACCEL:
				// NOTE: Acceleration ramp only computes during the first iterations of this do-while loop.
				speed_var = pl_block->acceleration*time_var;
				mm_remaining -= time_var*(prep.current_speed + 0.5*speed_var);
				if (mm_remaining < prep.accelerate_until)
				{   // End of acceleration ramp.
					// Acceleration-cruise, acceleration-deceleration ramp junction, or end of block.
					mm_remaining = prep.accelerate_until; // NOTE: 0.0 at EOB
					time_var = 2.0*(pl_block->millimeters - mm_remaining)/(prep.current_speed + prep.maximum_speed);
					if (mm_remaining == prep.decelerate_after)
					{
						prep.ramp_type = RAMP_DECEL;
					} else
					{
						prep.ramp_type = RAMP_CRUISE;
					}
					prep.current_speed = prep.maximum_speed;
				} else
				{ // Acceleration only.
					prep.current_speed += speed_var;
				}
				break;
			case RAMP_CRUISE:
				// NOTE: mm_var used to retain the last mm_remaining for incomplete segment time_var calculations.
				// NOTE: If maximum_speed*time_var value is too low, round-off can cause mm_var to not change. To
				//   prevent this, simply enforce a minimum speed threshold in the planner.
				mm_var = mm_remaining - prep.maximum_speed*time_var;
				if (mm_var < prep.decelerate_after)
				{ // End of cruise.
					// Cruise-deceleration junction or end of block.
					time_var = (mm_remaining - prep.decelerate_after)/prep.maximum_speed;
					mm_remaining = prep.decelerate_after; // NOTE: 0.0 at EOB
					prep.ramp_type = RAMP_DECEL;
				} else
				{ // Cruising only.
					mm_remaining = mm_var;
				}
				break;
			default: // case RAMP_DECEL:
				// NOTE: mm_var used as a misc worker variable to prevent errors when near zero speed.
				speed_var = pl_block->acceleration*time_var; // Used as delta speed (mm/min)
				if (prep.current_speed > speed_var)
				{   // Check if at or below zero speed.
					// Compute distance from end of segment to end of block.
					mm_var = mm_remaining - time_var*(prep.current_speed - 0.5*speed_var); // (mm)
					if (mm_var > prep.mm_complete)
					{   // Deceleration only.
						mm_remaining = mm_var;
						prep.current_speed -= speed_var;
						break; // Segment complete. Exit switch-case statement. Continue do-while loop.
					}
				} // End of block or end of forced-deceleration.
				time_var = 2.0*(mm_remaining-prep.mm_complete)/(prep.current_speed+prep.exit_speed);
				mm_remaining = prep.mm_complete;
		}

		dt += time_var; // Add computed ramp time to total segment time.
		if (dt < dt_max)
		{
			time_var = dt_max - dt;
		} else // **Incomplete** At ramp junction.
		{
			if (mm_remaining > minimum_mm)
			{   // Check for very slow segments with zero steps.
				// Increase segment time to ensure at least one step in segment. Override and loop
				// through distance calculations until minimum_mm or mm_complete.
				dt_max += dt_segment;
				time_var = dt_max - dt;
			} else
			{
				break; // **Complete** Exit loop. Segment execution time maxed.
			}
		}
	} while (mm_remaining > prep.mm_complete); // **Complete** Exit loop. Profile complete.

	stepper_block_profile_prep_t ret = {.mm_remaining=mm_remaining, .dt=dt};
	return ret;
}

prep_segment_data_return_t prep_segment_data(stepper_block_profile_prep_t profile_prep_vals, bool motion_locked_out)
{
	prep_segment_data_return_t ret = {.prep_segment=NULL, .steps_remaining = 0.0, .gen_segment=false};

	// Initialize new segment
	ret.prep_segment = (segment_t*)buffer_write_entry(SEGMENT_BUFFER);
	// Our buffer is full.
	if (ret.prep_segment == NULL) { return ret; }

	// Prepare and copy Bresenham algorithm segment data from the new planner block, so that
	// when the segment buffer completes the planner block, it may be discarded when the
	// segment buffer finishes the prepped block, but the stepper ISR is still executing it.

	// Set the direction bits to the relevant port bit.
	ret.prep_segment->direction_bits = pl_block->direction_bits << X_AXIS;
	ret.prep_segment->direction_bits = pl_block->direction_bits << Y_AXIS;
	ret.prep_segment->direction_bits = pl_block->direction_bits << Z_AXIS;
	memcpy(ret.prep_segment->steps, pl_block->steps, sizeof(float)*3);
	ret.prep_segment->step_event_count = pl_block->step_event_count;

	/* -----------------------------------------------------------------------------------
	Compute segment step rate, steps to execute, and apply necessary rate corrections.
	NOTE: Steps are computed by direct scalar conversion of the millimeter distance
	remaining in the block, rather than incrementally tallying the steps executed per
	segment. This helps in removing floating point round-off issues of several additions.
	However, since floats have only 7.2 significant digits, long moves with extremely
	high step counts can exceed the precision of floats, which can lead to lost steps.
	Fortunately, this scenario is highly unlikely and unrealistic in CNC machines
	supported by Grbl (i.e. exceeding 10 meters axis travel at 200 step/mm).
	*/

	ret.steps_remaining = prep.step_per_mm*profile_prep_vals.mm_remaining; // Convert mm_remaining to steps for future segments
	float n_steps_remaining = ceilf(ret.steps_remaining); // Round-up current steps remaining after this segment
	float last_n_steps_remaining = ceilf(prep.steps_remaining); // Round-up last steps remaining from previous segment
	ret.prep_segment->n_step = last_n_steps_remaining-n_steps_remaining; // Compute number of steps to execute this segment

	// Bail if we are at the end of a feed hold and don't have a step to execute.
	if (ret.prep_segment->n_step == 0 && motion_locked_out)
	{
		// Less than one step to decelerate to zero speed, but already very close.
		prep.current_speed = 0.0; // NOTE: (=0.0) Used to indicate completed segment calcs for hold.
		prep.dt_remainder = 0.0;
		prep.steps_remaining = n_steps_remaining;
		pl_block->millimeters = prep.steps_remaining/prep.step_per_mm; // Update with full steps.
		return ret; // Segment not generated, but current step data still retained.
	}

	// Compute segment step rate. Since steps are integers and mm distances traveled are not,
	// the end of every segment can have a partial step of varying magnitudes that are not
	// executed, because the stepper ISR requires whole steps due to the AMASS algorithm. To
	// compensate, we track the time to execute the previous segment's partial step and simply
	// apply it with the partial step distance to the current segment, so that it minutely
	// adjusts the whole segment rate to keep step output exact. These rate adjustments are
	// typically very small and do not adversely effect performance, but ensures that Grbl
	// outputs the exact acceleration and velocity profiles as computed by the planner.
	profile_prep_vals.dt += prep.dt_remainder; // Apply previous segment partial step execute time
	// Compute adjusted step rate inverse to account for float -> int truncations from the previous segment.
	float inv_rate = profile_prep_vals.dt/(last_n_steps_remaining - ret.steps_remaining);
	prep.dt_remainder = (n_steps_remaining - ret.steps_remaining)*inv_rate; // Update segment partial step time

	// Compute CPU cycles per step for the prepped segment.
	uint32_t cycles = ceil( F_TIM_CLK * inv_rate ); // (cycles/step)
	uint32_t cycles_per_duty_cycle = STEPPER_PULSE_MICROSECONDS * TICKS_PER_MICROSECOND;

	// STM32 details:
	// - Duty cycle will vary if our driver pulse time is fixed. This is going to be STEPPER_PULSE_MICROSECONDS / profile_prep_vals.dt
	// - Pulse timing will vary from segment to segment. The time between pwm pulse starts is given by `cycles`.
	// - The shortest tick period is F_TIME_CLK / MOTOR_MAX_SPEED_STEPS_SEC (eg. for 64MHz, 50_000 steps/sec, shortest period is 1280 clock cycles.
	//   Each stepper pulse is STEPPER_PULSE_MICROSECONDS * TICKS_PER_MICROSECOND (Eg. 10ms pulse, 64 ticks/ms, 640 ticks).

	// Compute step timing and timer prescalar for normal step generation.
	if (cycles < (1UL << 16)) { // < 65536  (4.1ms @ 16MHz)
		ret.prep_segment->prescaler = 0; // prescaler: 1
		ret.prep_segment->cycles_per_tick = cycles;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle;
	} else if (cycles < (1UL << 19)) { // < 524288 (32.8ms@16MHz)
		ret.prep_segment->prescaler = 7; // prescaler: 8
		ret.prep_segment->cycles_per_tick = cycles >> 3;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle >> 3;
	} else {
		ret.prep_segment->prescaler = 63; // prescaler: 64
		if (cycles < (1UL << 22))
		{ // < 4194304 (262ms@16MHz)
			ret.prep_segment->cycles_per_tick =  cycles >> 6;
		} else
		{ // Just set the slowest speed possible. (Around 4 step/sec.)
			ret.prep_segment->cycles_per_tick = 0xffff;
		}
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle >> 6;
	}

	ret.gen_segment = true;
	return ret;
}

void prep_stepper_buffer(bool motion_locked_out)
{
	//
	bool new_pl_block = prep_pl_block(motion_locked_out);
	if (pl_block == NULL) { return; }

    //
    stepper_block_profile_prep_t profile_prep_vals = prep_stepper_block_profile();

    //
    prep_segment_data_return_t psd = prep_segment_data(profile_prep_vals, motion_locked_out);
    if (!psd.gen_segment) { return; }
    psd.prep_segment->new_pl_block = new_pl_block;

    // Setup initial conditions for next segment.
    if (profile_prep_vals.mm_remaining > prep.mm_complete)
    {
        // Normal operation. Block incomplete. Distance remaining in block to be executed.
        pl_block->millimeters = profile_prep_vals.mm_remaining;
        prep.steps_remaining = psd.steps_remaining;
    } else
    {
        // End of planner block or forced-termination. No more distance to be executed.
        if (profile_prep_vals.mm_remaining > 0.0)
        {   // At end of forced-termination.
            // Reset prep parameters for resuming and then bail. Allow the stepper ISR to complete
            // the segment queue, where realtime protocol will set new state upon receiving the
            // cycle stop flag from the ISR. Prep_segment is blocked until then.
            prep.current_speed = 0.0; // NOTE: (=0.0) Used to indicate completed segment calcs for hold.
            prep.dt_remainder = 0.0;
            prep.steps_remaining = ceilf(psd.steps_remaining);
            pl_block->millimeters = prep.steps_remaining/prep.step_per_mm; // Update with full steps.
            return; // Bail!
        } else
        {   // End of planner block
            // The planner block is complete. All steps are set to be executed in the segment buffer.
            buffer_get_entry(PLAN_BUFFER); // Result is same as call to `buffer_peak_entry`.
            pl_block = NULL; // Set pointer to indicate check and load next planner block.
        }
    }
}
