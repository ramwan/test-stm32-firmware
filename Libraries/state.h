#ifndef STATE_H_
#define STATE_H_

#define STATE_IDLE          0
#define STATE_ALARM         1
#define STATE_CHECK_MODE    2
#define STATE_HOMING        3
#define STATE_CYCLE         4
#define STATE_HOLD          5
#define STATE_SAFETY_DOOR   6
#define STATE_MOTION_CANCEL 7

typedef struct {
	uint8_t state;
} State;

#endif /* STATE_H_ */
