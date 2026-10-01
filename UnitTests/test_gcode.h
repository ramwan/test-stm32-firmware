#include <stdio.h>
#include <unity.h>
#include <unity_internals.h>

#include "gcode.h"

#define MAX_GC_STATUS_STR_LEN 50

extern parser_state_t gc_state;
extern parser_block_t gc_block;

typedef struct {
    char *line;
    uint8_t ret;
} test_case;

char *GC_STATUS_to_string(char *s, uint8_t status)
{
    switch (status)
    {
        case GC_STATUS_OK:
            sprintf(s, "GC_STATUS_OK"); break;
        case GC_STATUS_FAIL:
            sprintf(s, "GC_STATUS_FAIL"); break;
        case GC_STATUS_INVALID_WORD_LETTER:
            sprintf(s, "GC_STATUS_INVALID_WORD_LETTER"); break;
        case GC_STATUS_NON_COMMAND_WORD:
            sprintf(s, "GC_STATUS_NON_COMMAND_WORD"); break;
        case GC_STATUS_INVALID_COMMAND_VALUE:
            sprintf(s, "GC_STATUS_INVALID_COMMAND_VALUE"); break;
        case GC_STATUS_NEGATIVE_COMMAND_VALUE:
            sprintf(s, "GC_STATUS_NEGATIVE_COMMAND_VALUE"); break;
        case GC_STATUS_INVALID_LINE_NUMBER:
            sprintf(s, "GC_STATUS_INVALID_LINE_NUMBER"); break;
        case GC_STATUS_DWELL_VALUE_MISSING:
            sprintf(s, "GC_STATUS_DWELL_VALUE_MISSING"); break;
        case GC_STATUS_MISSING_AXIS_WORDS:
            sprintf(s, "GC_STATUS_MISSING_AXIS_WORDS"); break;
        case GC_STATUS_EXTRA_VALUE_WORDS:
            sprintf(s, "GC_STATUS_EXTRA_VALUE_WORDS"); break;
        case GC_STATUS_EXTRA_COMMAND_WORDS:
        	sprintf(s, "GC_STATUS_EXTRA_COMMAND_WORDS"); break;
        case GC_STATUS_DUPLICATE_VALUE:
            sprintf(s, "GC_STATUS_DUPLICATE_VALUE"); break;
        case GC_STATUS_MISSING_AXIS_COMMAND:
            sprintf(s, "GC_STATUS_MISSING_AXIS_COMMAND"); break;
        case GC_STATUS_UNDEFINED_FEED_RATE:
            sprintf(s, "GC_STATUS_UNDEFINED_FEED_RATE"); break;
        default:
            sprintf(s, "unknown status number: %d", status); break;
    }
    return s;
}

void run_line(char *line, uint8_t expected_result)
{
    uint8_t ret = gc_parse_line(line);
    if (ret != expected_result)
    {
        char *s = (char*)malloc(sizeof(char)*MAX_GC_STATUS_STR_LEN);
        char *r = (char*)malloc(sizeof(char)*MAX_GC_STATUS_STR_LEN);
        printf("test %s: expected(%s) got(%s)\n", line, GC_STATUS_to_string(s, expected_result), GC_STATUS_to_string(r, ret));
        free(s);
        free(r);
    }
    TEST_ASSERT_EQUAL(expected_result, ret);
}

void test_gcode_parse()
{
    gc_init();

    test_case cases[] = {
        {(char*)"G28", GC_STATUS_OK}, // non-zero terminated line
        {(char*)"G28\0", GC_STATUS_OK}, // zero terminated line
        {(char*)".10\0", GC_STATUS_NON_COMMAND_WORD}, // float with no command specification
        {(char*)"G0 X1.0 X1.0\0", GC_STATUS_DUPLICATE_VALUE}, // duplicate X axis definition
        {(char*)"G0 F1.0\0", GC_STATUS_OK}, // G0 sets feed rate but doesn't move
        {(char*)"G1 Y1.0 Y1.0\0", GC_STATUS_DUPLICATE_VALUE}, // duplicate Y axis definition
        {(char*)"G1 X1.0 X1.0 Y1.0 Z1.0 Z1.0\0", GC_STATUS_DUPLICATE_VALUE}, // duplicate X and Z axis definition
        {(char*)"G1 X1.0 Y1.0 F1.0 S1.0\0", GC_STATUS_OK}, // full G1 command
        {(char*)"G1X1.0Y1.0F1.0S1.0\0", GC_STATUS_OK}, // full G1 command with no spaces
        {(char*)"G1 F-10.0\0", GC_STATUS_NEGATIVE_COMMAND_VALUE}, // invalid negative F value for G1
        // 10
        {(char*)"G80\0", GC_STATUS_OK}, // clear for next test
        {(char*)"G93\0", GC_STATUS_OK}, // invert the feed rate but don't define for below test
        {(char*)"G1 X1.0 Y1.0\0", GC_STATUS_UNDEFINED_FEED_RATE}, // feed rate not given for G1
        {(char*)"G4 P1 G28\0", GC_STATUS_EXTRA_VALUE_WORDS}, // G28 replaces G4, P1 is extra word
        {(char*)"G4 P-3.0\0", GC_STATUS_NEGATIVE_COMMAND_VALUE}, // invalid negative P value for G4
        {(char*)"G20\0", GC_STATUS_OK}, // valid G20 command
        {(char*)"G20 X1.0\0", GC_STATUS_MISSING_AXIS_COMMAND}, // extra args to G20
        {(char*)"G21\0", GC_STATUS_OK}, // valid G21 command
        {(char*)"G21 P1.0\0", GC_STATUS_EXTRA_VALUE_WORDS}, // extra args to G21
        {(char*)"G80]0\0", GC_STATUS_NON_COMMAND_WORD}, // typo in instruction
        // 20
        {(char*)"G80\0", GC_STATUS_OK}, // clear all locations
        {(char*)"G80 S10.0\0", GC_STATUS_EXTRA_VALUE_WORDS}, // extra argument to G80
        {(char*)"G90\0", GC_STATUS_OK}, // valid G90 command
        {(char*)"G91F10.0", GC_STATUS_EXTRA_VALUE_WORDS}, // extra argument passed to G91
        {(char*)"X1.0 Y1.0 Z1.0\0", GC_STATUS_MISSING_AXIS_COMMAND}, // axis given but no command due to G80 above
        {(char*)"M3 S10.0\0", GC_STATUS_OK}, // extra words given for M3, G80 set motion mode to NONE
        {(char*)"M3 S10.0 G1 X1.0 Y1.0 F1.0\0", GC_STATUS_EXTRA_COMMAND_WORDS}, // double command words
        {(char*)"M4\0", GC_STATUS_OK}, // valid M4 laser command with no power specified (laser runs with 0 power)
        {(char*)"M5\0", GC_STATUS_OK}, // valid M5 laser command
        {(char*)"M5 M5\0", GC_STATUS_EXTRA_COMMAND_WORDS}, // duplicate M5 command
        // 30
        {(char*)"M10\0", GC_STATUS_OK}, // valid M10 command
        {(char*)"M10 F10.0\0", GC_STATUS_EXTRA_VALUE_WORDS}, // M10 command with extra value word
        {(char*)"M11 X10.0\0", GC_STATUS_MISSING_AXIS_COMMAND}, // extra X argument to M11 without movement command
        {(char*)"END_TESTS", GC_STATUS_OK}, // not run, signifies end of test suite
        // {(char*)"M0 P1000\0", GC_STATUS_EXTRA_VALUE_WORDS}, // M0 command with wait time
        // {(char*)"M0\0", GC_STATUS_OK}, // valid M1 stop command
        // {(char*)"M30\0"}
    };

    for (int i=0; cases[i].line != "END_TESTS"; i++)
    {
        run_line(cases[i].line, cases[i].ret);
    }
}

// Pre-declare test functions
void test_g0_g1();
void test_g4();
void test_g20_g21();
void test_g80();
void test_g93_g94();
void test_m0();
void test_m2();
void test_m3_m4_m5();
void test_m10_m11();

void test_gcode_state()
{
    test_g0_g1();
    test_g4();
    test_g20_g21();
    test_g80();
    test_g93_g94();
    test_m0();
    test_m2();
    test_m3_m4_m5();
}

void test_g0_g1()
{
    gc_init();

    run_line((char*)"G0 F1.0 S1.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(1.0, gc_state.f);
    TEST_ASSERT_EQUAL(1.0, gc_state.s);
    TEST_ASSERT_EQUAL(MOTION_MODE_SEEK, gc_state.modal.motion);

    run_line((char*)"G1 F2.0 X1.0 Y1.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(2.0, gc_state.f);
    TEST_ASSERT_EQUAL(1.0, gc_state.s);
    TEST_ASSERT_EQUAL(MOTION_MODE_LINEAR, gc_state.modal.motion);

    run_line((char*)"G1 S2.0 X2.0 Y2.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(2.0, gc_state.f);
    TEST_ASSERT_EQUAL(2.0, gc_state.s);
    TEST_ASSERT_EQUAL(MOTION_MODE_LINEAR, gc_state.modal.motion);

    // Ensure that untouched axis values remain between commands.
    run_line((char*)"G0 X3.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(3.0, gc_state.position[X_AXIS]);
    TEST_ASSERT_EQUAL(2.0, gc_state.position[Y_AXIS]);
}
void test_g4()
{
    gc_init();
    run_line((char*)"G4 P1.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(0.0, gc_state.f);
    TEST_ASSERT_EQUAL(0.0, gc_state.f);
}

void test_g20_g21()
{
    gc_init();

    run_line((char*)"G20\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_INCHES, gc_state.modal.units);

    run_line((char*)"G0 X1.0 Y1.0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_INCHES, gc_state.modal.units);
    TEST_ASSERT_EQUAL(MM_PER_INCH, gc_block.values.xyz[X_AXIS]);
    TEST_ASSERT_EQUAL(MM_PER_INCH, gc_block.values.xyz[Y_AXIS]);

    run_line((char*)"G1 X2.0 Y2.0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_INCHES, gc_state.modal.units);
    TEST_ASSERT_EQUAL(2*MM_PER_INCH, gc_block.values.xyz[X_AXIS]);
    TEST_ASSERT_EQUAL(2*MM_PER_INCH, gc_block.values.xyz[Y_AXIS]);

    run_line((char*)"G21\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_MM, gc_state.modal.units);

    run_line((char*)"G0 X1.0 Y1.0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_MM, gc_state.modal.units);
    TEST_ASSERT_EQUAL(1.0, gc_block.values.xyz[X_AXIS]);
    TEST_ASSERT_EQUAL(1.0, gc_block.values.xyz[Y_AXIS]);

    run_line((char*)"G1 X2.0 Y2.0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(UNITS_MODE_MM, gc_state.modal.units);
    TEST_ASSERT_EQUAL(2, gc_block.values.xyz[X_AXIS]);
    TEST_ASSERT_EQUAL(2, gc_block.values.xyz[Y_AXIS]);
}

void test_g80()
{
    gc_init();
    run_line((char*)"G0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(MOTION_MODE_SEEK, gc_block.modal.motion);
    run_line((char*)"G80\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(MOTION_MODE_NONE, gc_block.modal.motion);
}

void test_g93_g94()
{
    gc_init();
    run_line((char*)"G93\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(FEED_RATE_MODE_INVERSE_TIME, gc_block.modal.feed_rate);
    run_line((char*)"G94\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(FEED_RATE_MODE_UNITS_PER_MIN, gc_block.modal.feed_rate);
}

void test_m0()
{
    gc_init();
    run_line((char*)"M0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(PROGRAM_FLOW_PAUSED, gc_block.modal.program_flow);
}

void test_m2()
{
    gc_init();
    run_line((char*)"M2\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(PROGRAM_FLOW_COMPLETED, gc_block.modal.program_flow);
}

void test_m3_m4_m5()
{
    gc_init();
    TEST_ASSERT_EQUAL(LASER_DISABLE, gc_block.modal.laser);
    run_line((char*)"M3 S1.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(LASER_ENABLE_CW, gc_block.modal.laser);
    TEST_ASSERT_EQUAL(1.0, gc_block.values.s);
    run_line((char*)"M4 S2.0\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(LASER_ENABLE_CCW, gc_block.modal.laser);
    TEST_ASSERT_EQUAL(2.0, gc_block.values.s);
    run_line((char*)"M5\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(LASER_DISABLE, gc_block.modal.laser);
    TEST_ASSERT_EQUAL(2.0, gc_block.values.s);
}

void test_m10_m11()
{
    gc_init();
    TEST_ASSERT_EQUAL(BLOWER_STOPPED, gc_block.modal.blower);
    run_line((char*)"M10\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(BLOWER_ENABLED, gc_block.modal.blower);
    run_line((char*)"M11\0", GC_STATUS_OK);
    TEST_ASSERT_EQUAL(BLOWER_STOPPED, gc_block.modal.blower);
}
