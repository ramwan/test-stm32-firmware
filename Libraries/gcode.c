#include "gcode.h"

parser_state_t gc_state;
parser_block_t gc_block;
statistics_t gc_stats;
uint8_t axis_command;

void gc_init()
{
	memset(&gc_state, 0, sizeof(parser_state_t));
	memset(&gc_block, 0, sizeof(parser_block_t));
	memset(&gc_stats, 0, sizeof(statistics_t));
	axis_command = AXIS_COMMAND_NONE;
}

#ifndef _TEST_
Gcode_StatusTypeDef gc_parse_line_timed(char *line)
{
	uint32_t total;
	uint32_t start = DWT->CYCCNT;
	Gcode_StatusTypeDef ret = gc_parse_line(line);
	uint32_t end = DWT->CYCCNT;
	if (end < start) { total = (UINT_MAX - start) + end; }
	else { total = end - start; }

	update_statistics(&gc_stats, total);
	return ret;
}
#endif

// TODO: time this function call with HAL_GetTick
Gcode_StatusTypeDef gc_parse_line(char *line)
{
    /* -------------------------------------------------------------------------------------
    STEP 1: Initialize parser block struct and copy current g-code state modes. The parser
    updates these modes and commands as the block line is parser and will only be used and
    executed after successful error-checking. The parser block struct also contains a block
    values struct, word tracking variables, and a non-modal commands tracker for the new
    block. This struct contains all of the necessary information to execute the block.*/

    memset(&gc_block, 0, sizeof(parser_block_t)); // Initialize the parser block struct.
    memcpy(&gc_block.modal, &gc_state.modal, sizeof(gc_modal_t)); // Copy current modes

    axis_command = AXIS_COMMAND_NONE;

    // Initialize bitflag tracking variables for axis indices compatible operations.
    uint8_t axis_words = 0; // XYZR tracking

    // Initialize command and value words variables. Tracks words contained in this block.
    uint16_t command_words = 0; // G and M command words. Also used for modal group violations.
    uint16_t value_words = 0; // Value words.

    /* -------------------------------------------------------------------------------------
    STEP 2: Import all g-code words in the block line. A g-code word is a letter followed by
    a number, which can either be a 'G'/'M' command or sets/assigns a command value. Also,
    perform initial error-checks for command word modal group violations, for any repeated
    words, and for negative values set for the value words F, N, P, and S. */

    uint8_t word_bit; // Bit-value for assigning tracking variables
    uint8_t char_counter = 0;
    char letter;
    int32_t int_value;
    float value;

    while (line[char_counter] != 0 && char_counter < MESSAGE_MAX_SIZE)
    {
		// Import the next g-code word, expecting a letter followed by a value. Otherwise, error out.
		letter = line[char_counter];
		// TODO: handle comments
		if (letter == ' ') { char_counter++; continue; }
		if((letter < 'A') || (letter > 'Z')) { return GC_STATUS_NON_COMMAND_WORD; } // [Expected word letter]
		char_counter++;

		value = atof(&line[char_counter]);
		int_value = (int32_t)value;

		bool decimal_seen = false;
		while ((line[char_counter] >= '0' && line[char_counter] <= '9') || line[char_counter] == '.')
		{
			char_counter++;
			if (line[char_counter] == '.')
			{
				if (decimal_seen)
				{
					return GC_STATUS_INVALID_COMMAND_VALUE;
				}
				decimal_seen = true;
			}
		}

		switch (letter)
		{
		case 'G':
			gc_parse_g_command(int_value, &axis_command, &word_bit);
			if (command_words & word_bit) { return GC_STATUS_EXTRA_COMMAND_WORDS; }
			command_words |= word_bit;
			break;
		case 'M':
			gc_parse_m_command(int_value, &word_bit);
			if (command_words & word_bit) { return GC_STATUS_EXTRA_COMMAND_WORDS; }
			command_words |= word_bit;
			break;
		default:
			/* Non-Command Words: This initial parsing phase only checks for repeats of the remaining
			legal g-code words and stores their value. Error-checking is performed later since some
			words (I,J,K,L,P,R) have multiple connotations and/or depend on the issued commands. */
			switch(letter)
			{
				case 'F': word_bit = WORD_F; gc_block.values.f = value; break;
				case 'N': word_bit = WORD_N; gc_block.values.n = value; break;
				case 'P': word_bit = WORD_P; gc_block.values.p = value; break;
				case 'R': word_bit = WORD_R; gc_block.values.r = value; break;
				case 'S': word_bit = WORD_S; gc_block.values.s = value; break;
				case 'X': word_bit = WORD_X; gc_block.values.xyz[X_AXIS] = value; axis_words |= (1<<X_AXIS); break;
				case 'Y': word_bit = WORD_Y; gc_block.values.xyz[Y_AXIS] = value; axis_words |= (1<<Y_AXIS); break;
				case 'Z': word_bit = WORD_Z; gc_block.values.xyz[Z_AXIS] = value; axis_words |= (1<<Z_AXIS); break;
				default: return GC_STATUS_INVALID_WORD_LETTER;
			}

			if (bit_istrue(value_words, bit(word_bit))) { return GC_STATUS_DUPLICATE_VALUE; }
			// Check for invalid negative values for words F, N, P.
			// NOTE: Negative value check is done here simply for code-efficiency.
			if ( bit(word_bit) & (bit(WORD_F)|bit(WORD_N)|bit(WORD_P)|bit(WORD_S)) ) {
				if (value < 0) { return GC_STATUS_NEGATIVE_COMMAND_VALUE; } // [Word value cannot be negative]
			}
			value_words |= bit(word_bit); // Flag to indicate parameter assigned.
		}
	}
	// Parsing complete!

	/* -------------------------------------------------------------------------------------
	 STEP 3: Error-check all commands and values passed in this block. This step ensures all of
	 the commands are valid for execution and follows the NIST standard as closely as possible.
	 If an error is found, all commands and values in this block are dumped and will not update
	 the active system g-code modes. If the block is ok, the active system g-code modes will be
	 updated based on the commands of this block, and signal for it to be executed.

	 Also, we have to pre-convert all of the values passed based on the modes set by the parsed
	 block. There are a number of error-checks that require target information that can only be
	 accurately calculated if we convert these values in conjunction with the error-checking.
	 This relegates the next execution step as only updating the system g-code modes and
	 performing the programmed actions in order. The execution step should not require any
	 conversion calculations and would only require minimal checks necessary to execute.
	*/

	// [0. Non-specific/common error-checks and miscellaneous setup]:

	// Determine implicit axis command conditions. Axis words have been passed, but no explicit axis
	// command has been sent. If so, set axis command to current motion mode.
	if (axis_words && !axis_command) { return GC_STATUS_MISSING_AXIS_COMMAND; }

	// Check for valid line number N value.
	if (bit_istrue(value_words,bit(WORD_N)))
	{
		// Line number value cannot be less than zero (done) or greater than max line number.
		if (gc_block.values.n > GC_MAX_LINE_NUMBER) { return GC_STATUS_INVALID_LINE_NUMBER; } // [Exceeds max line number]
	}

	// Track for unused words at the end of error-checking.
	// NOTE: Single-meaning value words are removed all at once at the end of error-checking, because
	// they are always used when present. This was done to save a few bytes of flash. For clarity, the
	// single-meaning value words may be removed as they are used. Also, axis words are treated in the
	// same way. If there is an explicit/implicit axis command, XYZ words are always used and are
	// are removed at the end of error-checking.

	// [1. Set feed rate mode ]: G93 F word missing with G1 active, implicitly or explicitly. Feed rate
	//   is not defined after switching to G94 from G93.
	if (gc_block.modal.feed_rate == FEED_RATE_MODE_INVERSE_TIME) // = G93
	{
		// Missing F word check added here.
		if (axis_command == AXIS_COMMAND_MOTION_MODE) {
			if ((gc_block.modal.motion != MOTION_MODE_NONE) || (gc_block.modal.motion != MOTION_MODE_SEEK)) {
				if (bit_isfalse(value_words,bit(WORD_F))) { return GC_STATUS_UNDEFINED_FEED_RATE; }
			}
		}
	} else // G94
	{
		// - In units per mm mode: If F word passed, ensure value is in mm/min, otherwise push last state value.
		if (gc_state.modal.feed_rate == FEED_RATE_MODE_UNITS_PER_MIN) { // Last state is also G94
			if (bit_istrue(value_words,bit(WORD_F))) {
				if (gc_block.modal.units == UNITS_MODE_INCHES) { gc_block.values.f *= MM_PER_INCH; }
			} else {
				gc_block.values.f = gc_state.f; // Push last state feed rate
			}
		} // Else, switching to G94 from G93, so don't push last state feed rate. Its undefined or the passed F word value.
	}

	// [2. Laser power ]
	// Persist laser power if nothing was mentioned.
	if (bit_isfalse(value_words, bit(WORD_S)))
	{
		gc_block.values.s = gc_state.s;
	}
	if (gc_block.modal.laser != LASER_DISABLE)
	{
		bit_false(value_words,bit(WORD_S)); // Remove WORD_S in case we're in an M3/4 command.
	}


	// [3. Recoat command ]
	if (gc_block.non_modal_command == NON_MODAL_RECOAT)
	{
		if (bit_isfalse(value_words, bit(WORD_R)) || bit_isfalse(value_words, bit(WORD_Z)))
		{
			return GC_STATUS_MISSING_AXIS_WORDS;
		}
	}

	// [4. Dwell ]
	// P value missing. P is negative (done.) NOTE: See below.
	if (gc_block.non_modal_command == NON_MODAL_DWELL)
	{
		if (bit_isfalse(value_words,bit(WORD_P)))
		{
			return GC_STATUS_DWELL_VALUE_MISSING; // [P word missing]
		}
		bit_false(value_words,bit(WORD_P));
	}

	// [5. Set length units ]
	// Pre-convert XYZ coordinate values to millimeters, if applicable.
	if (gc_block.modal.units == UNITS_MODE_INCHES)
	{
		for (uint8_t idx=0; idx<N_AXIS; idx++)
		{
			if (bit_istrue(axis_words,bit(idx)) )
			{
				gc_block.values.xyz[idx] *= MM_PER_INCH;
			}
		}
	}

	// [6. Check target position ]
	if (axis_words)
	{
		for (uint8_t idx=0; idx<N_AXIS; idx++)
		{
			if ( bit_isfalse(axis_words,bit(idx)) )
			{
				gc_block.values.xyz[idx] = gc_state.position[idx]; // No axis word in block. Keep same axis position.
			} else
			{
				// Update specified value according to distance mode or ignore if absolute override is active.
				// Apply coordinate offsets based on distance mode.
				if (gc_block.modal.distance == DISTANCE_MODE_ABSOLUTE)
				{
			// Values are correct already.
				} else // Incremental mode
				{
					gc_block.values.xyz[idx] += gc_state.position[idx];
				}

				if (idx == X_AXIS && (gc_block.values.xyz[X_AXIS] > MOTOR_MAX_X_MM || gc_block.values.xyz[X_AXIS] < 0))
				{
					return GC_STATUS_OUT_OF_BOUNDS;
				} else if (idx == Y_AXIS && (gc_block.values.xyz[Y_AXIS] > MOTOR_MAX_Y_MM || gc_block.values.xyz[Y_AXIS] < 0))
				{
					return GC_STATUS_OUT_OF_BOUNDS;
				} else if (idx == Z_AXIS && (gc_block.values.xyz[Z_AXIS] > MOTOR_MAX_Z_MM || gc_block.values.xyz[Z_AXIS] < 0))
				{
					return GC_STATUS_OUT_OF_BOUNDS;
				}
			}
		}

		if (bit_istrue(axis_words, WORD_R))
		{
			if (gc_block.modal.distance == DISTANCE_MODE_ABSOLUTE)
			{
				// Values are correct already.
			} else // Incremental mode
			{
				gc_block.values.r += gc_state.r;
			}

			if (gc_block.values.r > MOTOR_MAX_RECOAT_MM || gc_block.values.r < 0)
			{
				return GC_STATUS_OUT_OF_BOUNDS;
			}
		}
	}

	// [7. Check remaining non-modal commands ]
	switch (gc_block.non_modal_command)
	{
	case NON_MODAL_GO_HOME_0:
		// Retrieve G28 go-home position data (in machine coordinates) from EEPROM
		if (!axis_words) { axis_command = AXIS_COMMAND_NONE; } // Set to none if no intermediate motion.
		break;
	case NON_MODAL_SET_HOME_0:
		// NOTE: If axis words are passed here, they are interpreted as an implicit motion mode.
		break;
	}

	// [8. Motion modes ]
	if (gc_block.modal.motion == MOTION_MODE_NONE)
	{
		// [No axis words allowed]
		if (axis_words) { return GC_STATUS_EXTRA_VALUE_WORDS; }
		// [No extra value words allowed if not motion mode]
		if (bit_istrue(value_words, (bit(WORD_F)|bit(WORD_S)))) { return GC_STATUS_EXTRA_VALUE_WORDS; }

	// Check remaining motion modes, if axis word are implicit (exist and not used by G10/28/30/92), or
	// was explicitly commanded in the g-code block.
	} else if ( axis_command == AXIS_COMMAND_MOTION_MODE )
	{
		switch (gc_block.modal.motion)
		{
		case MOTION_MODE_SEEK:
			// [G0 Errors]: Axis letter not configured or without real value (done.)
			// Axis words are optional. If missing, set axis command flag to ignore execution.
			if (!axis_words) { axis_command = AXIS_COMMAND_NONE; }
			break;

		// All remaining motion modes (all but G0), require a valid feed rate value, must be positive.
		case MOTION_MODE_LINEAR:
			// [G1 Errors]: Feed rate undefined. Axis letter not configured or without real value.
			// Axis words are optional. If missing, set axis command flag to ignore execution.
			if (!axis_words) { axis_command = AXIS_COMMAND_NONE; }
			break;
		}
	}

	// [9. Non-specific error-checks]: Complete unused value words check, i.e. axis words that aren't used in the block.
	bit_false(value_words,(bit(WORD_N)|bit(WORD_F)|bit(WORD_S))); // Remove single-meaning value words.
	if (axis_command) { bit_false(value_words,(bit(WORD_X)|bit(WORD_Y)|bit(WORD_Z))); } // Remove axis words.
	if (value_words) { return GC_STATUS_EXTRA_VALUE_WORDS; } // [Unused words]

	/* -------------------------------------------------------------------------------------
		STEP 4: Queue execution
		Assumes that all error-checking has been completed and no failure modes exist. We just
		need to update the state and execute the block according to the order-of-execution.
	*/

	// [0. Non-specific/common error-checks and miscellaneous setup]:
	gc_state.line_number = gc_block.values.n;

	// [1. Set feed rate ]
	gc_state.f = gc_block.values.f; // Always copy this value. See feed rate error-checking.
	gc_state.modal.feed_rate = gc_block.modal.feed_rate;

	// [2. Set length units ]
	gc_state.modal.units = gc_block.modal.units;

	// [3. Set distance mode ]
	gc_state.modal.distance = gc_block.modal.distance;

	// [4. Set laser ]
	gc_state.modal.laser = gc_block.modal.laser;
	gc_state.s = gc_block.values.s;

	// [5. Set motion ]
	gc_state.modal.motion = gc_block.modal.motion;
	memcpy(gc_state.position, gc_block.values.xyz, sizeof(float)*3);
	gc_state.position[X_AXIS] = gc_block.values.xyz[X_AXIS];
	gc_state.r = gc_block.values.r;

	return GC_STATUS_OK;
}

void gc_parse_g_command(int32_t value, uint8_t *axis_command, uint8_t *word_bit)
{
    switch (value)
    {
        case 28:
            *axis_command = AXIS_COMMAND_NON_MODAL;
        case 4:
            *word_bit = MODAL_GROUP_G0;
            if (value == 4) { gc_block.non_modal_command = NON_MODAL_DWELL; }
            else { gc_block.non_modal_command = NON_MODAL_GO_HOME_0; }
            break;
        case 0: case 1:
            *axis_command = AXIS_COMMAND_MOTION_MODE;
        case 80:
            *word_bit =  MODAL_GROUP_G1;
            switch (value)
            {
                case 0:
                    gc_block.modal.motion = MOTION_MODE_SEEK;
                    break;
                case 1:
                    gc_block.modal.motion = MOTION_MODE_LINEAR;
                    break;
                case 80:
                    gc_block.modal.motion = MOTION_MODE_NONE; // G80
            }
            break;
        case 90: case 91:
            *word_bit = MODAL_GROUP_G2;
            gc_block.modal.motion = MOTION_MODE_NONE;
            if (value == 90) { gc_block.modal.distance = DISTANCE_MODE_ABSOLUTE; }
            else { gc_block.modal.distance = DISTANCE_MODE_INCREMENTAL; }
            break;
        case 93: case 94:
            *word_bit = MODAL_GROUP_G5;
            if (value == 93) { gc_block.modal.feed_rate = FEED_RATE_MODE_INVERSE_TIME; }
            else { gc_block.modal.feed_rate = FEED_RATE_MODE_UNITS_PER_MIN; }
            break;
        case 20: case 21:
            *word_bit = MODAL_GROUP_G6;
            if (value == 20) { gc_block.modal.units = UNITS_MODE_INCHES; }
            else { gc_block.modal.units = UNITS_MODE_MM; }
            break;
    }
}

void gc_parse_m_command(int32_t value, uint8_t *word_bit)
{
    switch (value)
    {
        case 0: case 1: case 2: case 30:
            *word_bit = MODAL_GROUP_M4;
            if (value == 0) { gc_block.modal.program_flow = PROGRAM_FLOW_PAUSED; }
            else if (value == 1) { gc_block.modal.program_flow = PROGRAM_FLOW_PAUSED; }
            else { gc_block.modal.program_flow = PROGRAM_FLOW_COMPLETED; }
            break;
        case 3: case 4: case 5:
            *word_bit = MODAL_GROUP_M5;
            if (value == 3) { gc_block.modal.laser = LASER_ENABLE_CW; }
            else if (value == 4) { gc_block.modal.laser = LASER_ENABLE_CCW; }
            else { gc_block.modal.laser = LASER_DISABLE; }
            break;
        case 6:
            gc_block.non_modal_command = NON_MODAL_RECOAT;
            break;
        case 10: case 11:
            *word_bit = MODAL_GROUP_M7;
            if (value == 10) { gc_block.modal.blower = BLOWER_ENABLED; }
            else { gc_block.modal.blower = BLOWER_STOPPED; }
            break;
    }
}
