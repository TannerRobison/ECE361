#ifndef ISTACK_H
#define ISTACK_H

#include <stdbool.h>
#include <stddef.h>

// A stack of int that grows as it fills. The values live in one array on the
//  heap: it starts with room for ISTACK_START values and doubles with realloc
//  whenever it is full. It never shrinks.
//
// Every function below that takes a stack assumes it is NULL or a stack from
//  istack_create that has not been destroyed yet.

#define ISTACK_START 8                     /* room at first; doubles when full */
typedef struct istack istack_t;            /* opaque */

// takes nothing.
//  returns a new, empty stack with room for ISTACK_START values, or NULL if
//  memory runs out (and then nothing is leaked).
//  assumes the caller frees the stack with istack_destroy
istack_t *istack_create(void);

// takes a stack, or NULL.
//  frees the stack and every value it holds; NULL does nothing.
//  assumes s is not used again afterwards
void      istack_destroy(istack_t *s);

// takes a stack and a value.
//  pushes v on top of the stack. If the stack is full, it first doubles the
//  room with realloc.
//  returns 0, or -1 if s is NULL or memory runs out: then the stack is
//  unchanged.
//  assumes s is NULL or a live stack
int       istack_push(istack_t *s, int v);

// takes a stack and where to put the top value (v may be NULL).
//  removes the top value and stores it in *v.
//  returns 0, or -1 if s is NULL or the stack is empty: then *v is unchanged.
//  assumes s is NULL or a live stack
int       istack_pop(istack_t *s, int *v);

// takes a stack and where to put the top value (v may be NULL).
//  stores the top value in *v and leaves it on the stack.
//  returns 0, or -1 if s is NULL or the stack is empty: then *v is unchanged.
//  assumes s is NULL or a live stack
int       istack_peek(const istack_t *s, int *v);

// takes a stack, or NULL.
//  returns how many values it holds; 0 for NULL.
//  assumes s is NULL or a live stack
size_t    istack_count(const istack_t *s);

// takes a stack, or NULL.
//  returns true if it holds no values; true for NULL.
//  assumes s is NULL or a live stack
bool      istack_is_empty(const istack_t *s);

// takes a stack, or NULL.
//  returns how many values fit before it has to grow; 0 for NULL.
//  assumes s is NULL or a live stack
size_t    istack_capacity(const istack_t *s);

// takes a stack and where to put the number of values.
//  returns a new array with a copy of the values, bottom first, and stores
//  their number in *n. Returns NULL and sets *n to 0 if s is NULL or empty,
//  or memory runs out; returns NULL if n is NULL.
//  assumes s is NULL or a live stack, and the caller frees the array
int      *istack_to_array(const istack_t *s, size_t *n);

#endif
