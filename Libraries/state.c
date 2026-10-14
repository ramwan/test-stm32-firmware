#include "state.h"

State state;

bool state_cycle() { return state.state & STATE_CYCLE; }
void state_set_cycle() { state.state = STATE_CYCLE; }
void state_unset_cycle() { state.state = STATE_CYCLE; }

bool state_home_found() { return state.flags & STATE_FLAG_HOMED; }
void state_set_home_found() { bit_true(state.flags, STATE_FLAG_HOMED); }
void state_unset_home_found() { bit_false(state.flags, STATE_FLAG_HOMED); }

bool state_idle() { return state.state & STATE_IDLE; }
void state_set_idle() { state.state = STATE_IDLE; }
void state_unset_idle() { state.state = STATE_IDLE; }

bool state_motion_locked_out() { return false; }

bool state_safety_door_ajar() { return state.flags & STATE_FLAG_SAFETY_DOOR; }
void state_set_safety_door_ajar() { bit_true(state.flags, STATE_SAFETY_DOOR); }
void state_unset_safety_door_ajar() { bit_false(state.flags, STATE_SAFETY_DOOR); }
