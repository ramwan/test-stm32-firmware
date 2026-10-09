#ifndef GCODE_H_
#define GCODE_H_

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef _TEST_
#include <stm32f3xx_hal.h>
#endif

#include "settings.h"
#include "utils.h"

typedef uint8_t Gcode_StatusTypeDef;

#define GC_STATUS_OK                     0
#define GC_STATUS_FAIL                   1
#define GC_STATUS_INVALID_WORD_LETTER    2
#define GC_STATUS_NON_COMMAND_WORD       3
#define GC_STATUS_INVALID_COMMAND_VALUE  4
#define GC_STATUS_NEGATIVE_COMMAND_VALUE 5
#define GC_STATUS_INVALID_LINE_NUMBER    6
#define GC_STATUS_DWELL_VALUE_MISSING    7
#define GC_STATUS_MISSING_AXIS_WORDS     8
#define GC_STATUS_EXTRA_VALUE_WORDS      9
#define GC_STATUS_EXTRA_COMMAND_WORDS    10
#define GC_STATUS_DUPLICATE_VALUE        11
#define GC_STATUS_MISSING_AXIS_COMMAND   12
#define GC_STATUS_UNDEFINED_FEED_RATE    13
#define GC_STATUS_OUT_OF_BOUNDS          14

#define GC_MAX_LINE_NUMBER 2147483647 // Max int32_t

/********************************************************************
Currently supported commands:

G0  (linear move)
G1  (linear move)
G4  (dwell)
G20 (use inch units)
G21 (use mm units)
G28 (autohome (and save location))
G80 (cancel current motion mode)
G90 (use absolute inputs)
G91 (use relative inputs)
G93 (feed rate inverse mode)
G94 (feed rate mode units per minute)

M0   (stop and wait)
M2   (program end)
M3   (laser on)
M4   (laser on)
M5   (laser off)
M6   (recoat process)
M10  (blower on)  // TODO
M11  (blower off) // TODO
M30  (program end and rehome)

// TODO:
M140 (set bed temp, continue without waiting)
M190 (set bed temp, wait)
********************************************************************/

#define AXIS_COMMAND_NONE 0
#define AXIS_COMMAND_NON_MODAL 1
#define AXIS_COMMAND_MOTION_MODE 2

// Define modal group internal numbers for checking multiple command violations and tracking the
// type of command that is called in the block. A modal group is a group of g-code commands that are
// mutually exclusive, or cannot exist on the same line, because they each toggle a state or execute
// a unique motion. These are defined in the NIST RS274-NGC v3 g-code standard, available online,
// and are similar/identical to other g-code interpreters by manufacturers (Haas,Fanuc,Mazak,etc).
// NOTE: Modal group define values must be sequential and starting from zero.
#define MODAL_GROUP_G0 0 // [G4,G28,G28.1] Non-modal
#define MODAL_GROUP_G1 1 // [G0,G1,G80] Motion
#define MODAL_GROUP_G2 2 // [G90,G91] Distance mode
#define MODAL_GROUP_G5 5 // [G93, G94] Feed rate mode
#define MODAL_GROUP_G6 6 // [G20,G21] Units

#define MODAL_GROUP_M4 4 // [M0,M2,M30] Stopping
#define MODAL_GROUP_M5 5 // [M3,M4,M5] Laser
//#define MODAL_GROUP_M6 7 // [M7,M8,M9] Coolant control
#define MODAL_GROUP_M7 8 // [M10,M11] Blower control

// Modal Group G0: Non-modal actions
#define NON_MODAL_NO_ACTION  0 // (Default: Must be zero)
#define NON_MODAL_DWELL      1 // G4
#define NON_MODAL_GO_HOME_0  2 // G28
#define NON_MODAL_SET_HOME_0 3 // G28.1
#define NON_MODAL_RECOAT     4 // M6

// Modal Group G1: Motion modes
#define MOTION_MODE_NONE   0 // G80 (Default: Must be zero)
#define MOTION_MODE_SEEK   1 // G0
#define MOTION_MODE_LINEAR 2 // G1
//#define MOTION_MODE_CW_ARC 3  // G2
//#define MOTION_MODE_CCW_ARC 4  // G3

// Modal Group G2: Distance mode
#define DISTANCE_MODE_ABSOLUTE    0 // G90 (Default: Must be zero)
#define DISTANCE_MODE_INCREMENTAL 1 // G91

// Modal Group G5: Feed rate mode
#define FEED_RATE_MODE_UNITS_PER_MIN 0 // G94 (Default: Must be zero)
#define FEED_RATE_MODE_INVERSE_TIME  1 // G93

// Modal Group G6: Units mode
#define UNITS_MODE_MM     0 // G21 (Default: Must be zero)
#define UNITS_MODE_INCHES 1 // G20

// Modal Group M4: Program flow
#define PROGRAM_FLOW_RUNNING   0 // (Default: Must be zero)
#define PROGRAM_FLOW_PAUSED    1 // M0
#define PROGRAM_FLOW_COMPLETED 2 // M2, M30

// Modal Group M5: Laser control
#define LASER_DISABLE    0 // M5 (Default: Must be zero)
#define LASER_ENABLE_CW  1 // M3
#define LASER_ENABLE_CCW 2 // M4

// Modal Group M8: Blower control
#define BLOWER_STOPPED 0 // M11 (Default: Must be zero)
#define BLOWER_ENABLED 1 // M10

// Define parameter word mapping.
#define WORD_F  0 // Feed rate
#define WORD_N  1 // Line number
#define WORD_P  2 // Dwell value
#define WORD_R  3 // Recoater movement
#define WORD_S  4 // Laser power
#define WORD_X  5 // X axis
#define WORD_Y  6 // Y axis
#define WORD_Z  7 // Z axis

// Command interpretation modes
typedef struct {
  uint8_t motion;          // {G80,G0,G1}
  uint8_t feed_rate;       // {G93, G94}
  uint8_t units;           // {G20,G21}
  uint8_t distance;        // {G90,G91}
  uint8_t program_flow;    // {M0,M1,M2}
  uint8_t laser;           // {M3,M4,M5}
  uint8_t blower;          // {M10,M11}
} gc_modal_t;

// Line read value storage
typedef struct {
  float f;           // Feed rate
  float s;           // Laser power
  int32_t n;         // Line number
  float p;           // Dwell parameters
  float xyz[3];      // X,Y,Z Translational axes
  float r;           // Powder unit axis
} gc_values_t;

// Machine state from parser perspective
typedef struct {
  gc_modal_t modal;

  float f;                // Feed rate
  float s;                // Laser power
  int32_t line_number;    // Last line number sent
  float position[N_AXIS]; // Where the interpreter considers the tool to be at this point in the code
  float r;                // Where the interpreter considers the powder unit to be at this point in the code
} parser_state_t;
extern parser_state_t gc_state;

// Block used while parsing gcode
typedef struct {
  uint8_t non_modal_command;
  gc_modal_t modal;
  gc_values_t values;
} parser_block_t;
extern parser_block_t gc_block;

extern statistics_t gc_stats;

extern uint8_t axis_command;

void gc_init();
#ifndef _TEST_
Gcode_StatusTypeDef gc_parse_line_timed(char *line);
#endif
Gcode_StatusTypeDef gc_parse_line(char *line);
void gc_parse_g_command(int32_t value, uint8_t *axis_command, uint8_t *word_bit);
void gc_parse_m_command(int32_t value, uint8_t *word_bit);

#endif // GCODE_H_
