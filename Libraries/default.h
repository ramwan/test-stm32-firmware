#ifndef DEFAULT_H_
#define DEFAULT_H_

// The temporal resolution of the acceleration management subsystem. A higher number gives smoother
// acceleration, particularly noticeable on machines that run at very high feedrates, but may negatively
// impact performance. The correct value for this parameter is machine dependent, so it's advised to
// set this only as high as needed. Approximate successful values can widely range from 50 to 200 or more.
// NOTE: Changing this value also changes the execution time of a segment in the step segment buffer.
// When increasing this value, this stores less overall time in the segment buffer and vice versa. Make
// certain the step segment buffer is increased/decreased to account for these changes.
#define ACCELERATION_TICKS_PER_SECOND 100
#define F_CPU                         64000000 // 64 MHz
#define TICKS_PER_MICROSECOND         16
#define STEPPER_PULSE_MICROSECONDS    10

#define STEPS_PER_MM                 100.0
#define MOTOR_MAX_SPEED_MM_SEC       500.0        //
#define MOTOR_MAX_SPEED_STEPS_SEC    50000.0      // MOTOR_MAX_SPEED_MM_SEC * STEPS_PER_MM
#define MOTOR_MIN_SPEED_MM_SEC       1            //
#define MOTOR_MAX_ACCEL_MM_SEC2      10.0*60*60   //
#define MOTOR_MAX_ACCEL_STEPS_SEC2   1000.0*60*60 // MOTOR_MAX_ACCEL_STEPS_SEC2 * STEPS_PER_MM
#define MOTOR_MAX_X_MM               25.0
#define MOTOR_MAX_Y_MM               25.0
#define MOTOR_MAX_Z_MM               25.0
#define MOTOR_MAX_X_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MOTOR_MAX_Y_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MOTOR_MAX_Z_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MINIMUM_JUNCTION_SPEED       0.0      // mm/sec

#define DEFAULT_JUNCTION_DEVIATION   0.1      // mm

#define STEP_X_DIR_BIT 3

#endif /* DEFAULT_H_ */
