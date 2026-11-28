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
// Every function below that takes a stack assumes it is NULL or a stack from
//  aux_create that has not been destroyed yet.

#define AUX_START 8                        /* room at first; doubles when full */

// one entry in the history: a turn or a phase change, and when it happened
typedef struct {
	uint32_t tick;   /* tick it fired */
	event_t  event;
	state_t  from;
	state_t  to;
} aux_event_t;

typedef struct aux aux_t;                  /* opaque */

// takes nothing.
//  returns a new, empty stack with room for AUX_START entries, or NULL if
//  memory runs out (and then nothing is leaked).
//  assumes the caller frees the stack with aux_destroy
aux_t  *aux_create(void);

// takes a stack, or NULL.
//  frees the stack and every entry it holds; NULL does nothing.
//  assumes s is not used again afterwards
void    aux_destroy(aux_t *s);

// takes a stack and an entry.
//  pushes a copy of *e on top of the stack. If the stack is full, it first
//  doubles the room with realloc.
//  returns 0, or -1 if s or e is NULL or memory runs out: then the stack is
//  unchanged.
//  assumes s is NULL or a live stack
int     aux_push(aux_t *s, const aux_event_t *e);

// takes a stack and where to put the top entry (e may be NULL).
//  removes the top entry and stores it in *e.
//  returns 0, or -1 if s is NULL or the stack is empty: then *e is unchanged.
//  assumes s is NULL or a live stack
int     aux_pop(aux_t *s, aux_event_t *e);

// takes a stack and where to put the top entry (e may be NULL).
//  stores the top entry in *e and leaves it on the stack.
//  returns 0, or -1 if s is NULL or the stack is empty: then *e is unchanged.
//  assumes s is NULL or a live stack
int     aux_peek(const aux_t *s, aux_event_t *e);

// takes a stack, or NULL.
//  returns how many entries it holds; 0 for NULL.
//  assumes s is NULL or a live stack
size_t  aux_count(const aux_t *s);

// takes a stack, or NULL.
//  returns true if it holds no entries; true for NULL.
//  assumes s is NULL or a live stack
bool    aux_is_empty(const aux_t *s);

// takes a stack, or NULL.
//  returns how many entries fit before it has to grow; 0 for NULL.
//  assumes s is NULL or a live stack
size_t  aux_capacity(const aux_t *s);

// takes a stack, an array and the room in it.
//  copies up to max entries into out, newest first, and leaves the stack
//  unchanged.
//  returns how many it copied: the smaller of max and the count; 0 if s or
//  out is NULL.
//  assumes out has room for max entries
size_t  aux_recent(const aux_t *s, aux_event_t *out, size_t max);

#endif
