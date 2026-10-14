#ifndef SETTINGS_H_
#define SETTINGS_H_

#include "default.h"

#define MESSAGE_MAX_SIZE 128

#define N_AXIS      4
#define X_AXIS      0
#define Y_AXIS      1
#define Z_AXIS      2
#define R_AXIS      3
#define MM_PER_INCH 25.40

#define F_CPU                 64000000 // 64 MHz
#define TICKS_PER_MICROSECOND 64
#define F_TIM_CLK             F_CPU

#endif // SETTINGS_H_
