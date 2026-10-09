#include "state.h"

State state;

bool state_home_found() { return state.flags & STATE_FLAG_HOMED; }
void state_set_home_found() { bit_true(state.flags, STATE_FLAG_HOMED); }
void state_unset_home_found() { bit_false(state.flags, STATE_FLAG_HOMED); }

bool state_safety_door_ajar() { return state.flags & STATE_FLAG_SAFETY_DOOR; }
void state_set_safety_door_ajar() { bit_true(state.flags, STATE_SAFETY_DOOR); }
void state_unset_safety_door_ajar() { bit_false(state.flags, STATE_SAFETY_DOOR); }
