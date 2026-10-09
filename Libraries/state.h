#ifndef STATE_H_
#define STATE_H_

#include <stdbool.h>
#include <stdint.h>

#include "settings.h"
#include "utils.h"

#define STATE_IDLE          0
#define STATE_ALARM         1
#define STATE_CHECK_MODE    2
#define STATE_HOMING        3
#define STATE_CYCLE         4
#define STATE_HOLD          5
#define STATE_SAFETY_DOOR   6
#define STATE_MOTION_CANCEL 7

#define STATE_FLAG_HOMED         bit(0)
#define STATE_FLAG_SAFETY_DOOR   bit(1)

#define STATE_HOME_FOUND(w)       ((w) & STATE_FLAG_HOMED)
#define STATE_SAFETY_DOOR_AJAR(w) ((w) & STATE_FLAG_SAFETY_DOOR)

typedef struct {
	uint8_t state;
	uint8_t flags;

	float position[N_AXIS];
	float r;
} State;
extern State state;

bool state_home_found();
void state_set_home_found();
void state_unset_home_found();

bool state_safety_door_ajar();
void state_set_safety_door_ajar();
void state_unset_safety_door_ajar();

#endif /* STATE_H_ */
