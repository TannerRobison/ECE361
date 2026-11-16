// tests/test_istack.c: unit tests for the istack module.
//
//  Prints PASS or FAIL for each test and a summary, and exits 1 if any test
//  failed, so that "make test" stops on a failure.
//
//  ECE 361, Fall 2026, HW7. Tanner Robison.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "../istack.h"

static int tests_run = 0;
static int tests_failed = 0;

static void check(const char *test_name, bool passed)
{
	tests_run++;
	if (passed) {
		printf("PASS  %s\n", test_name);
	} else {
		tests_failed++;
		printf("FAIL  %s\n", test_name);
	}
}

static void test_empty_stack(void)
{
	printf("\nan empty stack\n");
	istack_t *stack = istack_create();
	check("create returns a stack", stack != NULL);

	int value = 42;
	check("pop on an empty stack returns -1", istack_pop(stack, &value) == -1);
	check("pop on an empty stack leaves *v alone", value == 42);
	check("peek on an empty stack returns -1", istack_peek(stack, &value) == -1);
	check("peek on an empty stack leaves *v alone", value == 42);
	check("pop with a NULL v on an empty stack returns -1",
	      istack_pop(stack, NULL) == -1);
	check("peek with a NULL v on an empty stack returns -1",
	      istack_peek(stack, NULL) == -1);

	check("count is 0", istack_count(stack) == 0);
	check("is_empty is true", istack_is_empty(stack));
	check("capacity starts at 8", istack_capacity(stack) == 8);

	istack_destroy(stack);
}

static void test_last_in_first_out(void)
{
	printf("\nlast in, first out\n");
	istack_t *stack = istack_create();
	istack_push(stack, 1);
	istack_push(stack, 2);
	istack_push(stack, 3);

	int value = 0;
	check("peek returns 0", istack_peek(stack, &value) == 0);
	check("peek gives the last value pushed, 3", value == 3);
	check("peek leaves the value on the stack", istack_count(stack) == 3);
	check("is_empty is false", !istack_is_empty(stack));

	check("pop returns 0", istack_pop(stack, &value) == 0);
	check("the first pop gives 3", value == 3);
	istack_pop(stack, &value);
	check("the second pop gives 2", value == 2);

	check("pop with a NULL v returns 0", istack_pop(stack, NULL) == 0);
	check("pop with a NULL v still removes the top", istack_is_empty(stack));

	istack_destroy(stack);
}

static void test_growth(void)
{
	printf("\ngrowth\n");
	istack_t *stack = istack_create();
	for (int value = 0; value < 8; value++) {
		istack_push(stack, value);
	}
	check("8 pushes: count is 8", istack_count(stack) == 8);
	check("8 pushes: capacity is still 8 (full)", istack_capacity(stack) == 8);

	check("the 9th push returns 0", istack_push(stack, 8) == 0);
	check("the 9th push doubles the capacity to 16",
	      istack_capacity(stack) == 16);
	check("9 pushes: count is 9", istack_count(stack) == 9);

	size_t count = 0;
	int *values = istack_to_array(stack, &count);
	bool kept_every_value = values != NULL && count == 9;
	for (size_t index = 0; kept_every_value && index < count; index++) {
		if (values[index] != (int)index) {
			kept_every_value = false;
		}
	}
	check("growing keeps every value, 0 to 8, in order", kept_every_value);
	free(values);

	istack_destroy(stack);
}

static void test_thousand_pushes_and_pops(void)
{
	printf("\n1000 pushes and pops\n");
	istack_t *stack = istack_create();

	bool every_push_worked = true;
	for (int value = 0; value < 1000; value++) {
		if (istack_push(stack, value) != 0) {
			every_push_worked = false;
		}
	}
	check("1000 pushes all return 0", every_push_worked);
	check("count is 1000", istack_count(stack) == 1000);
	check("capacity is 1024 (8 doubled 7 times)",
	      istack_capacity(stack) == 1024);

	bool every_pop_in_order = true;
	for (int expected_value = 999; expected_value >= 0; expected_value--) {
		int value = -1;
		if (istack_pop(stack, &value) != 0 || value != expected_value) {
			every_pop_in_order = false;
		}
	}
	check("1000 pops give 999 down to 0", every_pop_in_order);
	check("the stack is empty again", istack_is_empty(stack));
	check("the capacity never shrinks: still 1024",
	      istack_capacity(stack) == 1024);

	istack_destroy(stack);
}

static void test_to_array(void)
{
	printf("\nistack_to_array\n");
	istack_t *stack = istack_create();

	size_t count = 123;
	check("an empty stack gives NULL", istack_to_array(stack, &count) == NULL);
	check("an empty stack sets *n to 0", count == 0);

	istack_push(stack, 10);
	istack_push(stack, 20);
	istack_push(stack, 30);
	int *values = istack_to_array(stack, &count);
	check("returns an array", values != NULL);
	check("*n is the number of values, 3", count == 3);
	check("bottom first: 10, 20, 30",
	      values != NULL && values[0] == 10 && values[1] == 20 &&
	      values[2] == 30);

	// a copy: changing one must not change the other
	if (values != NULL) {
		values[2] = 99;
	}
	int top = 0;
	istack_peek(stack, &top);
	check("changing the array leaves the stack alone", top == 30);
	istack_push(stack, 40);
	check("pushing leaves the array alone",
	      values != NULL && values[2] == 99 && count == 3);
	free(values);

	check("a NULL n gives NULL", istack_to_array(stack, NULL) == NULL);

	istack_destroy(stack);
}

static void test_null_arguments(void)
{
	printf("\nNULL arguments\n");
	int value = 42;
	size_t count = 123;

	istack_destroy(NULL);
	check("destroy(NULL) does nothing", true);
	check("push(NULL) returns -1", istack_push(NULL, 1) == -1);
	check("pop(NULL) returns -1", istack_pop(NULL, &value) == -1);
	check("pop(NULL) leaves *v alone", value == 42);
	check("peek(NULL) returns -1", istack_peek(NULL, &value) == -1);
	check("peek(NULL) leaves *v alone", value == 42);
	check("count(NULL) is 0", istack_count(NULL) == 0);
	check("is_empty(NULL) is true", istack_is_empty(NULL));
	check("capacity(NULL) is 0", istack_capacity(NULL) == 0);
	check("to_array(NULL) returns NULL", istack_to_array(NULL, &count) == NULL);
	check("to_array(NULL) sets *n to 0", count == 0);
}

static void test_two_stacks(void)
{
	printf("\ntwo stacks\n");
	istack_t *first_stack = istack_create();
	istack_t *second_stack = istack_create();

	// interleave the pushes, enough for first_stack to grow
	for (int value = 0; value < 10; value++) {
		istack_push(first_stack, value);
		if (value < 3) {
			istack_push(second_stack, 100 + value);
		}
	}
	check("the first stack holds 10", istack_count(first_stack) == 10);
	check("the second stack holds 3", istack_count(second_stack) == 3);
	check("only the first stack grew", istack_capacity(first_stack) == 16 &&
	      istack_capacity(second_stack) == 8);

	int first_top = 0;
	int second_top = 0;
	istack_peek(first_stack, &first_top);
	istack_peek(second_stack, &second_top);
	check("the first stack's top is 9", first_top == 9);
	check("the second stack's top is 102", second_top == 102);

	istack_destroy(first_stack);
	check("after destroying the first, the second still pops 102",
	      istack_pop(second_stack, &second_top) == 0 && second_top == 102);
	istack_destroy(second_stack);
}

static void test_destroy_not_empty(void)
{
	printf("\ndestroying a stack that is not empty\n");
	istack_t *stack = istack_create();
	for (int value = 0; value < 100; value++) {
		istack_push(stack, value);
	}
	check("100 values held before destroy", istack_count(stack) == 100);

	// make memcheck reports a leak here if destroy misses anything
	istack_destroy(stack);
	check("destroy with 100 values held returns", true);
}

int main(void)
{
	test_empty_stack();
	test_last_in_first_out();
	test_growth();
	test_thousand_pushes_and_pops();
	test_to_array();
	test_null_arguments();
	test_two_stacks();
	test_destroy_not_empty();

	printf("\n%d of %d tests passed\n", tests_run - tests_failed, tests_run);
	if (tests_failed > 0) {
		return 1;
	}
	return 0;
}
