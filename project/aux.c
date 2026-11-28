#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "aux.h"

struct aux {
	aux_event_t *events;  // one array on the heap, bottom of the stack first
	size_t count;         // entries held
	size_t capacity;      // room in events: starts at AUX_START, doubles, never shrinks
};

aux_t *aux_create(void)
{
	aux_t *stack = malloc(sizeof(aux_t));
	if (stack == NULL) {
		return NULL;
	}

	stack->events = malloc(AUX_START * sizeof(aux_event_t));
	if (stack->events == NULL) {
		// free the struct too, so nothing is leaked
		free(stack);
		return NULL;
	}

	stack->count = 0;
	stack->capacity = AUX_START;
	return stack;
}

void aux_destroy(aux_t *stack)
{
	if (stack == NULL) {
		return;
	}
	free(stack->events);
	free(stack);
}

int aux_push(aux_t *stack, const aux_event_t *event)
{
	if (stack == NULL || event == NULL) {
		return -1;
	}

	if (stack->count == stack->capacity) {
		// doubling would overflow size_t: treat it as out of memory
		if (stack->capacity > SIZE_MAX / 2 / sizeof(aux_event_t)) {
			return -1;
		}

		// realloc into a second pointer: if it fails, it returns NULL and
		//  the old array is still there, so the stack is unchanged
		size_t new_capacity = stack->capacity * 2;
		aux_event_t *bigger_events =
			realloc(stack->events, new_capacity * sizeof(aux_event_t));
		if (bigger_events == NULL) {
			return -1;
		}
		stack->events = bigger_events;
		stack->capacity = new_capacity;
	}

	stack->events[stack->count] = *event;
	stack->count++;
	return 0;
}

int aux_pop(aux_t *stack, aux_event_t *event)
{
	if (stack == NULL || stack->count == 0) {
		return -1;
	}

	stack->count--;
	if (event != NULL) {
		*event = stack->events[stack->count];
	}
	return 0;
}

int aux_peek(const aux_t *stack, aux_event_t *event)
{
	if (stack == NULL || stack->count == 0) {
		return -1;
	}

	if (event != NULL) {
		*event = stack->events[stack->count - 1];
	}
	return 0;
}

size_t aux_count(const aux_t *stack)
{
	if (stack == NULL) {
		return 0;
	}
	return stack->count;
}

bool aux_is_empty(const aux_t *stack)
{
	return aux_count(stack) == 0;
}

size_t aux_capacity(const aux_t *stack)
{
	if (stack == NULL) {
		return 0;
	}
	return stack->capacity;
}

size_t aux_recent(const aux_t *stack, aux_event_t *out, size_t max)
{
	if (stack == NULL || out == NULL) {
		return 0;
	}

	size_t n = stack->count < max ? stack->count : max;

	// the top is events[count - 1], so walk down from there: newest first
	for (size_t i = 0; i < n; i++) {
		out[i] = stack->events[stack->count - 1 - i];
	}
	return n;
}
