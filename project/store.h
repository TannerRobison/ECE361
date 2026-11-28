#ifndef STORE_H
#define STORE_H

#include <stddef.h>
#include <stdint.h>

#include "fsm.h"
#include "sensor.h"

// A binary search tree of records, ordered by relative humidity truncated to
//  a whole percent (the key): 45.2 and 45.7 %RH both have key 45. A record
//  whose key equals a node's key goes to that node's right, so records with
//  the same key stay in insertion order. The store keeps its own copy of each
//  record.
//
// Every function below that takes a store assumes it is NULL or a store from
//  store_create that has not been destroyed yet.

// one tick of the run: what was read, the state, and the status word
typedef struct {
	reading_t reading;
	state_t state;
	uint32_t status;
} record_t;

typedef struct store store_t;              /* opaque */

// called once for each record visited by store_walk and store_find_by_key;
//  context is whatever the caller passed in, handed through unchanged
typedef void (*store_visit_fn)(const record_t *record, void *context);

// takes nothing.
//  returns a new, empty store, or NULL if memory runs out.
//  assumes the caller frees the store with store_destroy
store_t *store_create(void);

// takes a store, or NULL.
//  frees every record in the store and the store itself; NULL does nothing.
//  assumes store is not used again afterwards
void store_destroy(store_t *store);

// takes two records.
//  compares their keys (%RH truncated to a whole percent).
//  returns -1 if a's key is less than b's, 0 if equal, 1 if greater.
//  assumes a and b are not NULL
int record_compare(const record_t *a, const record_t *b);

// takes a store and a record.
//  inserts a copy of *record into the tree; an equal key goes right.
//  returns 0, or -1 if store or record is NULL or memory runs out: then the
//  store is unchanged.
int store_insert(store_t *store, const record_t *record);

// takes a store, or NULL.
//  returns the number of records in the store; 0 for NULL.
size_t store_count(const store_t *store);

// takes a store, or NULL.
//  returns the number of levels on the longest path from the root: 0 for an
//  empty store or NULL, 1 for one record.
int store_height(const store_t *store);

// takes a store, a callback and a context for it.
//  calls callback on every record in key order (equal keys in insertion
//  order). Does nothing if store or callback is NULL.
void store_walk(const store_t *store, store_visit_fn callback, void *context);

// takes a store, a callback (may be NULL), a context for it and a key.
//  calls callback on every record whose key equals key, in insertion order.
//  A NULL callback only counts them.
//  returns how many records have that key; 0 if store is NULL.
size_t store_find_by_key(const store_t *store, store_visit_fn callback,
			 void *context, int key);

#endif
