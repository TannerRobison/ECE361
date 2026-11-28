#ifndef AUX_H
#define AUX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fsm.h"

// A stack of events, most recent on top: the event history. The entries live
//  in one array on the heap: it starts with room for AUX_START entries and
//  doubles with realloc whenever it is full. It never shrinks.
//
// A live stack, in the comments below, is one from aux_create that has not
//  been destroyed yet.

#define AUX_START 8                        // room at first; doubles when full

// one entry in the history: a turn or a phase change, and when it happened
typedef struct {
	uint32_t tick;   // tick it fired
	event_t  event;
	state_t  from;
	state_t  to;
} aux_event_t;

typedef struct aux aux_t;                  // opaque: fields are in aux.c

// takes nothing.
//  returns a new, empty stack with room for AUX_START entries, or NULL if
//  memory runs out (and then nothing is leaked).
//  assumes the caller frees the stack with aux_destroy
aux_t  *aux_create(void);

// takes a stack, or NULL.
//  frees the stack and every entry it holds; NULL does nothing.
//  assumes stack is not used again afterwards
void    aux_destroy(aux_t *stack);

// takes a stack and an entry.
//  pushes a copy of *event on top of the stack. If the stack is full, it
//  first doubles the room with realloc.
//  returns 0, or -1 if stack or event is NULL or memory runs out: then the
//  stack is unchanged.
//  assumes stack is NULL or a live stack
int     aux_push(aux_t *stack, const aux_event_t *event);

// takes a stack and where to put the top entry (event may be NULL).
//  removes the top entry and stores it in *event.
//  returns 0, or -1 if stack is NULL or empty: then *event is unchanged.
//  assumes stack is NULL or a live stack
int     aux_pop(aux_t *stack, aux_event_t *event);

// takes a stack and where to put the top entry (event may be NULL).
//  stores the top entry in *event and leaves it on the stack.
//  returns 0, or -1 if stack is NULL or empty: then *event is unchanged.
//  assumes stack is NULL or a live stack
int     aux_peek(const aux_t *stack, aux_event_t *event);

// takes a stack, or NULL.
//  returns how many entries it holds; 0 for NULL.
//  assumes stack is NULL or a live stack
size_t  aux_count(const aux_t *stack);

// takes a stack, or NULL.
//  returns true if it holds no entries; true for NULL.
//  assumes stack is NULL or a live stack
bool    aux_is_empty(const aux_t *stack);

// takes a stack, or NULL.
//  returns how many entries fit before it has to grow; 0 for NULL.
//  assumes stack is NULL or a live stack
size_t  aux_capacity(const aux_t *stack);

// takes a stack, an array and the room in it.
//  copies up to max entries into out, newest first, and leaves the stack
//  unchanged.
//  returns how many it copied: the smaller of max and the count; 0 if stack
//  or out is NULL.
//  assumes stack is NULL or a live stack, and out has room for max entries
size_t  aux_recent(const aux_t *stack, aux_event_t *out, size_t max);

#endif
