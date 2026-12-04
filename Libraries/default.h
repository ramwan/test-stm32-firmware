#ifndef DEFAULT_H_
#define DEFAULT_H_

#define STEPS_PER_MM                 100.0

// The temporal resolution of the acceleration management subsystem. A higher number gives smoother
// acceleration, particularly noticeable on machines that run at very high feedrates, but may negatively
// impact performance. The correct value for this parameter is machine dependent, so it's advised to
// set this only as high as needed. Approximate successful values can widely range from 50 to 200 or more.
// NOTE: Changing this value also changes the execution time of a segment in the step segment buffer.
// When increasing this value, this stores less overall time in the segment buffer and vice versa. Make
// certain the step segment buffer is increased/decreased to account for these changes.
#define DEFAULT_ACCELERATION_TICKS_PER_SECOND 150
#define STEPPER_PULSE_MICROSECONDS            10

#define MOTOR_MAX_SPEED_MM_SEC       500.0        //
#define MOTOR_MAX_SPEED_STEPS_SEC    50000.0      // MOTOR_MAX_SPEED_MM_SEC * STEPS_PER_MM
#define MOTOR_MIN_SPEED_MM_SEC       1            //
#define MOTOR_MAX_ACCEL_MM_SEC2      10.0         //
#define MOTOR_MAX_ACCEL_STEPS_SEC2   1000.0       // MOTOR_MAX_ACCEL_STEPS_SEC2 * STEPS_PER_MM
#define MOTOR_MAX_X_MM               25.0
#define MOTOR_MAX_Y_MM               25.0
#define MOTOR_MAX_Z_MM               25.0
#define MOTOR_MAX_R_MM               25.0
#define MOTOR_MAX_X_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MOTOR_MAX_Y_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MOTOR_MAX_Z_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MOTOR_MAX_R_STEPS            2500.0   // 25mm * STEPS_PER_MM
#define MINIMUM_JUNCTION_SPEED       0.0      // mm/sec

#define DEFAULT_JUNCTION_DEVIATION   0.1      // mm

#endif /* DEFAULT_H_ */
