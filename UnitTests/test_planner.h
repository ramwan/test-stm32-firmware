#include <stdio.h>
#include <unity.h>

#include "planner.h"

void print_plan_block(plan_block_t *b)
{
    printf("step_event_count(%d) entry_speed_square(%f) exit_speed_square(%f) max_entry_speed_square(%f) ", b->step_event_count, b->entry_speed_square, b->exit_speed_square, b->max_entry_speed_square);
    printf("max_junction_speed_square(%f) nominal_speed_square(%f) acceleration(%f) millimeters(%f)\n", b->max_junction_speed_square, b->nominal_speed_square, b->acceleration, b->millimeters);
    fflush(stdout);
}

void test_planner_recalculate_reverse_pass();
void test_planner_recalculate_forward_pass();

//void test_180_degree_turn();
//void test_90_degree_turn();
//void test_45_degree_turn();
//void test_incremental_turns();
//void test_incremental_turns_recalculate();
//void test_incremental_turns_recalculate_varied_feedrates();

void test_plan_buffer()
{
	junction_deviation = 0.1;
	dt_segment = (1.0 / 50);

	test_planner_recalculate_reverse_pass();
	test_planner_recalculate_forward_pass();
//    test_180_degree_turn();
//    test_90_degree_turn();
//    test_45_degree_turn();
//    test_incremental_turns();
//    test_incremental_turns_recalculate();
//    test_incremental_turns_recalculate_varied_feedrates();
}

void test_planner_recalculate_reverse_pass()
{
	plan_buffer_init();
	planner_init();

	float target[N_AXIS] = {10.0, 0.0, 0.0};
	plan_buffer_line(target, 10.0, false);

	target[X_AXIS] = 11.0;
	plan_buffer_line(target, 10.0, false);

	target[X_AXIS] = 12.0;
	plan_buffer_line(target, 10.0, false);

	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[0].entry_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[1].entry_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[2].entry_speed_square);

	planner_recalculate_reverse_pass();

	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[0].entry_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(40.0, plan_buffer.buf[1].entry_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(20.0, plan_buffer.buf[2].entry_speed_square);
}

void test_planner_recalculate_forward_pass()
{
	plan_buffer_init();
	planner_init();

	float target[N_AXIS] = {10.0, 0.0, 0.0};
	plan_buffer_line(target, 10.0, false);

	target[X_AXIS] = 11.0;
	plan_buffer_line(target, 10.0, false);

	target[X_AXIS] = 12.0;
	plan_buffer_line(target, 10.0, false);

	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[0].exit_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[1].exit_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[2].exit_speed_square);

	planner_recalculate_reverse_pass();
	planner_recalculate_forward_pass();

	TEST_ASSERT_EQUAL_FLOAT(40.0, plan_buffer.buf[0].exit_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(20.0, plan_buffer.buf[1].exit_speed_square);
	TEST_ASSERT_EQUAL_FLOAT(0.0, plan_buffer.buf[2].exit_speed_square);
}

void test_180_degree_turn()
{
    printf("== test_180_degree_turn ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;

    // Test a single axis.
    float target[N_AXIS] = {10.0, 0.0, 0.0};
    plan_buffer_line(target, 10.0, false);

    target[0] = 0.0;
    plan_buffer_line(target, 10.0, false);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(10.0*STEPS_PER_MM, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(MOTOR_MAX_ACCEL_MM_SEC2, buf->acceleration);

    planner_init();
    plan_buffer_init();

    // Test diagonal movement.
    target[0] = 10.0;
    target[1] = 10.0;
    plan_buffer_line(target, 10.0, false);

    target[0] = 0.0;
    target[1] = 0.0;
    plan_buffer_line(target, 10.0, false);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(10.0*STEPS_PER_MM, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(sqrt(2*MOTOR_MAX_ACCEL_MM_SEC2*MOTOR_MAX_ACCEL_MM_SEC2), buf->acceleration);
}

void test_90_degree_turn()
{
    printf("== test_90_degree_turn ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;

    // Test single axis movement.
    float target[N_AXIS] = {10.0, 0.0, 0.0};
    plan_buffer_line(target, 10.0, false);

    target[1] = 10.0;
    plan_buffer_line(target, 10.0, false);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(10.0*STEPS_PER_MM, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(2.414213, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(2.414213, buf->max_junction_speed_square);

    planner_init();
    plan_buffer_init();

    // Test diagonal movement.
    target[0] = 10.0;
    target[1] = 10.0;
    plan_buffer_line(target, 10.0, false);

    target[0] = 20.0;
    target[1] = 0.0;
    plan_buffer_line(target, 10.0, false);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(10.0*STEPS_PER_MM, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(3.414213, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(3.414213, buf->max_junction_speed_square);
}

void test_45_degree_turn()
{
    printf("== test_45_degree_turn ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;

    // Test diagonal movement.
    float target[N_AXIS] = {10.0, 10.0, 0.0};
    plan_buffer_line(target, 10.0, false);

    // Move straight down to the x-axis.
    target[0] = 10.0;
    target[1] = 0.0;
    plan_buffer_line(target, 10.0, false);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(10.0*STEPS_PER_MM, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(0.6199143, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.6199143, buf->max_junction_speed_square);
}

#define DEGREE_TO_RAD(r) ((r) * M_PI / 180)

void test_incremental_turns()
{
    printf("== test_incremental_turns ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;

    // Begin by moving straight up the Y-axis..
    float target[N_AXIS] = {0.0, 1.0, 0.0};
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);

    // Perform a 10 degree turn.
    target[0] += sinf(DEGREE_TO_RAD(10.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[1];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(98, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(274.377228, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);

    // Perform a 20 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[2];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(74.423279, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);

    // Perform a 30 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[3];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(32.192368, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);

    // Perform a 40 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[4];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(98, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(16.043594, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);

    // Perform a 50 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[5];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(11.026064, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);

    // Perform a 60 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0 + 60.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0 + 60.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    buf = &plan_buffer.buf[6];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(86, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(7.460352, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0.0, buf->entry_speed_square);
}

void test_incremental_turns_recalculate()
{
    printf("== test_incremental_turns_recalculate ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;

    // Begin by moving straight up the Y-axis..
    float target[N_AXIS] = {0.0, 1.0, 0.0};
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();

    // Perform a 10 degree turn.
    target[0] += sinf(DEGREE_TO_RAD(10.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[1];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(98, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(274.377228, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 20 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[2];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(74.423279, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 30 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[3];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(32.192368, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 40 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[4];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(98, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(16.043594, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 50 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[5];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(87, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(11.026064, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 60 degree turn from the previous line.
    target[0] += sinf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0 + 60.0));
    target[1] += cosf(DEGREE_TO_RAD(10.0 + 20.0 + 30.0 + 40.0 + 50.0 + 60.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    buf = &plan_buffer.buf[6];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(86, buf->step_event_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->max_entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(7.460352, buf->max_junction_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);
}

void test_incremental_turns_recalculate_varied_feedrates()
{
    printf("== test_incremental_turns_recalculate_varied_feedrates ==\n");
    planner_init();
    plan_buffer_init();
    plan_block_t *buf;
    float degree = 10.0;

    // Begin by moving straight up the Y-axis..
    float target[N_AXIS] = {0.0, 1.0, 0.0};
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 1.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(0, block_buffer_planned);

    // Perform a 10 degree turn.
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 2.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(0, block_buffer_planned);
    buf = &plan_buffer.buf[1];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(1.0, plan_buffer.buf[0].exit_speed_square);

    // Perform a 20 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 3.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(1, block_buffer_planned);
    buf = &plan_buffer.buf[2];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->exit_speed_square);

    // Perform a 30 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 4.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(2, block_buffer_planned);
    buf = &plan_buffer.buf[3];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->exit_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 40 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 5.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(3, block_buffer_planned);
    buf = &plan_buffer.buf[4];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(16.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(16.0, buf->exit_speed_square);
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 50 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 6.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(4, block_buffer_planned);
    buf = &plan_buffer.buf[5];
    print_plan_block(buf);
    //TEST_ASSERT_EQUAL_FLOAT(11.026064, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(25, buf->entry_speed_square);
    buf = &plan_buffer.buf[4];
    TEST_ASSERT_EQUAL_FLOAT(16.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(25, buf->exit_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 60 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 7.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(5, block_buffer_planned);
    buf = &plan_buffer.buf[6];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(7.460352, buf->entry_speed_square);
    buf = &plan_buffer.buf[5];
    TEST_ASSERT_EQUAL_FLOAT(11.026064, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(7.460352, buf->exit_speed_square);
    buf = &plan_buffer.buf[4];
    TEST_ASSERT_EQUAL_FLOAT(16.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Perform a 70 degree turn from the previous line.
    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 8.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(6, block_buffer_planned);
    buf = &plan_buffer.buf[7];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(4.649152, buf->entry_speed_square);
    buf = &plan_buffer.buf[6];
    TEST_ASSERT_EQUAL_FLOAT(7.460352, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(4.649152, buf->exit_speed_square);
    buf = &plan_buffer.buf[5];
    TEST_ASSERT_EQUAL_FLOAT(11.026064, buf->entry_speed_square);
    buf = &plan_buffer.buf[4];
    TEST_ASSERT_EQUAL_FLOAT(16.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(1.0, buf->entry_speed_square);

    // Fill the rest of the buffer to see test loop arounds.
    for (int i=8; i<PLAN_BLOCK_BUFFER_SIZE; i++)
    {
    	degree += 10.0;
        target[0] += sinf(DEGREE_TO_RAD(degree));
        target[1] += cosf(DEGREE_TO_RAD(degree));
        plan_buffer_line(target, 8.0, false);
        planner_recalculate();
        printf("target: %f %f %f | block_buffer_planned: %d\n", target[0], target[1], target[2], block_buffer_planned);
    }
    printf("buffer size: %d | max capacity: %d\n", plan_buffer.size, PLAN_BLOCK_BUFFER_SIZE);
    printf("block_buffer_planned: %d\n", block_buffer_planned);

    degree += 10.0;
    target[0] += sinf(DEGREE_TO_RAD(degree));
    target[1] += cosf(DEGREE_TO_RAD(degree));
    bool can_write = plan_buffer_line(target, 8.0, false);
    TEST_ASSERT_FALSE(can_write);

    // Free some slots.
    buffer_get_entry(PLAN_BUFFER);
    buffer_get_entry(PLAN_BUFFER);

    // Fill buffer again. Check planned entry speeds.
    target[0] += 10*sinf(DEGREE_TO_RAD(25.0));
    target[1] += 10*cosf(DEGREE_TO_RAD(25.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 8.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(14, block_buffer_planned);
    buf = &plan_buffer.buf[0];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(64, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(0, plan_buffer.buf[PLAN_BLOCK_BUFFER_SIZE-1].exit_speed_square);

    target[0] += 10*sinf(DEGREE_TO_RAD(35.0));
    target[1] += 10*cosf(DEGREE_TO_RAD(35.0));
    printf("target: %f %f %f\n", target[0], target[1], target[2]);
    plan_buffer_line(target, 8.0, false);
    planner_recalculate();
    TEST_ASSERT_EQUAL(0, block_buffer_planned);
    buf = &plan_buffer.buf[1];
    print_plan_block(buf);
    TEST_ASSERT_EQUAL_FLOAT(64, buf->entry_speed_square);
    TEST_ASSERT_EQUAL_FLOAT(64, plan_buffer.buf[0].exit_speed_square);
    // Check that the oldest entries are still unchanged.
    buf = &plan_buffer.buf[2];
    TEST_ASSERT_EQUAL_FLOAT(4.0, buf->entry_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);

    // Read another entry and check that the blocks make sense.
    buffer_get_entry(PLAN_BUFFER);
    planner_recalculate();
    TEST_ASSERT_EQUAL(0, block_buffer_planned);
    buf = &plan_buffer.buf[0];
    TEST_ASSERT_EQUAL_FLOAT(64, buf->entry_speed_square);
    buf = &plan_buffer.buf[1];
    TEST_ASSERT_EQUAL_FLOAT(64, buf->entry_speed_square);
    buf = &plan_buffer.buf[3];
    TEST_ASSERT_EQUAL_FLOAT(9.0, buf->entry_speed_square);
    TEST_ASSERT_EQUAL(PLAN_BLOCK_BUFFER_SIZE-1, plan_buffer.size);
    TEST_ASSERT_EQUAL(2, plan_buffer.write_idx);
    TEST_ASSERT_EQUAL(3, plan_buffer.read_idx);
}
