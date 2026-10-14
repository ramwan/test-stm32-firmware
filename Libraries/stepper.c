#include "stepper.h"

stepper_t st;
st_prep_t prep;
plan_block_t *pl_block = NULL;
float dt_segment = (1.0 / DEFAULT_ACCELERATION_TICKS_PER_SECOND); // (sec/segment)

TIM_HandleTypeDef *_htim;

void st_init(TIM_HandleTypeDef *htim)
{
	_htim = htim;

	memset(&st, 0, sizeof(stepper_t));
	memset(&prep, 0, sizeof(st_prep_t));
	pl_block = NULL;
	segment_buffer_init();
}

void prep_stepper_buffer(bool motion_locked_out)
{
	// TODO: check for state motion locked out
	if (motion_locked_out && prep.current_speed == 0.0)
	{
		return;
	}

	while (segment_buffer.size < SEGMENT_BUFFER_SIZE && plan_buffer.size > 0)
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
		if (prep.flag_block_complete)
		{
			prep.flag_block_complete = false; // Reset flag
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
	ret.prep_segment->direction_bits = pl_block->direction_bits;
	memcpy(ret.prep_segment->steps, pl_block->steps, sizeof(float)*N_AXIS);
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
	// - Advanced timer is a 16bit counter, meaning max it can count to is 65535
	// - Duty cycle will vary if our driver pulse time is fixed. This is going to be STEPPER_PULSE_MICROSECONDS / profile_prep_vals.dt
	// - Pulse timing will vary from segment to segment. The time between pwm pulse starts is given by `cycles`.
	// - The shortest tick period is F_TIME_CLK / MOTOR_MAX_SPEED_STEPS_SEC (eg. for 64MHz, 50_000 steps/sec, shortest period is 1280 clock cycles.
	//   Each stepper pulse is STEPPER_PULSE_MICROSECONDS * TICKS_PER_MICROSECOND (Eg. 10ms pulse, 64 ticks/ms, 640 ticks).

	// Compute step timing and timer prescalar for normal step generation.
	// We should be operating within the first 3 or 4 branches. Any cycle times longer than that will probably be problematic.
	if (cycles < (1UL << 16)) { // < 65536  (1.024ms @ 64MHz)
		ret.prep_segment->prescaler = 0; // prescaler: 1
		ret.prep_segment->cycles_per_pulse = cycles;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle;
	} else if (cycles < (1UL << 19)) { // < 524288 (8.192ms @ 64MHz)
		ret.prep_segment->prescaler = 7; // prescaler: 8
		ret.prep_segment->cycles_per_pulse = cycles >> 3;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle >> 3;
	} else if (cycles < (1UL << 22)) { // < 4194304 (65.536ms @ 64MHz)
		ret.prep_segment->prescaler = 11; // prescaler: 12
		ret.prep_segment->cycles_per_pulse = cycles >> 6;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle >> 6;
	} else if (cycles < (1UL << 25)) { // < 33554431 (524.288ms @ 64MHz)
		ret.prep_segment->prescaler = 15; // prescaler: 16
		ret.prep_segment->cycles_per_pulse = cycles >> 9;
		ret.prep_segment->cycles_per_duty_cycle = cycles_per_duty_cycle >> 9;
	} else if (cycles < (1UL << 28)) { // <  268435455 (4.194s @ 64MHz)
		ret.prep_segment->prescaler = 19; // prescaler: 20
		ret.prep_segment->cycles_per_pulse = cycles >> 12;
		ret.prep_segment->cycles_per_duty_cycle = 1;
	} else { // max uint32_t, 4294967295 (67.109s @ 64MHz)
		ret.prep_segment->prescaler = 23; // prescaler: 24
		ret.prep_segment->cycles_per_pulse = cycles >> 15;
		ret.prep_segment->cycles_per_duty_cycle = 1;
	}

	ret.gen_segment = true;
	return ret;
}

void st_update_plan_block_parameters()
{
    if (pl_block != NULL) // Ignore if at start of a new block.
    {
        prep.flag_block_complete = true;
        pl_block->entry_speed_square = prep.current_speed*prep.current_speed; // Update entry speed.
        pl_block = NULL; // Flag st_prep_segment() to load new velocity profile.
    }
}

void st_wake_up()
{
    if (!(state.state & (STATE_CYCLE | STATE_HOMING))) return;

	// Normal operation
	// Set step pulse time. Ad hoc computation from oscilloscope. <-- GRBL comment.
	// st.step_pulse_time = -(((STEPPER_PULSE_MICROSECONDS-2)*TICKS_PER_MICROSECOND) >> 3);
	// bit_true(STEP_ENABLE_PORT, bit(STEP_ENABLE_BIT));

    if (st.exec_segment == NULL)
    {
    	// Anything in the buffer? If so, load and initialize next step segment.
		segment_t *seg = (segment_t*)buffer_peak_entry(SEGMENT_BUFFER);
		if (seg != NULL)
		{
			if (seg == NULL)
			{
				st_go_idle();
				return;
			}
			// Initialize new step segment and load number of steps to execute
			st.exec_segment = seg;

			// Set timer prescaler
			_htim->Instance->PSC = st.exec_segment->prescaler;

			// Initialize step segment timing per step and load number of steps to execute.
			_htim->Instance->CCR1 = st.exec_segment->cycles_per_pulse;
			_htim->Instance->CCR2 = st.exec_segment->cycles_per_duty_cycle;
			st.step_count = st.exec_segment->n_step; // NOTE: Can sometimes be zero when moving slow.

			// If the new segment starts a new planner block, re-initialise the counters.
			if (st.exec_segment->new_pl_block)
			{
				// We track the step event count manually rather than using the RCR register as `step_event_count`
				// is 32bits and the RCR register is only 16bits.
				st.counter_x = st.counter_y = st.counter_z = seg->step_event_count;
			}
			st.dir_outbits = seg->direction_bits;

			st.counter_x += st.exec_segment->steps[X_AXIS];
			if (st.counter_x > st.exec_segment->step_event_count)
			{
				st.counter_x -= st.exec_segment->step_event_count;
				if (bit_istrue(st.exec_segment->direction_bits, bit(X_AXIS)))
				{
					state.position_steps[X_AXIS]--;
					HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
				} else
				{
					state.position_steps[X_AXIS]++;
					HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
				}
				HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
			}

			// Ensure that our new timer config values are used.
			_htim->Instance->EGR |= TIM_EGR_UG;
			// Start the timer.
			_htim->Instance->CNT = 0;
			_htim->Instance->ARR = 0xFFFF;
			HAL_TIM_OC_Start_IT(_htim, TIM_CHANNEL_1);
		    HAL_TIM_OC_Start_IT(_htim, TIM_CHANNEL_2);
		} else
		{
			// Segment buffer empty. Shutdown.
			st_go_idle();
			return; // Nothing to do but exit.
		}
    }
}

void st_go_idle()
{
	// Block and reset the timer.
	_htim->Instance->ARR = 0;
	_htim->Instance->CNT = 0;
	_htim->Instance->PSC = 0;
	_htim->Instance->EGR |= TIM_EGR_UG;

	// Ensure all our pins are reset.
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);

	state_set_idle();

	// Optional: disable motors.
	// bit_false(STEP_ENABLE_PORT, bit(STEP_ENABLE_BIT));
}


// Called each time an output compare is matched.
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
	{
		st.step_count--;

		// Nothing left to do for this segment.
		if (st.step_count <= 0)
		{
			st.exec_segment = NULL;
			buffer_get_entry(SEGMENT_BUFFER);

			HAL_TIM_OC_Stop_IT(_htim, TIM_CHANNEL_1);
			HAL_TIM_OC_Stop_IT(_htim, TIM_CHANNEL_2);
		} else
		{
			st.counter_x += st.exec_segment->steps[X_AXIS];
			if (st.counter_x > st.exec_segment->step_event_count)
			{
				st.counter_x -= st.exec_segment->step_event_count;
				if (bit_istrue(st.exec_segment->direction_bits, bit(X_AXIS)))
				{
					state.position_steps[X_AXIS]--;
					HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
				} else
				{
					state.position_steps[X_AXIS]++;
					HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
				}

				HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
			}

			// Reset the counter to start the next pulse.
			_htim->Instance->CNT = 0;
		}
	} else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
	{
		HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
	}
}
