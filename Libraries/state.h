#ifndef STATE_H_
#define STATE_H_

#include <stdbool.h>
#include <stdint.h>

#include "settings.h"
#include "utils.h"

#define STATE_IDLE          bit(0)
#define STATE_ALARM         bit(1)
#define STATE_CHECK_MODE    bit(2)
#define STATE_HOMING        bit(3)
#define STATE_CYCLE         bit(4)
#define STATE_HOLD          bit(5)
#define STATE_SAFETY_DOOR   bit(6)
#define STATE_MOTION_CANCEL bit(7)

#define STATE_FLAG_HOMED         bit(0)
#define STATE_FLAG_SAFETY_DOOR   bit(1)

typedef struct {
	uint8_t state;
	uint8_t flags;

	float position_steps[N_AXIS];
	float r;
} State;
extern State state;

bool state_cycle();
void state_set_cycle();
void state_unset_cycle();

bool state_home_found();
void state_set_home_found();
void state_unset_home_found();

bool state_idle();
void state_set_idle();
void state_unset_idle();

bool state_motion_locked_out();

bool state_safety_door_ajar();
void state_set_safety_door_ajar();
void state_unset_safety_door_ajar();

#endif /* STATE_H_ */
