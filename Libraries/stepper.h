#ifndef STEPPER_H_
#define STEPPER_H_

#include <stdint.h>

#include "ring_buffers.h"

// Stepper ISR data struct. Contains the running data for the main stepper ISR.
typedef struct {
  // Used by the bresenham line algorithm
  uint32_t counter_x,        // Counter variables for the bresenham line tracer
           counter_y,
           counter_z;

  uint8_t execute_step;     // Flags step execution for each interrupt.
  uint8_t step_pulse_time;  // Step pulse reset time after step rise
  uint8_t step_outbits;     // The next stepping-bits to be output
  uint8_t dir_outbits;

  uint16_t step_count;      // Steps remaining in line segment motion
  segment_t *exec_segment;  // Pointer to the segment being executed
} stepper_t;
extern stepper_t st;

extern stepper_t st;

#endif /* STEPPER_H_ */
