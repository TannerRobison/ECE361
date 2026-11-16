#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "istack.h"

struct istack {
	int *values;      // one array on the heap, bottom of the stack first
	size_t count;     // values held
	size_t capacity;  // room in values: starts at ISTACK_START, doubles, never shrinks
};

istack_t *istack_create(void)
{
	istack_t *stack = malloc(sizeof(istack_t));
	if (stack == NULL) {
		return NULL;
	}

	stack->values = malloc(ISTACK_START * sizeof(int));
	if (stack->values == NULL) {
		// free the struct too, so nothing is leaked
		free(stack);
		return NULL;
	}

	stack->count = 0;
	stack->capacity = ISTACK_START;
	return stack;
}

void istack_destroy(istack_t *stack)
{
	if (stack == NULL) {
		return;
	}
	free(stack->values);
	free(stack);
}

int istack_push(istack_t *stack, int value)
{
	if (stack == NULL) {
		return -1;
	}

	if (stack->count == stack->capacity) {
		// doubling would overflow size_t: treat it as out of memory
		if (stack->capacity > SIZE_MAX / 2 / sizeof(int)) {
			return -1;
		}

		// realloc into a second pointer: if it fails, it returns NULL and
		//  the old array is still there, so the stack is unchanged
		size_t new_capacity = stack->capacity * 2;
		int *bigger_values = realloc(stack->values, new_capacity * sizeof(int));
		if (bigger_values == NULL) {
			return -1;
		}
		stack->values = bigger_values;
		stack->capacity = new_capacity;
	}

	stack->values[stack->count] = value;
	stack->count++;
	return 0;
}

int istack_pop(istack_t *stack, int *value)
{
	if (stack == NULL || stack->count == 0) {
		return -1;
	}

	stack->count--;
	if (value != NULL) {
		*value = stack->values[stack->count];
	}
	return 0;
}

int istack_peek(const istack_t *stack, int *value)
{
	if (stack == NULL || stack->count == 0) {
		return -1;
	}

	if (value != NULL) {
		*value = stack->values[stack->count - 1];
	}
	return 0;
}

size_t istack_count(const istack_t *stack)
{
	if (stack == NULL) {
		return 0;
	}
	return stack->count;
}

bool istack_is_empty(const istack_t *stack)
{
	return istack_count(stack) == 0;
}

size_t istack_capacity(const istack_t *stack)
{
	if (stack == NULL) {
		return 0;
	}
	return stack->capacity;
}

int *istack_to_array(const istack_t *stack, size_t *count)
{
	// without count there is nowhere to say how many values there are
	if (count == NULL) {
		return NULL;
	}

	*count = 0;
	if (stack == NULL || stack->count == 0) {
		return NULL;
	}

	int *copy = malloc(stack->count * sizeof(int));
	if (copy == NULL) {
		return NULL;
	}

	// values[0] is the bottom, so a straight copy is bottom first
	memcpy(copy, stack->values, stack->count * sizeof(int));
	*count = stack->count;
	return copy;
}
